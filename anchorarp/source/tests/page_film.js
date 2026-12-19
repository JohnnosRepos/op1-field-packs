// Runs page_shot.wasm and writes a film of one scene as an animated GIF: node tests/page_film.js <wasm> <stage> <frames> <out.gif>
// (stage as page_shot.cpp's shot(); each frame a tenth of a second on). A small GIF writer: one palette of the 256
// commonest colours, the rest to the nearest.
const fs = require("fs");
const [wasm, stage, count, out] = process.argv.slice(2);
WebAssembly.instantiate(fs.readFileSync(wasm)).then(({instance}) => {
  const ex = instance.exports, W = 480, H = 224, frames = [];
  let p = ex.shot(+stage);
  for (let f = 0; f < +count; f++) { frames.push(new Uint16Array(ex.memory.buffer, p, W * H).slice()); p = ex.step(); }
  const freq = new Map();
  for (const fr of frames) for (const v of fr) freq.set(v, (freq.get(v) || 0) + 1);
  const pal = [...freq.entries()].sort((a, b) => b[1] - a[1]).slice(0, 256).map(e => e[0]);
  const rgb = v => [(v >> 11) << 3, ((v >> 5) & 63) << 2, (v & 31) << 3];
  const pr = pal.map(rgb), map = new Map();
  pal.forEach((v, i) => map.set(v, i));
  const index = v => {
    if (map.has(v)) return map.get(v);
    const [r, g, b] = rgb(v); let best = 0, bd = 1e9;
    pr.forEach(([R, G, B], i) => { const d = (R - r) ** 2 + (G - g) ** 2 + (B - b) ** 2; if (d < bd) { bd = d; best = i; } });
    map.set(v, best); return best;
  };
  const bytes = [];
  const put = (...b) => bytes.push(...b), word = v => put(v & 255, v >> 8);
  put(...Buffer.from("GIF89a")); word(W); word(H); put(0xf7, 0, 0);
  for (let i = 0; i < 256; i++) put(...(pr[i] || [0, 0, 0]));
  put(0x21, 0xff, 11, ...Buffer.from("NETSCAPE2.0"), 3, 1, 0, 0, 0);
  for (const fr of frames) {
    put(0x21, 0xf9, 4, 0, 10, 0, 0, 0);   // a tenth of a second
    put(0x2c); word(0); word(0); word(W); word(H); put(0);
    put(8);
    // LZW, codes from 9 bits, a clear code when the table is full
    const out = []; let acc = 0, nbits = 0;
    const emit = (code, size) => { acc |= code << nbits; nbits += size; while (nbits >= 8) { out.push(acc & 255); acc >>= 8; nbits -= 8; } };
    const CLEAR = 256, END = 257; let dict = new Map(), next = 258, size = 9;
    emit(CLEAR, size);
    let w = index(fr[0]);
    for (let i = 1; i < fr.length; i++) {
      const k = index(fr[i]), key = w * 256 + k;
      if (dict.has(key)) { w = dict.get(key); continue; }
      emit(w, size);
      if (next < 4096) { dict.set(key, next++); if (next > (1 << size) && size < 12) size++; }
      else { emit(CLEAR, size); dict = new Map(); next = 258; size = 9; }
      w = k;
    }
    emit(w, size); emit(END, size);
    if (nbits) out.push(acc & 255);
    for (let i = 0; i < out.length; i += 255) { const blk = out.slice(i, i + 255); put(blk.length, ...blk); }
    put(0);
  }
  put(0x3b);
  fs.writeFileSync(out, Buffer.from(bytes));
});
