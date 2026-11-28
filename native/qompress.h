/* Qompress native C API: one interface to six standard compressors (C99).
 * Output is each library's own standard format (zstd frame, Brotli stream, LZ4 frame,
 * zlib stream, gzip member, raw Snappy), so files decode with ordinary tools and with
 * Qompress/Qstream in Node. zstd and zlib accept Qstream dictionary exports (.dict).
 * Link: -lzstd -lbrotlienc -lbrotlidec -llz4 -lsnappy -lz */
#ifndef QOMPRESS_H
#define QOMPRESS_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef enum { QMP_ZSTD = 1, QMP_BROTLI = 2, QMP_LZ4 = 3, QMP_ZLIB = 4, QMP_GZIP = 5, QMP_SNAPPY = 6 } qmp_codec;
enum { QMP_OK = 0, QMP_EARG = -1, QMP_ENOMEM = -2, QMP_ECODEC = -3, QMP_ECORRUPT = -4, QMP_ELICENSE = -5, QMP_ELIMIT = -6 };
typedef struct { uint8_t *data; size_t size; } qmp_buf;
/* Default levels match the Qompress/Qstream reference: zstd 3, brotli 5, zlib/gzip 6. */
int qmp_default_level(qmp_codec c);
int qmp_codec_from_name(const char *name); /* returns codec or QMP_EARG */
const char *qmp_codec_name(qmp_codec c);
/* dict may be NULL. Only zstd and zlib use a dictionary (zlib uses its last 32 KiB). */
int qmp_compress(qmp_codec c, int level, const uint8_t *in, size_t n, const uint8_t *dict, size_t dn, qmp_buf *out);
/* max_out caps restored size (protects against hostile input); 0 means 1 GiB. */
int qmp_decompress(qmp_codec c, const uint8_t *in, size_t n, const uint8_t *dict, size_t dn, size_t max_out, qmp_buf *out);
void qmp_free(qmp_buf *b);
#ifdef __cplusplus
}
#endif
#endif
