// tools/validation/validate-action-context-names.mjs
// inputs: addons/**/*.et, addons/**/*.layer, tools/lib/action-context-names.mjs, tools/validation/action-context-names-baseline.json
//
// An action is offered only through a UserActionContext whose ContextName is in its ParentContextList (#6377). A new
// context with no ContextName has an empty name, and a door's only context is the vanilla `SCR_DoorUserAction`, so an
// action that lists "default" there is bound to nothing: the island's reserve vault and substation switch, the bank vault
// and every door's lock, set-home and breach rows read `ctxs none` (no context carries them) and no player was offered
// them, while harness proofs that call the action directly passed. Name the context `ContextName "default"`, or list the
// context the entity really has (a door: "SCR_DoorUserAction").
//
// A chain with a base-game parent the machine cannot read (CI has no pak reader) is not judged; a door leaf overridden
// inside a building prefab is judged against the vanilla door context, which needs no pak. The vehicle rows found on
// 2026-12-02 were bound to their vanilla contexts in #6409; the layer rows only a town pass may edit (frozen annex,
// DebugWorld street and island layers) are in the baseline, which only shrinks.
//
// red-proof: tools/validation/action-context-names-selftest.mjs (an unnamed context with a "default" action fails, the
// named one passes). Observed 2026-12-02 on the tree before the fix: it fails on LF_BankVault.et
// LF_BankRobAction, LF_ReserveSubstationSwitch.et LF_ReserveSubstationCutAction and EL_Door_Base.et LF_HouseLockAction.
import { readFileSync } from "node:fs";
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";
import { findOrphanActions } from "../lib/action-context-names.mjs";

const root = join(dirname(fileURLToPath(import.meta.url)), "..", "..");
const baselinePath = join(dirname(fileURLToPath(import.meta.url)), "action-context-names-baseline.json");
const baseline = new Set(JSON.parse(readFileSync(baselinePath, "utf8")).rows);
const keyOf = (o) => `${o.path}|${o.entity ?? ""}|${o.cls}`;

const found = findOrphanActions(root);
const seen = new Set();
let bad = 0;
for (const o of found) {
  const key = keyOf(o);
  seen.add(key);
  if (baseline.has(key)) continue;
  bad++;
  const where = o.entity ? `${o.path} ${o.entity}` : o.path;
  console.log(`ERROR ${where}: ${o.cls} lists [${o.parents.join(", ")}] but the entity's contexts are [${o.contexts.join(", ") || "(unnamed)"}], so no player is offered it; add ContextName "default" to the context, or list the context it really has`);
}
const stale = [...baseline].filter((k) => !seen.has(k));
if (stale.length && found.length) {
  for (const k of stale) console.log(`NOTE baseline row no longer found, remove it: ${k}`);
}
if (bad) {
  console.log(`validate-action-context-names: FAILED (${bad} action(s) bound to no context)`);
  process.exit(1);
}
console.log(`validate-action-context-names: OK (${found.length} baselined finding(s), baseline ${baseline.size})`);
