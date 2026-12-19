// Runs page_shot.wasm and writes its six pictures as PPM files: node tests/page_shot.js <wasm> <folder>
const fs = require("fs");
const [wasm, dir] = process.argv.slice(2);
WebAssembly.instantiate(fs.readFileSync(wasm)).then(({instance}) => {
  const ex = instance.exports;
  ["page", "shift", "turned", "fx", "fxshift", "hint", "drums", "drumshift", "fav", "favgenre", "favnext", "favback", "duo", "duoshift"].forEach((name, stage) => {
    const px = new Uint16Array(ex.memory.buffer, ex.shot(stage), 480 * 224), rgb = Buffer.alloc(480 * 224 * 3);
    for (let i = 0; i < px.length; i++) { const p = px[i]; rgb[i * 3] = (p >> 11) << 3; rgb[i * 3 + 1] = ((p >> 5) & 63) << 2; rgb[i * 3 + 2] = (p & 31) << 3; }
    fs.writeFileSync(`${dir}/${name}.ppm`, Buffer.concat([Buffer.from("P6 480 224 255\n"), rgb]));
  });
console.log('preset memory:', ex.preset_mem_check() || 'all good');
  console.log("preset now", ex.value(0), "more", ex.value(8), "tone", ex.value(1), "split", ex.value(4), "fx", [0,1,2,3,4,5,6,7,8,9].map(i => ex.fx_value(i)).join(" "));
  console.log("favourites: click taken", ex.fav_info(0), "writes", ex.fav_info(1), "file bytes", ex.fav_info(2), "marked", ex.fav_info(3),
              "in favourites", ex.fav_info(4), "then", ex.fav_info(5), ex.fav_info(6), ex.fav_info(7));
  console.log("favourites: flagship first", ex.fav_info(8), "back one ->", ex.fav_info(9), "in favourites", ex.fav_info(10), "last favourite", ex.fav_info(11));
  { const k = ex.fx_clicks(), pre = ex.value(0);
    console.log("fx clicks: chorus", k & 255, "mix", (k >> 8) & 255, "speed", (k >> 16) & 255, "(preset", pre + ")"); }
  console.log("drums", [0,1,2,3,4,5,6,7].map(i => ex.drum_value(i)).join(" "));
  // (14 Dec 2026) MORPH swept on the engine's page for every preset, dragonfly fx's and the drums', its steps 1, 2, 3
  // and 5 frames apart: how many times any side label went between white and grey while it turned (0 = steady)
  { let n = 0; for (const every of [1, 2, 3, 5]) { for (let p = 0; p < 323; p++) n += ex.morph_sweep(0, p, every, Math.min(8, ex.assign_count(p)));
      n += ex.morph_sweep(1, 66, every, 6) + ex.morph_sweep(2, 0, every, 4); }
    console.log("morph label colour changes while turning:", n); }
  // pan: the share of 1000 movement notes that leave the middle, and anchor notes that do (none)
  console.log("pan out of 1000:", [50, 60, 75, 100, 40, 25, 0].map(v => `${v}:${ex.pan_out(v, 1000, 0)}`).join(" "),
              "anchors:", ex.pan_out(100, 100, 1) + ex.pan_out(0, 100, 1));
});
