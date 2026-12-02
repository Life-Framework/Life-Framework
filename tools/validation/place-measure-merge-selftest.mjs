// tools/validation/place-measure-merge-selftest.mjs
// inputs: tools/place/**, tools/lib/**, tools/validation/place-measure-merge-selftest.mjs
//
// #4506: `place measure` rewrote tools/place/prefab-bounds.json from the prefabs the current layers use, so every row
// another branch had added (LF_Payphone, FieldDressing, MorphineInjection, SalineBag, Backpack_ALICE_Medium) vanished and
// agents hand-inserted a row again. It now MERGES: only the prefabs it measured are replaced; `place measure <prefab>...`
// measures just the named ones. The whole command runs on a scratch file with fixed answers (no game files).
//
// red-proof: 2026-12-01 (#4506), written first: against the overwrite (mergeBoundsDoc did not exist, the import failed);
// with mergeBoundsDoc reduced to `{ unmeasured: noMesh, prefabs: measured }` (the old overwrite) the run printed
// `FAIL a full re-measure dropped the unrelated row LF_Payphone`, `FAIL ... a named measure must keep every other row`
// and exited 1; restored, it passes.
import { readFileSync, writeFileSync } from "node:fs";
import { join } from "node:path";
import { scratchDir } from "../lib/scratch.mjs";
import { removeScratch } from "../lib/selftest-git.mjs";
import { PlaceError, cmdMeasure, mergeBoundsDoc, readBoundsDoc, renderBoundsDoc } from "../place/place.mjs";

const failures = [];
const check = (ok, msg) => {
  if (!ok) failures.push(msg);
};

const row = (mesh, y = 1) => ({ cls: "GenericEntity", mesh, bounds: { min: [-0.5, 0, -0.5], max: [0.5, y, 0.5] }, scale: 1, dynamic: false });
const PAYPHONE = "Prefabs/Comms/LF_Payphone.et";
const MORPHINE = "Prefabs/Items/Medicine/MorphineInjection_01.et";
const BACKPACK = "Prefabs/Items/Equipment/Backpacks/Backpack_ALICE_Medium.et";
const CRATE = "Prefabs/Props/Crate_01.et";
const BARREL = "Prefabs/Props/Barrel_01.et";
const MANAGER = "Prefabs/World/Manager.et";

// The answers the "pak" gives: CRATE grew since the old row, BARREL is new, MANAGER has no mesh, the rest is not asked.
const answers = {
  [CRATE]: { found: true, cls: "GenericEntity", mesh: "c.xob", bounds: { min: [-0.5, 0, -0.5], max: [0.5, 2, 0.5] }, scale: 1, dynamic: false },
  [BARREL]: { found: true, cls: "GenericEntity", mesh: "b.xob", bounds: { min: [-0.3, 0, -0.3], max: [0.3, 1, 0.3] }, scale: 1, dynamic: false },
  [MANAGER]: { found: true, cls: "GenericEntity", mesh: null, bounds: null, scale: 1, dynamic: false },
};
const measure = (p) => answers[p] ?? { found: false, bounds: null };
const quiet = (fn) => {
  const log = console.log;
  console.log = () => {};
  try {
    return fn();
  } finally {
    console.log = log;
  }
};

const dir = scratchDir("lf-place-measure-");
try {
  const file = join(dir, "prefab-bounds.json");
  const seed = {
    unmeasured: [MANAGER, "Prefabs/Old/NoMesh.et"],
    prefabs: { [PAYPHONE]: row("p.xob"), [MORPHINE]: row("m.xob"), [BACKPACK]: row("b.xob"), [CRATE]: row("c.xob", 1) },
  };
  const reset = () => writeFileSync(file, renderBoundsDoc(seed));
  const read = () => JSON.parse(readFileSync(file, "utf8"));

  // The file round-trips byte for byte (no churn from a measure that changes nothing).
  reset();
  const text = readFileSync(file, "utf8");
  check(renderBoundsDoc(readBoundsDoc(file)) === text, "reading then rendering the bounds file must give the same bytes");

  // A full re-measure: the layers use CRATE, BARREL and MANAGER. The unrelated rows must survive.
  quiet(() => cmdMeasure([], { file, measure, vanilla: () => [CRATE, BARREL, MANAGER] }));
  let doc = read();
  for (const p of [PAYPHONE, MORPHINE, BACKPACK]) check(p in doc.prefabs, `a full re-measure dropped the unrelated row ${p.split("/").pop().replace(".et", "")}`);
  check(doc.prefabs[CRATE].bounds.max[1] === 2, "a measured prefab's row must be replaced with the new bounds");
  check(BARREL in doc.prefabs, "a prefab the layers newly use must get a row");
  check(doc.unmeasured.includes(MANAGER) && doc.unmeasured.includes("Prefabs/Old/NoMesh.et"), "the unmeasured list must keep entries it did not re-measure and add the ones it did");
  check(JSON.stringify(Object.keys(doc.prefabs)) === JSON.stringify(Object.keys(doc.prefabs).slice().sort()), "rows must come out sorted so two branches that add rows merge cleanly");

  // `place measure <prefab>`: only the named one changes; everything else is byte-for-byte what it was.
  reset();
  const before = read();
  quiet(() => cmdMeasure([BARREL], { file, measure, vanilla: () => { throw new Error("a named measure must not list the layers' prefabs"); } }));
  doc = read();
  check(BARREL in doc.prefabs, "a named measure must write the named row");
  for (const p of Object.keys(before.prefabs)) check(JSON.stringify(doc.prefabs[p]) === JSON.stringify(before.prefabs[p]), `a named measure must keep every other row (changed ${p})`);
  check(JSON.stringify(doc.unmeasured) === JSON.stringify([...before.unmeasured].sort()), "a named measure must keep the unmeasured list");

  // A named prefab that is gone from the pak (a typo): refused, nothing written.
  reset();
  let err = null;
  try {
    quiet(() => cmdMeasure(["Prefabs/Props/Typo.et"], { file, measure }));
  } catch (e) {
    err = e;
  }
  check(err instanceof PlaceError && /no such prefab/.test(err.message), "a named prefab that does not exist must be refused");
  check(readFileSync(file, "utf8") === text, "a refused measure must not touch the file");

  // A row that now has no mesh moves to the unmeasured list; a row that gains one leaves it.
  const merged = mergeBoundsDoc({ unmeasured: ["Prefabs/X.et"], prefabs: { [CRATE]: row("c.xob") } }, { "Prefabs/X.et": row("x.xob") }, [CRATE]);
  check(!(CRATE in merged.prefabs) && merged.unmeasured.includes(CRATE), "a prefab measured with no mesh must leave the rows and join the unmeasured list");
  check("Prefabs/X.et" in merged.prefabs && !merged.unmeasured.includes("Prefabs/X.et"), "a prefab that gained a mesh must leave the unmeasured list");

  // A file that cannot be read is never overwritten.
  writeFileSync(file, "{ not json");
  err = null;
  try {
    quiet(() => cmdMeasure([BARREL], { file, measure }));
  } catch (e) {
    err = e;
  }
  check(err instanceof PlaceError && readFileSync(file, "utf8") === "{ not json", "a damaged bounds file must be reported, not overwritten");
} finally {
  removeScratch(dir);
}

if (failures.length) {
  for (const f of failures) console.log(`FAIL ${f}`);
  process.exit(1);
}
console.log("place-measure-merge-selftest: OK (a full re-measure keeps unrelated rows, a named measure changes only its row, typo and damaged file write nothing)");
