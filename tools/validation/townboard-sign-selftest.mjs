// tools/validation/townboard-sign-selftest.mjs - validate-townboard-sign.
// inputs: tools/validation/validate-townboard-sign.mjs, tools/lib/townboard-sign.mjs, tools/validation/townboard-sign-selftest.mjs
//
// Runs the validator over a throwaway tree:
//   - a town board with `m_sSignId "town_map"` passes (the quest and LF_Places look it up by that id);
//   - a town board layer entity or a kit row with `price_board` fails, naming file and line or row;
//   - a sign prefab (LF_Sign_Posts.et) with `price_board` is not its business.
//
// red-proof: 2026-11-30 with the id comparison in layerTownBoardSignIds always true, "a town_map board
// passes" printed FAIL; with the prefab test never matching, "a price_board town board layer fails"
// printed FAIL.
import { spawnSync } from "node:child_process";
import { mkdirSync, rmSync, writeFileSync } from "node:fs";
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";
import { kitTownBoardSignIds, layerTownBoardSignIds } from "../lib/townboard-sign.mjs";
import { scratchDir } from "../lib/scratch.mjs";

let failed = 0;
const check = (ok, msg) => {
  console.log(`${ok ? "PASS" : "FAIL"}  ${msg}`);
  if (!ok) failed++;
};

const BOARD = '"{EE587A113AF85FC5}Prefabs/Props/Signs/LF_TownBoard.et"';
const POSTS = '"{7863BDC6872929FF}Prefabs/Props/Signs/LF_Sign_Posts.et"';
const layer = (prefab, id) =>
  `GenericEntity Fit_x_board : ${prefab} {\n components {\n  LF_SignComponent "{CB0DD0E500C1A1EE}" {\n   m_sSignId "${id}"\n  }\n }\n coords 1 2 3\n}\n`;

const here = dirname(fileURLToPath(import.meta.url));
const validator = join(here, "validate-townboard-sign.mjs");
const dir = scratchDir("lf-townboard-sign-");
const layers = join(dir, "addons", "LF_Everon1989", "Worlds", "MainWorld", "MainWorld_Layers");
const kits = join(dir, "tools", "town", "kits");
for (const d of [layers, kits]) mkdirSync(d, { recursive: true });
const run = () => spawnSync(process.execPath, [validator], { env: { ...process.env, LF_TOWNBOARD_ROOT: dir }, encoding: "utf8" });
const kit = (id) => JSON.stringify({ rows: [{ id: "board", prefab: "{EE587A113AF85FC5}Prefabs/Props/Signs/LF_TownBoard.et", config: [{ component: "LF_SignComponent", set: { m_sSignId: `"${id}"` } }] }] });

try {
  check(layerTownBoardSignIds(layer(BOARD, "town_map")).length === 0, "a town_map board passes (helper)");
  check(layerTownBoardSignIds(layer(BOARD, "price_board")).map((b) => b.line).join() === "4", "a price_board board reports the 1-based line of its m_sSignId");
  check(layerTownBoardSignIds(layer(POSTS, "price_board")).length === 0, "a sign prefab with that id is not flagged (helper)");
  check(kitTownBoardSignIds(JSON.parse(kit("town_map"))).length === 0, "a kit row with town_map passes (helper)");
  check(kitTownBoardSignIds(JSON.parse(kit("price_board")))[0]?.id === "price_board", "a kit row with price_board is flagged (helper)");

  writeFileSync(join(layers, "Place_x_board.layer"), layer(BOARD, "town_map") + layer(POSTS, "supply_drop"));
  writeFileSync(join(kits, "board.json"), kit("town_map"));
  let r = run();
  check(r.status === 0, `a town_map board and a sign prefab pass (${r.stdout.trim()})`);

  writeFileSync(join(layers, "Place_y_depot.layer"), layer(BOARD, "price_board"));
  r = run();
  check(r.status === 1 && /Place_y_depot\.layer:4 /.test(r.stdout), `a price_board town board layer fails (${r.stdout.trim().split("\n")[0]})`);
  rmSync(join(layers, "Place_y_depot.layer"));

  writeFileSync(join(kits, "fuel-depot.json"), kit("price_board"));
  r = run();
  check(r.status === 1 && /fuel-depot\.json row "board"/.test(r.stdout), `a price_board town board kit row fails (${r.stdout.trim().split("\n")[0]})`);
  rmSync(join(kits, "fuel-depot.json"));

  r = run();
  check(r.status === 0, "passes again once the bad rows are gone");
} finally {
  rmSync(dir, { recursive: true, force: true });
}

if (failed) {
  console.log(`townboard-sign-selftest: ${failed} FAIL`);
  process.exit(1);
}
console.log("townboard-sign-selftest: OK");
