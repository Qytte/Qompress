// SPDX-License-Identifier: MIT
import { CODECS, compress, decompress, sameBytes } from "./codecs.js";
const $ = (s) => document.querySelector(s);
const kb = (n) => (n < 1024 ? n + " B" : n < 1048576 ? (n / 1024).toFixed(1) + " KB" : (n / 1048576).toFixed(2) + " MB");
$("#codecs").innerHTML = CODECS.map((c) => `<label><input type="checkbox" value="${c.id}" checked> ${c.name}${c.levels.length > 1 ? ` <select data-id="${c.id}">${c.levels.map((l) => `<option ${l === c.level ? "selected" : ""}>${l}</option>`).join("")}</select>` : ""}</label>`).join("");
$("#run").onclick = async () => {
  const file = $("#file").files[0]; if (!file) return;
  const data = new Uint8Array(await file.arrayBuffer()); const body = $("#rows"); body.innerHTML = "";
  for (const box of document.querySelectorAll("#codecs input:checked")) {
    const c = CODECS.find((x) => x.id === box.value); const sel = document.querySelector(`select[data-id="${c.id}"]`);
    const level = sel ? Number(sel.value) : c.level;
    const t0 = performance.now(); const z = await compress(c.id, data, level);
    const t1 = performance.now(); const back = await decompress(c.id, z); const t2 = performance.now();
    const url = URL.createObjectURL(new Blob([z]));
    body.insertAdjacentHTML("beforeend", `<tr><td>${c.name}${level ? " " + level : ""}</td><td>${kb(z.length)}</td><td>${((1 - z.length / Math.max(1, data.length)) * 100).toFixed(1)}%</td><td>${(t1 - t0).toFixed(0)} ms</td><td>${(t2 - t1).toFixed(0)} ms</td><td>${sameBytes(back, data) ? "Exact ✓" : "Mismatch"}</td><td><a href="${url}" download="${file.name}.${c.ext}">Download</a></td></tr>`);
  }
};
