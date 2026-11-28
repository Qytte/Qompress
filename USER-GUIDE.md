# Qompress user guide

## 1. Which version do I need?
- **Native C (`native/`)** — for real systems: fastest, links to the official compressor libraries.
- **JavaScript (`src/`)** — for the browser test page or Node apps.
Both produce identical standard formats for Zstandard, Brotli, zlib and gzip; LZ4 and Snappy are standard and cross-readable.

## 2. Build the native version
1. Install the compressor libraries (see README for the apt / brew line). Windows: use WSL or MSYS2 and install the same packages.
2. `cd native && ./build.sh` — creates `qompress` (program), `libqompress.a` (library) and `qompress_test`.
3. `./qompress_test` — must print `exact` six times. `./qompress_test file1 file2` tests your own files.

## 3. Use the command-line program
```
qompress -c --codec <zstd|brotli|lz4|zlib|gzip|snappy> [--level N] [--dict file.dict] <input> <output>
qompress -d --codec <same codec> [--dict file.dict] <input> <output>
```
Default levels: zstd 3, brotli 5, zlib/gzip 6 (LZ4 and Snappy have no level). Use the same codec (and dictionary) to decompress.

## 4. Use the C library in your own code
```c
#include "qompress.h"
qmp_buf packed = {0}, back = {0};
if (qmp_compress(QMP_ZSTD, 19, data, size, NULL, 0, &packed) != QMP_OK) { /* error */ }
if (qmp_decompress(QMP_ZSTD, packed.data, packed.size, NULL, 0, size, &back) != QMP_OK) { /* error */ }
qmp_free(&packed); qmp_free(&back);
```
Compile: `cc app.c libqompress.a -lzstd -lbrotlienc -lbrotlidec -lbrotlicommon -llz4 -lsnappy -lz -lm`.
`max_out` (the 6th argument of `qmp_decompress`) caps restored size to protect against hostile input; 0 means 1 GiB.
Error codes: `QMP_EARG`, `QMP_ENOMEM`, `QMP_ECODEC`, `QMP_ECORRUPT`, `QMP_ELIMIT`.

## 5. Use the JavaScript version
`npm install`, then `npm run dev` opens the test page: choose a file, tick compressors, compare sizes, speeds and the exact-restore check, download any result. In code, import `compress` / `decompress` from `src/codecs.js` (codec ids: `zstd`, `brotli`, `lz4`, `zlib`, `gzip`, `snappy`).

## 6. Dictionaries (optional)
Zstandard and zlib accept a dictionary file with `--dict` (C) — for example a Qstream Smart Builder export (`profile.zstd.dict`). The same dictionary is required to decompress. zlib uses the last 32 KiB of it.

## 7. Choosing a compressor
- Smallest files: Zstandard 19 or Brotli.
- Balanced: Zstandard 3.
- Fastest: LZ4 or Snappy.
- Compatibility with old systems: gzip / zlib.
Always test on your own data — results depend on content.
