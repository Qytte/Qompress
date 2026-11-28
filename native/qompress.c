#include "qompress.h"
#include <stdlib.h>
#include <string.h>
#include <zstd.h>
#include <brotli/encode.h>
#include <brotli/decode.h>
#include <lz4frame.h>
#include <snappy-c.h>
#include <zlib.h>

static const char *NAMES[] = {0, "zstd", "brotli", "lz4", "zlib", "gzip", "snappy"};
int qmp_default_level(qmp_codec c) { return c == QMP_ZSTD ? 3 : c == QMP_BROTLI ? 5 : (c == QMP_ZLIB || c == QMP_GZIP) ? 6 : 0; }
const char *qmp_codec_name(qmp_codec c) { return c >= 1 && c <= 6 ? NAMES[c] : "unknown"; }
int qmp_codec_from_name(const char *s) { for (int i = 1; i <= 6; i++) if (s && !strcmp(s, NAMES[i])) return i; return QMP_EARG; }
void qmp_free(qmp_buf *b) { if (b) { free(b->data); b->data = NULL; b->size = 0; } }
static int grow(qmp_buf *b, size_t cap) { uint8_t *p = realloc(b->data, cap ? cap : 1); if (!p) return QMP_ENOMEM; b->data = p; return QMP_OK; }

static int z_deflate(int gz, int level, const uint8_t *in, size_t n, const uint8_t *d, size_t dn, qmp_buf *o) {
  z_stream s; memset(&s, 0, sizeof s);
  if (deflateInit2(&s, level, Z_DEFLATED, gz ? 31 : 15, 8, Z_DEFAULT_STRATEGY) != Z_OK) return QMP_ECODEC;
  if (d && !gz) { if (dn > 32768) { d += dn - 32768; dn = 32768; } deflateSetDictionary(&s, d, (uInt)dn); }
  size_t cap = deflateBound(&s, (uLong)n) + 32; if (grow(o, cap)) { deflateEnd(&s); return QMP_ENOMEM; }
  s.next_in = (Bytef *)in; s.avail_in = (uInt)n; s.next_out = o->data; s.avail_out = (uInt)cap;
  int r = deflate(&s, Z_FINISH); o->size = s.total_out; deflateEnd(&s);
  return r == Z_STREAM_END ? QMP_OK : QMP_ECODEC;
}
static int z_inflate(int gz, const uint8_t *in, size_t n, const uint8_t *d, size_t dn, size_t max, qmp_buf *o) {
  z_stream s; memset(&s, 0, sizeof s);
  if (inflateInit2(&s, gz ? 31 : 15) != Z_OK) return QMP_ECODEC;
  size_t cap = n * 4 + 1024; if (cap > max) cap = max; if (grow(o, cap)) { inflateEnd(&s); return QMP_ENOMEM; }
  s.next_in = (Bytef *)in; s.avail_in = (uInt)n;
  for (;;) {
    s.next_out = o->data + s.total_out; s.avail_out = (uInt)(cap - s.total_out);
    int r = inflate(&s, Z_NO_FLUSH);
    if (r == Z_NEED_DICT && d && !gz) { if (dn > 32768) { d += dn - 32768; dn = 32768; } if (inflateSetDictionary(&s, d, (uInt)dn) != Z_OK) break; continue; }
    if (r == Z_STREAM_END) { o->size = s.total_out; inflateEnd(&s); return s.avail_in ? QMP_ECORRUPT : QMP_OK; }
    if (r != Z_OK && r != Z_BUF_ERROR) break;
    if (s.avail_out == 0) { if (cap >= max) { inflateEnd(&s); return QMP_ELIMIT; } cap = cap * 2 > max ? max : cap * 2; if (grow(o, cap)) break; }
    else if (r == Z_BUF_ERROR) break;
  }
  inflateEnd(&s); return QMP_ECORRUPT;
}

int qmp_compress(qmp_codec c, int level, const uint8_t *in, size_t n, const uint8_t *d, size_t dn, qmp_buf *o) {
  if (!o || (!in && n)) return QMP_EARG; o->data = NULL; o->size = 0;
  if (c == QMP_ZSTD) {
    if (level < 1 || level > 22) return QMP_EARG;
    size_t cap = ZSTD_compressBound(n); if (grow(o, cap)) return QMP_ENOMEM;
    ZSTD_CCtx *x = ZSTD_createCCtx(); size_t r = d ? ZSTD_compress_usingDict(x, o->data, cap, in, n, d, dn, level) : ZSTD_compressCCtx(x, o->data, cap, in, n, level);
    ZSTD_freeCCtx(x); if (ZSTD_isError(r)) return QMP_ECODEC; o->size = r; return QMP_OK;
  }
  if (c == QMP_BROTLI) {
    if (level < 0 || level > 11) return QMP_EARG;
    size_t cap = BrotliEncoderMaxCompressedSize(n); if (!cap) cap = n + 1024; if (grow(o, cap)) return QMP_ENOMEM;
    if (!BrotliEncoderCompress(level, BROTLI_DEFAULT_WINDOW, BROTLI_MODE_GENERIC, n, in, &cap, o->data)) return QMP_ECODEC;
    o->size = cap; return QMP_OK;
  }
  if (c == QMP_LZ4) {
    LZ4F_preferences_t p; memset(&p, 0, sizeof p); p.frameInfo.contentSize = n; p.compressionLevel = level;
    size_t cap = LZ4F_compressFrameBound(n, &p); if (grow(o, cap)) return QMP_ENOMEM;
    size_t r = LZ4F_compressFrame(o->data, cap, in, n, &p); if (LZ4F_isError(r)) return QMP_ECODEC; o->size = r; return QMP_OK;
  }
  if (c == QMP_ZLIB || c == QMP_GZIP) { if (level < 0 || level > 9) return QMP_EARG; return z_deflate(c == QMP_GZIP, level, in, n, d, dn, o); }
  if (c == QMP_SNAPPY) {
    size_t cap = snappy_max_compressed_length(n); if (grow(o, cap)) return QMP_ENOMEM;
    if (snappy_compress((const char *)in, n, (char *)o->data, &cap) != SNAPPY_OK) return QMP_ECODEC; o->size = cap; return QMP_OK;
  }
  return QMP_EARG;
}

