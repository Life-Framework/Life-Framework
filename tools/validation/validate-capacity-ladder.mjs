// The capacity table is a ladder (0.3.0 W16 #4189; v2 0.4.0 WW-2 #5253).
// inputs: addons/LifeFramework/Configs/Vehicles/LF_Capacity.conf, addons/LifeFramework/Prefabs/Vehicles/**/*.et, addons/*/Configs/Vehicles/LF_VehiclePrices*.conf, tools/validation/validate-capacity-ladder.mjs
//
// One table says what a player carries on foot (pockets, small pack, large pack: ore) and what each sold
// vehicle class carries (car, pickup, van, truck: native sacks + cargo bed units), with the helicopter beside
// the ladder, and which vehicle class each chain's best loop needs. Same rule as LF_CapacityRules.Check.
// Fails when:
//   - the eight classes are not in order on rungs 0 to 7;
//   - a row carries nothing, an on-foot row has a bed, or the large pack adds no more than the small one;
//   - car, pickup, van, truck do not each carry strictly more than the one below;
//   - the helicopter carries as much as the truck (fast, never the best hauler);
//   - a vehicle row's prefab has an LF_CargoBedComponent whose m_iCapacity differs from the row (a prefab with
//     no bed yet is a gap the storage override fills; it prints a NOTE);
//   - a loop names no hauling class (car to truck), does not fit its class, or already fits the class below;
//   - a vehicle price row's m_sCapacityClass names a class that is not a vehicle in the table.
//
// LF_CAPACITY_ROOT points the check at another tree (the selftest uses a temp one).
//
// red-proof: observed 2026-11-29, tools/validation/capacity-ladder-selftest.mjs runs this over a car of 9 sacks
// (above the pickup), a coal loop a car holds, a heavy helicopter, a disagreeing bed and an unknown price class;
// each FAILs, and 7 of its 10 checks FAIL against the 0.3.0 version of this file.
import { existsSync, readdirSync, readFileSync } from "node:fs";
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";

const root = process.env.LF_CAPACITY_ROOT || join(dirname(fileURLToPath(import.meta.url)), "..", "..");
const confRel = "addons/LifeFramework/Configs/Vehicles/LF_Capacity.conf";
const CLASSES = ["pockets", "small-pack", "large-pack", "car", "pickup", "van", "truck", "helicopter"];
const FIRST_VEHICLE = 3;
const TOP_HAULER = 6;
const HELICOPTER = 7;

const bad = [];
const notes = [];
const fail = (line, msg, rel = confRel) => bad.push(`FAIL ${rel}:${line} ${msg}`);

const confPath = join(root, confRel);
if (!existsSync(confPath)) {
  console.log(`FAIL ${confRel} is missing`);
  process.exit(1);
}

// Blocks: `LF_CapacityRow "{ID}" {` ... `}`; fields `m_name value`, a string value in quotes.
const rows = [];
const loops = [];
let current = null;
const lines = readFileSync(confPath, "utf8").split("\n");
lines.forEach((text, i) => {
  const open = /^\s*(LF_CapacityRow|LF_CapacityLoop)\s+"\{[0-9A-Fa-f]{16}\}"\s*\{\s*$/.exec(text);
  if (open) {
    current = { kind: open[1], line: i + 1, f: {} };
    (open[1] === "LF_CapacityRow" ? rows : loops).push(current);
    return;
  }
  if (current && /^\s*\}\s*$/.test(text)) {
    current = null;
    return;
  }
  const field = /^\s*(m_\w+)\s+(.+?)\s*$/.exec(text);
  if (current && field) current.f[field[1]] = field[2].replace(/^"(.*)"$/, "$1");
});

const num = (block, name) => {
  const v = block.f[name];
  return v === undefined ? 0 : Number.parseInt(v, 10);
};
const total = (row) => num(row, "m_iNativeSacks") + num(row, "m_iBedUnits");
const cls = (row) => row.f.m_sClass;

