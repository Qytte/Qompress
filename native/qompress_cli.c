/* qompress CLI.  qompress -c|-d --codec zstd [--level N] [--dict file.dict] in out
 * Licensed builds (-DQOMPRESS_LICENSED, qompress_config.h) require an active lease. */
#include "qompress.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
static uint8_t *slurp(const char *p, size_t *n) {
  FILE *f = fopen(p, "rb"); if (!f) return NULL; fseek(f, 0, SEEK_END); long l = ftell(f); fseek(f, 0, SEEK_SET);
  uint8_t *b = malloc(l ? (size_t)l : 1); if (b && fread(b, 1, (size_t)l, f) != (size_t)l) { free(b); b = NULL; } fclose(f); *n = (size_t)l; return b;
}
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec / 1e9; }
int main(int argc, char **argv) {
  int mode = 0, codec = QMP_ZSTD, level = -1000; const char *dictp = NULL, *in = NULL, *out = NULL;
  for (int i = 1; i < argc; i++) {
    if (!strcmp(argv[i], "-c")) mode = 'c'; else if (!strcmp(argv[i], "-d")) mode = 'd';
    else if (!strcmp(argv[i], "--codec") && i + 1 < argc) codec = qmp_codec_from_name(argv[++i]);
    else if (!strcmp(argv[i], "--level") && i + 1 < argc) level = atoi(argv[++i]);
    else if (!strcmp(argv[i], "--dict") && i + 1 < argc) dictp = argv[++i];
    else if (!in) in = argv[i]; else if (!out) out = argv[i];
  }
  if (!mode || codec < 0 || !in || !out) { fprintf(stderr, "usage: qompress -c|-d --codec zstd|brotli|lz4|zlib|gzip|snappy [--level N] [--dict file] in out\n"); return 2; }
  if (level == -1000) level = qmp_default_level((qmp_codec)codec);
  size_t n, dn = 0; uint8_t *src = slurp(in, &n), *dict = dictp ? slurp(dictp, &dn) : NULL;
  if (!src || (dictp && !dict)) { fprintf(stderr, "cannot read input\n"); return 1; }
  qmp_buf o; double t = now();
  int r = mode == 'c' ? qmp_compress((qmp_codec)codec, level, src, n, dict, dn, &o) : qmp_decompress((qmp_codec)codec, src, n, dict, dn, 0, &o);
  t = now() - t;
  if (r) { fprintf(stderr, "failed (%d)\n", r); return 1; }
  FILE *f = fopen(out, "wb"); if (!f || fwrite(o.data, 1, o.size, f) != o.size) { fprintf(stderr, "cannot write output\n"); return 1; } fclose(f);
  fprintf(stderr, "%s %s: %zu -> %zu bytes in %.3f ms\n", mode == 'c' ? "compressed" : "restored", qmp_codec_name((qmp_codec)codec), n, o.size, t * 1e3);
  qmp_free(&o); free(src); free(dict); return 0;
}
