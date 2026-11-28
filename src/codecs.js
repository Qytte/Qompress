// SPDX-License-Identifier: MIT
// Qompress: one interface over six standard compressors.
let zstdP;
const zstd = () => (zstdP ??= import("@bokuweb/zstd-wasm").then(async (m) => { await m.init(); return m; }));
const brotli = async () => (await import("brotli-wasm")).default;
const pick = (m, k) => m[k] ?? m.default[k];

export const CODECS = [
  { id: "zstd", name: "Zstandard", levels: [1, 3, 6, 9, 12, 15, 19], level: 3, ext: "zst" },
  { id: "brotli", name: "Brotli", levels: [1, 3, 5, 7, 9, 11], level: 5, ext: "br" },
  { id: "lz4", name: "LZ4", levels: [0], level: 0, ext: "lz4" },
  { id: "snappy", name: "Snappy", levels: [0], level: 0, ext: "sz" },
  { id: "zlib", name: "zlib", levels: [1, 3, 6, 9], level: 6, ext: "zz" },
  { id: "gzip", name: "gzip", levels: [1, 3, 6, 9], level: 6, ext: "gz" },
];

export async function compress(id, data, level) {
  if (id === "zstd") return (await zstd()).compress(data, level);
  if (id === "brotli") return (await brotli()).compress(data, { quality: level });
  if (id === "zlib") return (await import("fflate")).zlibSync(data, { level });
  if (id === "gzip") return (await import("fflate")).gzipSync(data, { level });
  if (id === "lz4") return Uint8Array.from(pick(await import("lz4js"), "compress")(data));
  if (id === "snappy") return new Uint8Array(pick(await import("snappyjs"), "compress")(data));
  throw new Error("Unknown compressor " + id);
}

export async function decompress(id, data) {
  if (id === "zstd") return (await zstd()).decompress(data);
  if (id === "brotli") return (await brotli()).decompress(data);
  if (id === "zlib") return (await import("fflate")).unzlibSync(data);
  if (id === "gzip") return (await import("fflate")).gunzipSync(data);
  if (id === "lz4") return Uint8Array.from(pick(await import("lz4js"), "decompress")(data));
  if (id === "snappy") return new Uint8Array(pick(await import("snappyjs"), "uncompress")(data));
  throw new Error("Unknown compressor " + id);
}

export const sameBytes = (a, b) => a.length === b.length && a.every((v, i) => v === b[i]);
