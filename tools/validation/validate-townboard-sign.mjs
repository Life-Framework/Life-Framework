// No LF_TownBoard row sets a sign id other than town_map.
// inputs: addons/**/*.layer, addons/**/*.et, tools/town/kits/**, tools/lib/townboard-sign.mjs
//
// `LF_TownBoard.et` always draws the nine town cards and ignores `LF_SignComponent.m_sSignId`, so a row
// that sets `m_sSignId "price_board"` or a supply-notice id prints the town map where the author meant a
// notice. The lighthouse drop boards shipped that way (fixed by #5597, #5602 to #5605 with
// `LF_Sign_Posts.et`) and so did the Montignac fuel depot board. Use a sign prefab (`LF_Sign_Posts.et`,
// `LF_Sign_Board.et`, ...) for any other text. The one id the board may carry is `town_map`, which the
// arrival quest step `sign.read:town_map` and `LF_Places.Find` look up.
//
// Scope, tracked files only: `.layer` and `.et` under addons/ and tools/, and the kit rows in
// tools/town/kits/*.json. LF_TOWNBOARD_ROOT points the scan at another tree (the selftest).
//
// red-proof: 2026-11-30, tools/validation/townboard-sign-selftest.mjs plants a layer and a kit row that
// give the town board `price_board`: `FAIL addons/.../Place_x.layer:5`, exit 1; before the depot fix the
// real tree held 2 such rows (Place_montignac_depot.layer and the fuel-depot kit).
import { execFileSync } from "node:child_process";
import { existsSync, readdirSync, readFileSync, statSync } from "node:fs";
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";
import { ALLOWED_SIGN_ID, kitTownBoardSignIds, layerTownBoardSignIds } from "../lib/townboard-sign.mjs";

const root = process.env.LF_TOWNBOARD_ROOT || join(dirname(fileURLToPath(import.meta.url)), "..", "..");
const SCOPES = ["addons", "tools"];

function walk(dir, rel, out) {
  for (const name of readdirSync(dir)) {
    if (name === ".git" || name === "node_modules") continue;
    const p = join(dir, name);
    const r = rel ? `${rel}/${name}` : name;
    if (statSync(p).isDirectory()) walk(p, r, out);
    else out.push(r);
  }
}

function listFiles() {
  if (existsSync(join(root, ".git"))) {
    const out = execFileSync("git", ["-C", root, "ls-files", "-z", "--", ...SCOPES], { encoding: "utf8", maxBuffer: 1 << 28 });
    return out.split("\0").filter(Boolean);
  }
  const files = [];
  for (const s of SCOPES) if (existsSync(join(root, s))) walk(join(root, s), s, files);
  return files;
}

const bad = [];
let scanned = 0;
for (const f of listFiles()) {
  const isLayer = f.endsWith(".layer") || f.endsWith(".et");
  const isKit = /^tools\/town\/kits\/[^/]+\.json$/.test(f);
  if (!isLayer && !isKit) continue;
  if (!existsSync(join(root, f))) continue;
  const text = readFileSync(join(root, f), "utf8");
  if (!text.includes("LF_TownBoard") && !text.includes("EE587A113AF85FC5")) continue;
  scanned++;
  if (isLayer) {
    for (const b of layerTownBoardSignIds(text)) bad.push(`FAIL ${f}:${b.line} LF_TownBoard sets m_sSignId "${b.id}"`);
  } else {
    let json;
    try {
      json = JSON.parse(text);
    } catch (e) {
      bad.push(`FAIL ${f} is not valid JSON: ${e.message}`);
      continue;
    }
    for (const b of kitTownBoardSignIds(json)) bad.push(`FAIL ${f} row "${b.row}" LF_TownBoard sets m_sSignId "${b.id}"`);
  }
}

if (bad.length) {
  console.log(bad.join("\n"));
  console.log(
    `validate-townboard-sign: ${bad.length} row(s). The town board ignores its sign id and draws the town map; ` +
      `use LF_Sign_Posts.et or another sign prefab for any text; the board's only id is "${ALLOWED_SIGN_ID}".`
  );
  process.exit(1);
}
console.log(`validate-townboard-sign: OK (${scanned} file(s) with a town board)`);
