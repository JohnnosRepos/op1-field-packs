// Runs page_shot.wasm and writes its three pictures as PPM files: node tests/page_shot.js <wasm> <folder>
const fs = require("fs");
const [wasm, dir] = process.argv.slice(2);
WebAssembly.instantiate(fs.readFileSync(wasm)).then(({instance}) => {
  const ex = instance.exports;
  ["page", "shift", "turned"].forEach((name, stage) => {
    const px = new Uint16Array(ex.memory.buffer, ex.shot(stage), 480 * 224), rgb = Buffer.alloc(480 * 224 * 3);
    for (let i = 0; i < px.length; i++) { const p = px[i]; rgb[i * 3] = (p >> 11) << 3; rgb[i * 3 + 1] = ((p >> 5) & 63) << 2; rgb[i * 3 + 2] = (p & 31) << 3; }
    fs.writeFileSync(`${dir}/${name}.ppm`, Buffer.concat([Buffer.from("P6 480 224 255\n"), rgb]));
  });
  console.log("preset now", ex.value(0), "tone", ex.value(1), "split", ex.value(4));
  // pan: the share of 1000 movement notes that leave the middle, and anchor notes that do (none)
  console.log("pan out of 1000:", [50, 60, 75, 100, 40, 25, 0].map(v => `${v}:${ex.pan_out(v, 1000, 0)}`).join(" "),
              "anchors:", ex.pan_out(100, 100, 1) + ex.pan_out(0, 100, 1));
});
