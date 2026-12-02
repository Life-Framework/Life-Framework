// Writes lettering.png, the paint overlay of the prison coverall (spec.json, worn BCR_1): stenciled black
// lettering on the vanilla 2048 x 2048 layout of Suit_Tanker_US_01 (route a, docs/asset-pipeline/clothing.md).
//   node tools/assets/prison-coverall/paint.mjs [out.png]       (same bytes every run)
//
// Where the panels sit in the atlas (read from a column-hue and a row-hue pass worn on the mannequin):
//   back panel        x 78..550, y 0..560, upright, hem band from y 500
//   wearer's right chest (image left of the zipper)  x ~130..385, y ~1100..2000, upright, y grows down the body;
//   a diagonal pocket zipper crosses x 135..295, y 1100..1260: the number sits below it (y 1274..1364);
//   the zipper is its right edge, so the number must end before x 385
// Words: "EVERON / CORRECTIONS" across the back. The plain lettering.png (the base coverall) has no chest number;
// each variant in spec.json (a booking number, #5662) gets lettering-<number>.png with "NO. / <number>" on the chest,
// and the booking dresses the prisoner in the variant whose number it assigns. Wear: slits across each letter (a
// stencil's bridges), the ink thinned in blotches and flecks, as on a coverall washed a few hundred times.
//   node tools/assets/prison-coverall/paint.mjs [out.png]            the base lettering
//   node tools/assets/prison-coverall/paint.mjs --variants           lettering-<number>.png for every spec.json variant
import { Canvas } from "../../outfits/uniform-paint/png.mjs";
import { fileURLToPath, pathToFileURL } from "node:url";
import { dirname, join } from "node:path";
import { readFileSync } from "node:fs";

const GLYPHS = {
  E: ["11111", "10000", "10000", "11110", "10000", "10000", "11111"],
  V: ["10001", "10001", "10001", "10001", "10001", "01010", "00100"],
  R: ["11110", "10001", "10001", "11110", "10100", "10010", "10001"],
  O: ["01110", "10001", "10001", "10001", "10001", "10001", "01110"],
  N: ["10001", "11001", "10101", "10101", "10011", "10001", "10001"],
  C: ["01110", "10001", "10000", "10000", "10000", "10001", "01110"],
  T: ["11111", "00100", "00100", "00100", "00100", "00100", "00100"],
  I: ["01110", "00100", "00100", "00100", "00100", "00100", "01110"],
  S: ["01111", "10000", "10000", "01110", "00001", "00001", "11110"],
  ".": ["00000", "00000", "00000", "00000", "00000", "01100", "01100"],
  0: ["01110", "10001", "10011", "10101", "11001", "10001", "01110"],
  1: ["00100", "01100", "00100", "00100", "00100", "00100", "01110"],
  2: ["01110", "10001", "00001", "00010", "00100", "01000", "11111"],
  3: ["11110", "00001", "00001", "01110", "00001", "00001", "11110"],
  4: ["00010", "00110", "01010", "10010", "11111", "00010", "00010"],
  5: ["11111", "10000", "11110", "00001", "00001", "10001", "01110"],
  6: ["00110", "01000", "10000", "11110", "10001", "10001", "01110"],
  7: ["11111", "00001", "00010", "00100", "01000", "01000", "01000"],
  8: ["01110", "10001", "10001", "01110", "10001", "10001", "01110"],
  9: ["01110", "10001", "10001", "01111", "00001", "00010", "01100"],
};

const INK = [14, 12, 11];

// Draws one line of glyphs centred on cx, top at y. u = the size of one font pixel. The gap between two
// glyphs is one pixel.
function line(cv, text, cx, y, u) {
  const w = text.length * 6 * u - u;
  let x = Math.round(cx - w / 2);
  for (const ch of text) {
    const g = GLYPHS[ch];
    if (!g) throw new Error(`no glyph for ${ch}`);
    for (let r = 0; r < 7; r++) for (let c = 0; c < 5; c++) {
      if (g[r][c] !== "1") continue;
      cv.rect(x + c * u, y + r * u, u, u, INK, 1);
    }
    x += 6 * u;
  }
}

// Deterministic value noise in 0..1.
function hash(x, y) {
  let h = (x * 374761393 + y * 668265263) | 0;
  h = Math.imul(h ^ (h >>> 13), 1274126177);
  return ((h ^ (h >>> 16)) >>> 0) / 4294967295;
}
function smooth(x, y, cell) {
  const gx = x / cell, gy = y / cell, x0 = Math.floor(gx), y0 = Math.floor(gy), fx = gx - x0, fy = gy - y0;
  const sx = fx * fx * (3 - 2 * fx), sy = fy * fy * (3 - 2 * fy);
  const a = hash(x0, y0), b = hash(x0 + 1, y0), c = hash(x0, y0 + 1), d = hash(x0 + 1, y0 + 1);
  return (a + (b - a) * sx) + ((c + (d - c) * sx) - (a + (b - a) * sx)) * sy;
}

// The booking numbers the pack ships a coverall for (spec.json "variants"), in file order.
export function variantNumbers() {
  const spec = JSON.parse(readFileSync(join(dirname(fileURLToPath(import.meta.url)), "spec.json"), "utf8"));
  return (spec.variants || []).map((v) => v.id);
}

// number: a booking number as text ("4471"), printed on the chest; omitted for the plain base coverall.
export function paint(number) {
  const S = 2048;
  const cv = new Canvas(S);
  const words = [[300, 100, 11, "EVERON"], [300, 232, 6, "CORRECTIONS"]];
  // back: two lines across the panel (centre x 314)
  line(cv, "EVERON", 300, 100, 11);
  line(cv, "CORRECTIONS", 300, 232, 6);
  // wearer's right chest: "NO." small over the number, ending before the zipper (x 385)
  if (number) {
    if (!/^[0-9]{4}$/.test(number)) throw new Error(`a booking number is four digits, got ${number}`);
    line(cv, "NO.", 296, 1274, 6);
    line(cv, number, 296, 1322, 6);
    words.push([296, 1274, 6, "NO."], [296, 1322, 6, number]);
  }

  // the stencil bridges: a thin slit across each line between font rows 3 and 4, cleared by hand (put() cannot erase)
  slits(cv, words);

  // wear: patchy fade and flecks, so the ink looks washed rather than printed
  for (let y = 0; y < S; y++) for (let x = 0; x < S; x++) {
    const i = (y * S + x) * 4 + 3;
    if (!cv.px[i]) continue;
    const blotch = smooth(x, y, 34), fleck = hash(x >> 1, y >> 1);
    let a = 0.97 - 0.25 * Math.max(0, blotch - 0.5) * 2;
    if (fleck > 0.95) a *= 0.35;
    cv.px[i] = Math.max(0, Math.min(1, a)) * 255;
  }
  return cv;
}

function slits(cv, lines) {
  for (const [cx, y, u, text] of lines) {
    const w = text.length * 6 * u - u, x0 = Math.round(cx - w / 2);
    const gy = y + Math.round(3.5 * u) - 1, gh = Math.max(2, Math.round(u * 0.16));
    for (let dy = 0; dy < gh; dy++) for (let x = x0; x < x0 + w; x++) cv.px[((gy + dy) * cv.w + x) * 4 + 3] = 0;
  }
}

if (process.argv[1] && import.meta.url === pathToFileURL(process.argv[1]).href) {
  const here = dirname(fileURLToPath(import.meta.url));
  if (process.argv[2] === "--variants") {
    for (const id of variantNumbers()) paint(id).save(join(here, `lettering-${id}.png`));
  } else paint().save(process.argv[2] || join(here, "lettering.png"));
}
