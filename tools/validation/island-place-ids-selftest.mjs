// tools/validation/island-place-ids-selftest.mjs - validate-island-place-ids (#6768).
// inputs: tools/validation/validate-island-place-ids.mjs, tools/validation/island-place-ids-selftest.mjs, tools/map/lib/layers.mjs
//
// Builds a throwaway island with one place prefab and plants each case:
//   - distinct ids pass;
//   - a layer that copies another place's id fails (new);
//   - an id that only the prefab default carries (the layer does not override it) fails (new);
//   - the same pair under a baseline row passes, a third copy over it fails, and a row nothing matches any more fails (stale);
//   - an ordered place (`m_iOrder`) keeps `id#order` apart.
//
// red-proof: 2026-12-04, run before validate-island-place-ids.mjs existed the import failed (exit 1); with it, the
// copied-id and prefab-default cases print the `new:` line and the clean cases pass.
import { mkdirSync, writeFileSync } from "node:fs";
import { join } from "node:path";
import { scratchDir } from "../lib/scratch.mjs";
import { checkIslandPlaceIds } from "./validate-island-place-ids.mjs";

let failed = 0;
const check = (ok, msg) => {
  console.log(`${ok ? "PASS" : "FAIL"}  ${msg}`);
  if (!ok) failed++;
};

const PREFAB = "{1111111111111111}Prefabs/Place_Barkeeper.et";
const comp = (kind, id, order) =>
  `  LF_PlaceComponent "{43954724202F2C18}" {\n${kind ? `   m_sKind "${kind}"\n` : ""}${id ? `   m_sId "${id}"\n` : ""}${order === undefined ? "" : `   m_iOrder ${order}\n`}  }\n`;
const entity = (name, c, prefab = "") =>
  `GenericEntity ${name}${prefab ? ` : "${prefab}"` : ""} {\n components {\n${c} }\n coords 1 2 3\n}\n`;

const dir = scratchDir("lf-island-place-ids-");
const layers = join(dir, "addons", "LF_Everon1989", "Worlds", "MainWorld", "MainWorld_Layers");
const prefabs = join(dir, "addons", "LF_Everon1989", "Prefabs");
for (const d of [layers, prefabs, join(dir, "addons", "LifeFramework")]) mkdirSync(d, { recursive: true });
writeFileSync(join(prefabs, "Place_Barkeeper.et"), `GenericEntity : "{0000000000000000}Prefabs/Base.et" {\n components {\n${comp("Townsfolk", "barkeeper")} }\n}\n`);
writeFileSync(join(prefabs, "Base.et"), "GenericEntity {\n}\n");

const set = (layerText, baseline = { rows: [] }) => {
  writeFileSync(join(layers, "Place_test.layer"), layerText);
  return checkIslandPlaceIds(dir, baseline).fails;
};

let fails = set(entity("A", comp("Shop", "a")) + entity("B", comp("Shop", "b")) + entity("C", comp("Depot", "a")));
check(fails.length === 0, `distinct (kind, id) pairs pass, a shared id under another kind too (${fails.join("; ")})`);

fails = set(entity("A", comp("Shop", "copied")) + entity("B", comp("Shop", "copied")));
check(fails.some((f) => f.startsWith("new:") && f.includes("Shop 'copied'") && f.includes("2 times")), "a copied id fails");

fails = set(entity("Pub1", "", PREFAB) + entity("Pub2", "", PREFAB));
check(fails.some((f) => f.startsWith("new:") && f.includes("Townsfolk 'barkeeper'")), "two entities on a prefab default id fail");

fails = set(entity("Pub1", "", PREFAB) + entity("Pub2", comp("", "barkeeper.second"), PREFAB));
check(fails.length === 0, "a layer override of the prefab id passes");

const twice = entity("A", comp("Shop", "copied")) + entity("B", comp("Shop", "copied"));
fails = set(twice, { rows: [{ kind: "Shop", id: "copied", count: 2 }] });
check(fails.length === 0, "a baselined duplicate passes");

fails = set(twice + entity("C", comp("Shop", "copied")), { rows: [{ kind: "Shop", id: "copied", count: 2 }] });
check(fails.some((f) => f.startsWith("new:") && f.includes("3 times")), "a third copy over the baseline fails");

fails = set(entity("A", comp("Shop", "copied")), { rows: [{ kind: "Shop", id: "copied", count: 2 }] });
check(fails.some((f) => f.startsWith("stale:")), "a baseline row the layers no longer match fails");

fails = set(entity("A", comp("Gate", "course", 0)) + entity("B", comp("Gate", "course", 1)));
check(fails.length === 0, "ordered places keep id#order apart");

fails = set(entity("A", comp("Gate", "course", 0)) + entity("B", comp("Gate", "course", 0)));
check(fails.some((f) => f.startsWith("new:") && f.includes("course#0")), "the same ordered slot twice fails");

process.exit(failed ? 1 : 0);
