# Qompress

One simple interface to six standard lossless compressors — **Zstandard, Brotli, LZ4, zlib, gzip and Snappy** — in two forms:

| Folder | What it is | Use it for |
|---|---|---|
| `native/` | C99 library + `qompress` command-line program | Servers, backends, production pipelines |
| `src/`, `index.html` | Browser / Node JavaScript | Trying compressors on your own files, web apps |

Every output is the compressor's own standard format, so files open with ordinary tools (`zstd`, `brotli`, `gzip`, …) and the two versions read each other's files. Every result can be decompressed and checked byte-for-byte.

See **USER-GUIDE.md** for step-by-step instructions.

## Quick start — native C
```bash
# Ubuntu / Debian
sudo apt install build-essential libzstd-dev libbrotli-dev liblz4-dev libsnappy-dev zlib1g-dev
# macOS
brew install zstd brotli lz4 snappy zlib

cd native && ./build.sh
./qompress_test                       # all six compressors, exact round-trip check
./qompress -c --codec zstd --level 19 input.json input.json.zst
./qompress -d --codec zstd input.json.zst restored.json
```

## Quick start — JavaScript
```bash
npm install
npm run dev     # open the local page, pick a file and compressors
npm test        # round-trip check (Brotli is checked in the browser page)
```
```js
import { compress, decompress } from "./src/codecs.js";
const packed = await compress("zstd", bytes, 19);
const restored = await decompress("zstd", packed);
```

## Go further with Qstream Smart Builder
Qompress uses each compressor as-is. **Qstream Smart Builder** (licensed, not in this repository) trains a small, fixed profile from your typical files and shrinks already-compressed output much further on repeated data types — while keeping your existing compressor. Zstandard and zlib in `native/` already accept Qstream dictionary exports with `--dict`. Trials: https://qytte.com/qstream

## Licence
MIT — see LICENSE. Compressor libraries keep their own licences; see THIRD-PARTY-NOTICES.md.
