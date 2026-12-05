# Qompress

One simple interface to six standard lossless compressors — **Zstandard, Brotli, LZ4, zlib, gzip and Snappy** — in two forms:

| Folder | What it is | Use it for |
|---|---|---|
| `native/` | C99 library + `qompress` command-line program | Servers, backends, production pipelines |
| `src/`, `index.html` | Browser / Node JavaScript | Trying compressors on your own files, web apps |

Every output is the compressor's own standard format, so files open with ordinary tools (`zstd`, `brotli`, `gzip`, …) and the two versions read each other's files. Every result can be decompressed and checked byte-for-byte.

See **USER-GUIDE.md** for step-by-step instructions.

## Benefits of one interface

- **Six compressor families, one API:** select speed, density or compatibility with a codec option rather than rebuilding your integration.
- **Native C99 library and CLI:** link the official compressor libraries into servers, tools and production pipelines.
- **Browser and Node JavaScript:** try your own files locally and integrate the same `compress` / `decompress` interface into applications.
- **Standard formats:** preserve compatibility with each codec’s native tools; Snappy uses its standard raw block representation.
- **Configurable levels:** tune Zstandard, Brotli, zlib and gzip for your workload.
- **Exact-restore checks:** the included tests compare restored bytes with the original input.
- **MIT licensing:** use and modify the interface in personal and commercial applications with the included third-party notices.

### Choose the setting for your data

| Priority | Setting | Measured reference-library result |
| --- | --- | --- |
| Read throughput | LZ4 | 3,509 MiB/s restore on the reference set |
| Fast encoding | LZ4 / Snappy | 796 / 808 MiB/s on ClickBench |
| Everyday balance | Zstandard 3 | 70.28% reduction on the reference set |
| Web compression density | Brotli 11 | 93.02% reduction on ClickBench |
| Archive density | Zstandard 19 | 92.96% reduction on ClickBench |
| Established system compatibility | gzip / zlib | Standard DEFLATE-based formats |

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

## Tested data

| Dataset | Files | Original bytes | Contents |
| --- | --- | --- | --- |
| 30-file reference set | 30 | 4,931,340 | Everyday code, web assets, JSON, CSV, logs and binaries |
| Silesia corpus | 12 | 211,938,580 | Standard text, XML, database, medical-image and program corpus |
| ClickBench hits (100 MB) | 1 | 100,000,071 | 118,947 tab-separated web-analytics rows |

**43 input files, 316,869,991 original bytes and 516 file/compressor results** across the complete native comparison. All frozen comparison rows are verified.

## Standard-library benchmark results

The following frozen native results measure the **official compressor libraries used by Qompress**, on the same input files and harness as the QSwift comparison. They provide codec-selection evidence; browser/Node timings are measured separately by your local test page. Seven settings cover Zstandard, Brotli, gzip, LZ4 and Snappy; the additional cloud-event study below includes zlib.

Throughput is **MiB of original input per second**. RAM is peak **whole-process Linux VmHWM**. Bytes are complete compressed outputs. These measurements use repeated native runs, summed best-of-run phase times and exact byte-for-byte restoration.

### 30-file reference set

| Compressor | Output bytes | Reduction | Encode MiB/s | Restore MiB/s | Encode peak MiB | Restore peak MiB |
| --- | --- | --- | --- | --- | --- | --- |
| Zstandard 3 | 1,465,503 | 70.28% | 350.7 | 1199.7 | 8.9 | 9.9 |
| Zstandard 19 | 1,171,722 | 76.24% | 3.9 | 1008.0 | 41.2 | 9.7 |
| Snappy | 2,322,058 | 52.91% | 778.9 | 1072.5 | 8.5 | 9.0 |
| gzip 6 | 1,478,616 | 70.02% | 35.5 | 376.6 | 8.1 | 9.6 |
| Brotli 5 | 1,319,672 | 73.24% | 59.5 | 441.3 | 16.8 | 11.3 |
| Brotli 11 | 1,072,251 | 78.26% | 0.8 | 387.6 | 41.1 | 10.9 |
| LZ4 | 2,201,355 | 55.36% | 789.1 | 3509.4 | 8.1 | 9.2 |

### Silesia corpus

| Compressor | Output bytes | Reduction | Encode MiB/s | Restore MiB/s | Encode peak MiB | Restore peak MiB |
| --- | --- | --- | --- | --- | --- | --- |
| Zstandard 3 | 66,137,723 | 68.79% | 271.8 | 1031.8 | 103.9 | 120.0 |
| Zstandard 19 | 52,891,946 | 75.04% | 3.1 | 949.4 | 183.6 | 132.8 |
| Snappy | 101,352,257 | 52.18% | 549.1 | 824.0 | 110.7 | 127.7 |
| gzip 6 | 68,220,631 | 67.81% | 32.1 | 319.2 | 102.6 | 120.7 |
| Brotli 5 | 59,553,197 | 71.90% | 55.6 | 429.9 | 156.0 | 134.0 |
| Brotli 11 | 50,332,587 | 76.25% | 0.7 | 377.2 | 203.2 | 131.8 |
| LZ4 | 100,880,147 | 52.40% | 550.6 | 1972.7 | 102.6 | 127.6 |

### ClickBench hits (100 MB)

