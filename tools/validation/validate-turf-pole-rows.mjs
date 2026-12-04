// tools/validation/validate-turf-pole-rows.mjs
// inputs: addons/LF_Everon1989/Configs/Sites/*.conf, addons/LF_Everon1989/Worlds/MainWorld/**/*.layer
//
// The pack's turf pole table (`Configs/Sites/LF_TurfPoles_Everon1989.conf`, an LF_SitesConfig overlay) holds one
// row per village pole, keyed by the pole id the layer sets on `LF_TurfPoleComponent.m_sPoleId`. A pole with no row
// still works (its radius falls back to the prefab's 30 m), but the table is the one place a village's pole is
// tuned, so a pole fitted later than the table was written must get its row in the same change (#7015: seven
// poles, Tyrone to Le Moule, had none). This fails a MainWorld layer pole id with no `m_sHideoutId` row.
//
// red-proof: tools/validation/turf-pole-rows-selftest.mjs feeds a layer whose pole has no row.
import { readFileSync, readdirSync, existsSync } from "node:fs";
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";

// The pole ids a layer's text sets, in order.
export function poleIdsOf(layerText) {
  const ids = [];
  for (const m of layerText.matchAll(/LF_TurfPoleComponent\s+"[^"]*"\s*\{([^}]*)\}/g)) {
    const id = /m_sPoleId\s+"([^"]*)"/.exec(m[1])?.[1];
    if (id) ids.push(id);
  }
  return ids;
}

// The row ids of a pole table's text.
export function rowIdsOf(confText) {
  return [...confText.matchAll(/m_sHideoutId\s+"([^"]*)"/g)].map((m) => m[1]);
}

// [{ id, file }] for every pole id with no row.
export function missingRows(layers, tableText) {
  const rows = new Set(rowIdsOf(tableText));
  const out = [];
  for (const { file, text } of layers) {
    for (const id of poleIdsOf(text)) if (!rows.has(id)) out.push({ id, file });
  }
  return out;
}

if (process.argv[1] && process.argv[1].split("\\").join("/").endsWith("validate-turf-pole-rows.mjs")) {
  const root = join(dirname(fileURLToPath(import.meta.url)), "..", "..");
  const pack = join(root, "addons", "LF_Everon1989");
  const table = join(pack, "Configs", "Sites", "LF_TurfPoles_Everon1989.conf");
  const dir = join(pack, "Worlds", "MainWorld", "MainWorld_Layers");
  if (!existsSync(table) || !existsSync(dir)) {
    console.log("validate-turf-pole-rows: OK (no pole table or no MainWorld layers)");
    process.exit(0);
  }
  const layers = readdirSync(dir)
    .filter((n) => n.endsWith(".layer"))
    .map((n) => ({ file: n, text: readFileSync(join(dir, n), "utf8") }));
  const bad = missingRows(layers, readFileSync(table, "utf8"));
  for (const b of bad) console.log(`FAIL ${b.file}: turf pole "${b.id}" has no row in Configs/Sites/LF_TurfPoles_Everon1989.conf (add an LF_SiteRuleDef with m_sHideoutId "${b.id}", radius 30, inner radius 10, a new GUID)`);
  if (bad.length) process.exit(1);
  console.log("validate-turf-pole-rows: OK");
}
