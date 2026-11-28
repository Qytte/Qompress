/* Round-trip check: qompress_test file...  Compresses every file with all six compressors and
 * confirms each restores byte-for-byte. Exit code 0 = all exact. */
#include "qompress.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint8_t *slurp(const char *p, size_t *n) { FILE *f = fopen(p, "rb"); if (!f) return NULL; fseek(f, 0, SEEK_END); long l = ftell(f); fseek(f, 0, SEEK_SET); uint8_t *b = malloc(l ? (size_t)l : 1); if (b && fread(b, 1, (size_t)l, f) != (size_t)l) { free(b); b = NULL; } fclose(f); *n = (size_t)l; return b; }
int main(int argc, char **argv) {
  static const char sample[] = "{\"id\":1,\"event\":\"login\",\"ok\":true}{\"id\":2,\"event\":\"login\",\"ok\":false}";
  int fails = 0, files = argc > 1 ? argc - 1 : 1;
  for (int f = 0; f < files; f++) {
    size_t n; uint8_t *s = argc > 1 ? slurp(argv[f + 1], &n) : (n = sizeof sample - 1, (uint8_t *)strdup(sample));
    if (!s) { fprintf(stderr, "cannot read %s\n", argv[f + 1]); return 2; }
    for (int c = QMP_ZSTD; c <= QMP_SNAPPY; c++) {
      qmp_buf z = {0}, b = {0}; int ok = !qmp_compress(c, qmp_default_level(c), s, n, NULL, 0, &z) && !qmp_decompress(c, z.data, z.size, NULL, 0, n, &b) && b.size == n && !memcmp(b.data, s, n);
      printf("%-24s %-7s %10zu -> %10zu  %s\n", argc > 1 ? argv[f + 1] : "(built-in sample)", qmp_codec_name(c), n, z.size, ok ? "exact" : "FAILED");
      fails += !ok; qmp_free(&z); qmp_free(&b);
    }
    free(s);
  }
  return fails != 0;
}
