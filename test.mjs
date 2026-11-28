import { CODECS, compress, decompress, sameBytes } from "./src/codecs.js";
const data = new TextEncoder().encode(JSON.stringify(Array.from({ length: 400 }, (_, i) => ({ id: i, event: "login", ok: i % 3 === 0 }))));
// brotli-wasm loads its WebAssembly with fetch, so it is checked in the browser page (npm run dev).
for (const c of CODECS.filter((c) => c.id !== "brotli")) { const back = await decompress(c.id, await compress(c.id, data, c.level)); if (!sameBytes(back, data)) throw new Error(c.name + " failed"); console.log(c.name, "exact"); }
