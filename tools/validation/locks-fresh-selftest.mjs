// tools/validation/locks-fresh-selftest.mjs - validate-locks-fresh (#6923).
// inputs: tools/validation/validate-locks-fresh.mjs, tools/town/locks.mjs, tools/validation/locks-fresh-selftest.mjs
//
// Builds a throwaway island place (purpose.json + dossier.json + Locks_<place>.layer) and plants each case:
//   - the layer `locks.mjs` writes passes;
//   - a slot fitted after the layer was written (status flips to exists) leaves a stale marker: fails, naming place, marker and the fix command;
//   - a planned building whose marker was deleted is missing: fails;
//   - a marker with the wrong sign key is changed: fails;
//   - a hand edit between markers fails;
//   - a place with a purpose.json but no Locks layer is not checked (only a Locks_<place>.layer puts a place in scope);
//   - rerunning the fix command's logic (writing the rendered layer) makes the failing tree pass.
//
// red-proof: 2026-12-04, validate-locks-fresh.mjs run on main before #7000 merged failed "morton: stale marker Lock_morton_sp_b04" (real red);
// after the merge it passed. This selftest plants the stale case on a fitted slot plus missing, changed, hand-edit and no-purpose.json cases.
import { mkdirSync, writeFileSync } from "node:fs";
import { dirname, join } from "node:path";
import { scratchDir } from "../lib/scratch.mjs";
import { buildLocks, LAYER_DIR, layerPath, loadPlace, renderLayer } from "../town/locks.mjs";
import { checkLocksFresh } from "./validate-locks-fresh.mjs";

let failed = 0;
const check = (ok, msg) => {
  console.log(`${ok ? "PASS" : "FAIL"}  ${msg}`);
  if (!ok) failed++;
};

const root = scratchDir("lf-locks-fresh-");
const put = (rel, text) => {
  const f = join(root, ...rel.split("/"));
  mkdirSync(dirname(f), { recursive: true });
  writeFileSync(f, text);
};
const row = (id, purpose, use, extra = {}) => ({ id, purpose, use, status: "planned", card: "L0", ...extra });
const dossier = (ids) => ({ buildings: ids.map((id, i) => ({ id, footprint: { cx: 100 + i, cz: 200 + i }, y: 10 + i })) });
const IDS = ["b01", "b02", "b03"];

// `fitted` flips b02 (a pub) to a fitted slot.
const setPurpose = (fitted) =>
  put(
    "docs/everon/places/testville/purpose.json",
    JSON.stringify({ buildings: [row("sp:b01", "a", "farmhouse", { card: "H1" }), row("sp:b02", "b", "pub", fitted ? { status: "exists", card: "EXISTS" } : {}), row("sp:b03", "e", "barn: Propriété privée")] }),
  );
put("docs/everon/places/testville/dossier.json", JSON.stringify(dossier(IDS)));
// a second place, purpose only: no Locks layer, so out of scope
put("docs/everon/places/quietville/purpose.json", JSON.stringify({ buildings: [row("sp:b01", "b", "shop")] }));
put("docs/everon/places/quietville/dossier.json", JSON.stringify(dossier(["b01"])));

// the layer `locks.mjs testville` writes for the current rows
const write = () => {
  const { locks } = buildLocks(loadPlace(root, "testville"));
  const text = renderLayer("testville", locks);
  put(`${LAYER_DIR}/Locks_testville.layer`, text);
  return text;
};
const run = () => checkLocksFresh(root);
const fixLine = "node tools/town/locks.mjs testville";

setPurpose(false);
const clean = write();
let r = run();
check(r.fails.length === 0 && r.places === 1 && r.locks === 3, `a layer locks.mjs wrote passes (${r.fails.join("; ")})`);

// stale: b02 fitted after the layer was written
setPurpose(true);
r = run();
check(
  r.fails.length === 1 && r.fails[0].includes("testville") && r.fails[0].includes("stale") && r.fails[0].includes("Lock_testville_sp_b02") && r.fails[0].includes(fixLine),
  `a lock on a fitted slot fails, naming the place, the marker and the fix command (${r.fails.join("; ")})`,
);
write();
check(run().fails.length === 0, "rewriting the layer (the fix) makes it pass");

// missing: b02 planned again but its marker gone
setPurpose(false);
put(`${LAYER_DIR}/Locks_testville.layer`, clean.replace(/GenericEntity Lock_testville_sp_b02[\s\S]*?^}\n/m, ""));
r = run();
check(r.fails.length === 1 && r.fails[0].includes("missing") && r.fails[0].includes("Lock_testville_sp_b02") && r.fails[0].includes(fixLine), `a wanted marker the layer lacks fails (${r.fails.join("; ")})`);

// changed: wrong sign key
put(`${LAYER_DIR}/Locks_testville.layer`, clean.replace("Lock_Private", "Lock_Closed"));
r = run();
check(r.fails.length === 1 && r.fails[0].includes("changed") && r.fails[0].includes("Lock_testville_sp_b03"), `a marker with the wrong sign key fails (${r.fails.join("; ")})`);

// hand edit between the markers
put(`${LAYER_DIR}/Locks_testville.layer`, clean + "// hand edit\n");
r = run();
check(r.fails.length === 1 && r.fails[0].includes("testville") && r.fails[0].includes(fixLine), `a hand edit outside the markers fails (${r.fails.join("; ")})`);

// a Locks layer for a place with no purpose.json is unreadable
put(`${LAYER_DIR}/Locks_ghostville.layer`, "\n");
r = run();
check(r.fails.some((f) => f.startsWith("ghostville:") && f.includes("purpose.json")), "a Locks layer whose place has no purpose.json fails");

console.log(`locks-fresh-selftest: ${failed ? "FAIL" : "OK"}`);
process.exit(failed ? 1 : 0);
