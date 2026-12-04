// validate-locks-fresh - every island lock layer matches what `node tools/town/locks.mjs <place>` writes (#6923).
// inputs: addons/LF_Everon1989/Worlds/MainWorld/MainWorld_Layers/Locks_*.layer, docs/everon/places/**/purpose.json, docs/everon/places/**/dossier.json, docs/everon/places/**/homes.json, docs/everon/places/**/resident-homes.json, tools/town/locks.mjs
//
// A lock marker (LF_BuildingLock.et) makes every door of its building refuse to open. The marker is generated from the place's
// purpose.json: a building whose slot is fitted (status exists/flight), a home that got a house marker, a D1 chapel or a side shed of
// a fitted business gets none. Fit a slot, edit purpose.json or homes.json, and forget `node tools/town/locks.mjs <place>`, and the
// old marker stays: a hall and two pubs players needed to enter were locked that way (fixed in #6998-#7000).
//
// This runs the logic of `locks.mjs <place> --check` for every place that has a Locks_<place>.layer. Pure file reads (no Workbench,
// no game install), so it runs on the GitHub runner too. It fails naming the place, the stale or missing marker and the fix command.
//
// red-proof: tools/validation/locks-fresh-selftest.mjs plants a lock on a fitted slot (stale), drops a wanted one (missing) and flips
// a sign key (changed); the clean tree passes.
import { existsSync, readdirSync } from "node:fs";
import { dirname, join, resolve } from "node:path";
import { fileURLToPath, pathToFileURL } from "node:url";
import { checkPlace, LAYER_DIR } from "../town/locks.mjs";

const ROOT = resolve(dirname(fileURLToPath(import.meta.url)), "..", "..");

/** The places that have a Locks_<place>.layer under `root`, sorted. */
export function lockPlaces(root) {
  const dir = join(root, LAYER_DIR);
  if (!existsSync(dir)) return [];
  return readdirSync(dir)
    .map((f) => /^Locks_([a-z0-9][a-z0-9-]*)\.layer$/.exec(f)?.[1])
    .filter(Boolean)
    .sort();
}

/** -> { fails: [string], places: number, locks: number } for the tree under `root`. */
export function checkLocksFresh(root) {
  const fails = [];
  let locks = 0;
  const places = lockPlaces(root);
  for (const place of places) {
    const r = checkPlace(root, place);
    locks += r.locks;
    if (r.ok) continue;
    const fix = `node tools/town/locks.mjs ${place}`;
    for (const p of r.problems) fails.push(`${place}: ${p.kind} ${p.msg}. Fix: ${fix}, then commit ${LAYER_DIR}/Locks_${place}.layer`);
    if (!r.problems.length) fails.push(`${place}: the lock layer differs from the rules. Fix: ${fix}`);
  }
  return { fails, places: places.length, locks };
}

if (process.argv[1] && pathToFileURL(resolve(process.argv[1])).href === import.meta.url) {
  const { fails, places, locks } = checkLocksFresh(process.env.LF_LOCKS_FRESH_ROOT || ROOT);
  if (fails.length) {
    console.log(fails.map((f) => `FAIL ${f}`).join("\n"));
    console.log(`validate-locks-fresh: ${fails.length} problem(s) in ${places} place(s).`);
    process.exit(1);
  }
  console.log(`validate-locks-fresh: OK (${places} place(s), ${locks} lock marker(s) match locks.mjs)`);
}