| Compressor | Output bytes | Reduction | Encode MiB/s | Restore MiB/s | Encode peak MiB | Restore peak MiB |
| --- | --- | --- | --- | --- | --- | --- |
| Zstandard 3 | 10,816,630 | 89.18% | 492.5 | 1270.4 | 196.9 | 221.9 |
| Zstandard 19 | 7,036,547 | 92.96% | 3.0 | 1373.1 | 276.7 | 210.2 |
| Snappy | 22,756,456 | 77.24% | 808.0 | 1056.4 | 211.6 | 217.1 |
| gzip 6 | 12,774,944 | 87.23% | 73.2 | 509.2 | 195.8 | 223.6 |
| Brotli 5 | 9,057,133 | 90.94% | 98.6 | 705.7 | 215.6 | 220.0 |
| Brotli 11 | 6,981,548 | 93.02% | 0.9 | 742.7 | 264.9 | 210.0 |
| LZ4 | 18,645,753 | 81.35% | 796.0 | 1605.2 | 196.0 | 213.1 |

### Qompress native C study — all six families

100 generated cloud-event JSON files, **469,116 original bytes**. The frozen native C SDK study recorded seven standard settings plus three dictionary settings; all ten settings restored every test file exactly, with **zero failures**. The table below shows the seven standard settings. The licensed QStream container interoperability study is separate from this free package.

| Setting | Output bytes | Reduction | Encode MiB/s | Restore MiB/s | Exact files |
| --- | --- | --- | --- | --- | --- |
| zstd | 143,081 | 69.50% | 164.6 | 252.2 | 100/100 |
| zstd19 | 135,819 | 71.05% | 3.9 | 250.9 | 100/100 |
| brotli | 126,459 | 73.04% | 63.1 | 607.9 | 100/100 |
| lz4 | 207,564 | 55.75% | 1509.2 | 5921.0 | 100/100 |
| zlib | 136,953 | 70.81% | 136.6 | 497.9 | 100/100 |
| gzip | 138,153 | 70.55% | 138.1 | 515.2 | 100/100 |
| snappy | 203,561 | 56.61% | 1887.7 | 1981.4 | 100/100 |

### Evidence and calculation

- Core comparison measured 2026-11-23; official library versions: Zstandard 1.5.7, zlib/gzip 1.3.2, Brotli 1.2.1, LZ4 1.9.4 and Snappy 1.2.2.
- Total reduction = `100 × (1 − total compressed bytes / total original bytes)`.
- The combined core datasets total 43 files; the separate cloud-event study adds 100 test files, for **143 test files and approximately 317.34 MB** across these studies.
- Frozen measurement JSON is included under `benchmarks/` with raw file-level values and provenance. [View the published benchmark results](https://qytte.com/benchmarks).

## Go further with QStream Smart Builder
Qompress uses each compressor as-is. **QStream Smart Builder** (licensed, not in this repository) trains a small, fixed profile from your typical files and shrinks already-compressed output much further on repeated data types — while keeping your existing compressor. Zstandard and zlib in `native/` already accept QStream dictionary exports with `--dict`. Trials: https://qytte.com/qstream

## Licence
MIT — see LICENSE. Compressor libraries keep their own licences; see THIRD-PARTY-NOTICES.md.

## Make your data smaller. Store more. Go further with QStream.

Keep the free Qompress package for everyday compression, then add **licensed QStream Smart Builder** for repeated data types. QStream learns reusable structure from representative files and keeps it in a fixed shared profile. Each later file restores independently with the matching profile. Smaller outputs mean less storage and fewer bytes to transfer for these measured workloads.

**Measured cloud-event study:** 100 generated JSON test files, **469,116 original bytes**, with profiles trained on **80 separate files**. Every tested result restored byte-for-byte.

| Engine | Standard reduction | QStream per-file reduction | Smaller per-file output | Shared profile bytes | Net batch bytes | Net batch reduction |
| --- | --- | --- | --- | --- | --- | --- |
| Zstandard 19 | 71.05% | 87.94% | 58.35% | 6,620 | 63,195 | 86.53% |
| Zstandard 3 | 69.50% | 85.20% | 51.47% | 6,620 | 76,054 | 83.79% |
| zlib 6 | 70.81% | 85.11% | 49.01% | 6,620 | 76,457 | 83.70% |
| Brotli 5 | 73.04% | 80.91% | 29.18% | 6,620 | 96,175 | 79.50% |
| gzip 6 | 70.55% | 79.74% | 31.21% | 6,620 | 101,661 | 78.33% |
| LZ4 | 55.41% | 71.53% | 36.16% | 6,620 | 140,166 | 70.12% |
| Snappy | 56.65% | 71.65% | 34.61% | 6,620 | 139,616 | 70.24% |

Per-file results include complete stream headers. Net batch figures add each required profile once: the 6,620-byte profile, plus the 6,220-byte companion profile where QSwift ID packing is used. The shared profiles remain fixed as the file count grows. Reductions are measured from original bytes; “smaller output” compares against the same engine without QStream. These are the cloud-event measurements, distinct from the native dictionary study.

**[Make your data smaller with QStream →](https://qytte.com/qstream)**  
**[Request a QSwift + QStream or Qompress + QStream evaluation →](https://qytte.com/licensing)**

QStream is a separate commercial product. Its evaluation provides the trainer, profiles and integration; this free MIT download provides the open-source core.

Documentation: USER-GUIDE.md · Qytte: https://qytte.com