// Order, rungs and growth.
if (rows.length !== CLASSES.length) {
  fail(1, `the table needs exactly ${CLASSES.length} rows (${CLASSES.join(", ")}), found ${rows.length}`);
} else {
  rows.forEach((row, i) => {
    if (cls(row) !== CLASSES[i]) fail(row.line, `row ${i} is "${cls(row)}", expected "${CLASSES[i]}"`);
    if (num(row, "m_iRung") !== i) fail(row.line, `${cls(row)} is on rung ${num(row, "m_iRung")}, expected ${i}`);
    if (total(row) <= 0) fail(row.line, `${cls(row)} carries nothing`);
    if (i < FIRST_VEHICLE && num(row, "m_iBedUnits") !== 0) fail(row.line, `${cls(row)} is on foot and has no cargo bed`);
  });
  if (total(rows[2]) <= total(rows[1])) {
    fail(rows[2].line, `large-pack adds ${total(rows[2])}, no more than small-pack (${total(rows[1])}): the ladder must grow`);
  }
  for (let v = FIRST_VEHICLE + 1; v <= TOP_HAULER; v++) {
    if (total(rows[v]) <= total(rows[v - 1])) {
      fail(rows[v].line, `${cls(rows[v])} carries ${total(rows[v])}, no more than ${cls(rows[v - 1])} (${total(rows[v - 1])}): the ladder must grow`);
    }
  }
  if (total(rows[HELICOPTER]) >= total(rows[TOP_HAULER])) {
    fail(rows[HELICOPTER].line, `helicopter carries ${total(rows[HELICOPTER])}, as much as the truck (${total(rows[TOP_HAULER])}): it must never be the best hauler`);
  }
}

// Bed units against the prefab.
for (const row of rows) {
  const prefab = row.f.m_Prefab;
  if (!prefab) {
    if (num(row, "m_iBedUnits") !== 0) fail(row.line, `${cls(row)} has no prefab but ${num(row, "m_iBedUnits")} bed units`);
    continue;
  }
  const path = prefab.replace(/^\{[0-9A-Fa-f]{16}\}/, "");
  const file = join(root, "addons", "LifeFramework", path);
  if (!existsSync(file)) {
    fail(row.line, `${cls(row)} prefab ${path} does not exist`);
    continue;
  }
  const bed = /LF_CargoBedComponent[^\n]*\{[^}]*?m_iCapacity\s+(\d+)/s.exec(readFileSync(file, "utf8"));
  const prefabBed = bed ? Number.parseInt(bed[1], 10) : 0;
  if (!bed && num(row, "m_iBedUnits") > 0) {
    notes.push(`NOTE ${confRel}:${row.line} ${cls(row)} targets ${num(row, "m_iBedUnits")} bed units; its prefab has no cargo bed yet (a storage override fills the gap)`);
  } else if (prefabBed !== num(row, "m_iBedUnits")) {
    fail(row.line, `${cls(row)} lists ${num(row, "m_iBedUnits")} bed units, its prefab's cargo bed holds ${prefabBed}`);
  }
}

// Loops need the next vehicle up.
const byClass = new Map(rows.map((r, i) => [cls(r), i]));
for (const loop of loops) {
  const needs = loop.f.m_sNeeds;
  const run = num(loop, "m_iBestRun");
  const rung = byClass.get(needs);
  if (rung === undefined || rung < FIRST_VEHICLE || rung > TOP_HAULER) {
    fail(loop.line, `chain ${loop.f.m_sChain} needs "${needs}", which is not a hauling class (car, pickup, van or truck)`);
    continue;
  }
  if (run > total(rows[rung])) fail(loop.line, `chain ${loop.f.m_sChain} best run ${run} does not fit a ${needs} (${total(rows[rung])})`);
  if (rung > FIRST_VEHICLE && run <= total(rows[rung - 1])) {
    fail(loop.line, `chain ${loop.f.m_sChain} best run ${run} already fits a ${cls(rows[rung - 1])} (${total(rows[rung - 1])}): it must need the next vehicle up`);
  }
}

// Each sold prefab maps to one vehicle class: the m_sCapacityClass on its price row.
const vehicleClasses = CLASSES.slice(FIRST_VEHICLE);
const addonsDir = join(root, "addons");
for (const addon of existsSync(addonsDir) ? readdirSync(addonsDir) : []) {
  const dir = join(addonsDir, addon, "Configs", "Vehicles");
  if (!existsSync(dir)) continue;
  for (const name of readdirSync(dir).filter((n) => /^LF_VehiclePrices.*\.conf$/.test(n))) {
    const rel = `addons/${addon}/Configs/Vehicles/${name}`;
    readFileSync(join(dir, name), "utf8")
      .split("\n")
      .forEach((text, i) => {
        const m = /^\s*m_sCapacityClass\s+"([^"]*)"/.exec(text);
        if (m && m[1] && !vehicleClasses.includes(m[1])) {
          fail(i + 1, `price row names capacity class "${m[1]}", which is not a vehicle class (${vehicleClasses.join(", ")})`, rel);
        }
      });
  }
}

if (notes.length) console.log(notes.join("\n"));
if (bad.length) {
  console.log(bad.join("\n"));
  console.log(`validate-capacity-ladder: ${bad.length} problem(s). Every rung carries more than the one below, the helicopter less than the truck, and every chain's best loop needs the next vehicle up (#4189, #5253).`);
  process.exit(1);
}
console.log(`validate-capacity-ladder: OK (${rows.length} rungs, ${loops.length} loops)`);