int qmp_decompress(qmp_codec c, const uint8_t *in, size_t n, const uint8_t *d, size_t dn, size_t max, qmp_buf *o) {
  if (!o || (!in && n)) return QMP_EARG; o->data = NULL; o->size = 0; if (!max) max = (size_t)1 << 30;
  if (c == QMP_ZSTD) {
    unsigned long long sz = ZSTD_getFrameContentSize(in, n);
    if (sz == ZSTD_CONTENTSIZE_ERROR || sz == ZSTD_CONTENTSIZE_UNKNOWN) return QMP_ECORRUPT; if (sz > max) return QMP_ELIMIT;
    if (grow(o, (size_t)sz)) return QMP_ENOMEM;
    ZSTD_DCtx *x = ZSTD_createDCtx(); size_t r = d ? ZSTD_decompress_usingDict(x, o->data, (size_t)sz, in, n, d, dn) : ZSTD_decompressDCtx(x, o->data, (size_t)sz, in, n);
    ZSTD_freeDCtx(x); if (ZSTD_isError(r) || r != sz) return QMP_ECORRUPT; o->size = r; return QMP_OK;
  }
  if (c == QMP_BROTLI) {
    BrotliDecoderState *s = BrotliDecoderCreateInstance(0, 0, 0); if (!s) return QMP_ENOMEM;
    size_t cap = n * 4 + 1024; if (cap > max) cap = max; if (grow(o, cap)) { BrotliDecoderDestroyInstance(s); return QMP_ENOMEM; }
    size_t ai = n, ao = cap, tot = 0; const uint8_t *ni = in; uint8_t *no = o->data; int rc = QMP_ECORRUPT;
    for (;;) {
      BrotliDecoderResult r = BrotliDecoderDecompressStream(s, &ai, &ni, &ao, &no, &tot);
      if (r == BROTLI_DECODER_RESULT_SUCCESS) { rc = ai ? QMP_ECORRUPT : QMP_OK; break; }
      if (r != BROTLI_DECODER_RESULT_NEEDS_MORE_OUTPUT) break;
      if (cap >= max) { rc = QMP_ELIMIT; break; }
      size_t nc = cap * 2 > max ? max : cap * 2; if (grow(o, nc)) { rc = QMP_ENOMEM; break; }
      no = o->data + tot; ao = nc - tot; cap = nc;
    }
    BrotliDecoderDestroyInstance(s); o->size = tot; return rc;
  }
  if (c == QMP_LZ4) {
    LZ4F_dctx *x; if (LZ4F_isError(LZ4F_createDecompressionContext(&x, LZ4F_VERSION))) return QMP_ENOMEM;
    LZ4F_frameInfo_t fi; size_t pos = n; size_t r = LZ4F_getFrameInfo(x, &fi, in, &pos);
    if (LZ4F_isError(r)) { LZ4F_freeDecompressionContext(x); return QMP_ECORRUPT; }
    if (fi.contentSize > max) { LZ4F_freeDecompressionContext(x); return QMP_ELIMIT; }
    /* Frames without a declared size (e.g. some JavaScript encoders) grow up to max. */
    size_t cap = fi.contentSize ? (size_t)fi.contentSize : (n * 4 + 1024 < max ? n * 4 + 1024 : max), outp = 0; int rc = QMP_ECORRUPT;
    if (grow(o, cap)) { LZ4F_freeDecompressionContext(x); return QMP_ENOMEM; }
    for (;;) {
      size_t a = n - pos, b = cap - outp;
      r = LZ4F_decompress(x, o->data + outp, &b, in + pos, &a, NULL); if (LZ4F_isError(r)) break;
      pos += a; outp += b;
      if (r == 0) { rc = (pos == n && (!fi.contentSize || outp == fi.contentSize)) ? QMP_OK : QMP_ECORRUPT; break; }
      if (outp == cap) { if (cap >= max) { rc = QMP_ELIMIT; break; } cap = cap * 2 > max ? max : cap * 2; if (grow(o, cap)) { rc = QMP_ENOMEM; break; } }
      else if (!a && !b) break;
    }
    LZ4F_freeDecompressionContext(x); o->size = outp; return rc;
  }
  if (c == QMP_ZLIB || c == QMP_GZIP) return z_inflate(c == QMP_GZIP, in, n, d, dn, max, o);
  if (c == QMP_SNAPPY) {
    size_t sz; if (snappy_uncompressed_length((const char *)in, n, &sz) != SNAPPY_OK) return QMP_ECORRUPT; if (sz > max) return QMP_ELIMIT;
    if (grow(o, sz)) return QMP_ENOMEM;
    if (snappy_uncompress((const char *)in, n, (char *)o->data, &sz) != SNAPPY_OK) return QMP_ECORRUPT; o->size = sz; return QMP_OK;
  }
  return QMP_EARG;
}
