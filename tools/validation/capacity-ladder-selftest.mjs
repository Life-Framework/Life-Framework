// tools/validation/capacity-ladder-selftest.mjs - validate-capacity-ladder (#4189, v2 #5253).
// inputs: tools/validation/validate-capacity-ladder.mjs, tools/validation/capacity-ladder-selftest.mjs
//
// Runs the validator over a throwaway tree holding a capacity table, two prefabs and a price table:
//   - the D9 ladder passes (a prefab with no bed yet is a NOTE, not a failure);
//   - a car of 9 sacks (above the pickup's 8) fails;
//   - a large pack that adds no more than the small one fails;
//   - a helicopter that carries as much as the truck fails;
//   - a bed that disagrees with its prefab's cargo bed fails;
//   - a coal loop a car holds fails, a loop larger than its class fails, a loop that needs the helicopter fails;
//   - a price row with an unknown capacity class fails;
//   - a missing rung fails.
//
// red-proof: observed 2026-11-29 with the 0.3.0 validator (six rows, body and packs, bed = prefab) put back: 7 of
// the 10 checks printed FAIL (the D9 ladder, car of 9 sacks, flat pack tier, heavy helicopter, helicopter loop,
// unknown price class, missing rung), so the v2 rules are what turns them green.
import { spawnSync } from "node:child_process";
import { mkdirSync, writeFileSync } from "node:fs";
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";
import { scratchDir } from "../lib/scratch.mjs";

let failed = 0;
const check = (ok, msg) => {
  console.log(`${ok ? "PASS" : "FAIL"}  ${msg}`);
  if (!ok) failed++;
};

const validator = join(dirname(fileURLToPath(import.meta.url)), "validate-capacity-ladder.mjs");
const dir = scratchDir("lf-capacity-ladder-");
const addon = join(dir, "addons", "LifeFramework");
const pack = join(dir, "addons", "LF_Pack", "Configs", "Vehicles");
mkdirSync(join(addon, "Configs", "Vehicles"), { recursive: true });
mkdirSync(join(addon, "Prefabs", "Vehicles"), { recursive: true });
mkdirSync(pack, { recursive: true });
writeFileSync(join(addon, "Prefabs", "Vehicles", "Car.et"), 'Vehicle : "{0000000000000001}x.et" {\n components {\n }\n}\n');
const bedPrefab = (units) =>
  `Vehicle : "{0000000000000001}x.et" {\n components {\n  LF_CargoBedComponent "{0000000000000002}" {\n   m_iCapacity ${units}\n   m_fBedWidth 1.2\n  }\n }\n}\n`;
writeFileSync(join(addon, "Prefabs", "Vehicles", "Van.et"), bedPrefab(6));
writeFileSync(join(addon, "Prefabs", "Vehicles", "Truck.et"), bedPrefab(12));

const row = (id, cls, rung, prefab, native, bed) =>
  ` LF_CapacityRow "{00000000000000${id}}" {\n  m_sClass "${cls}"\n  m_iRung ${rung}\n` +
  (prefab ? `  m_Prefab "{0000000000000009}Prefabs/Vehicles/${prefab}"\n` : "") +
  `  m_iNativeSacks ${native}\n  m_iBedUnits ${bed}\n }\n`;
const loop = (id, chain, run, needs) =>
  ` LF_CapacityLoop "{00000000000000${id}}" {\n  m_sChain "${chain}"\n  m_iBestRun ${run}\n  m_sNeeds "${needs}"\n }\n`;
const D9_LOOPS = [loop("31", "coal", 5, "pickup"), loop("32", "iron", 12, "van"), loop("33", "lumber", 24, "truck")];
const conf = ({ car = 4, largePack = 20, heli = 4, vanBed = 6, loops = D9_LOOPS, drop = "" } = {}) => {
  const rows = [
    row("01", "pockets", 0, "", 10, 0),
    row("02", "small-pack", 1, "", 10, 0),
    row("03", "large-pack", 2, "", largePack, 0),
    row("04", "car", 3, "Car.et", car, 0),
    row("05", "pickup", 4, "Car.et", 6, 2),
    row("06", "van", 5, "Van.et", 8, vanBed),
    row("07", "truck", 6, "Truck.et", 16, 12),
    row("08", "helicopter", 7, "", heli, 0),
  ].filter((r) => !drop || !r.includes(`"${drop}"`));
  return `LF_CapacityConfig {\n${rows.join("")}${loops.join("")}}\n`;
};
const prices = (cls) =>
  `LF_VehiclePricesConfig {\n m_aEntries {\n  LF_VehiclePriceEntry "{0000000000000041}" {\n   m_iPrice 9000\n   m_sCapacityClass "${cls}"\n  }\n }\n}\n`;
const run = (text, priceClass = "truck") => {
  writeFileSync(join(addon, "Configs", "Vehicles", "LF_Capacity.conf"), text);
  writeFileSync(join(pack, "LF_VehiclePrices_Pack.conf"), prices(priceClass));
  return spawnSync(process.execPath, [validator], { env: { ...process.env, LF_CAPACITY_ROOT: dir }, encoding: "utf8" });
};
const fails = (r) => r.stdout.split("\n").filter((l) => l.startsWith("FAIL")).join(" | ") || r.stdout.trim().split("\n").pop();

let r = run(conf());
check(r.status === 0 && /NOTE .*pickup targets 2 bed units/.test(r.stdout), `the D9 ladder passes, the pickup bed is a NOTE (${fails(r)})`);

r = run(conf({ car: 9 }));
check(r.status === 1 && /pickup carries 8, no more than car \(9\)/.test(r.stdout), `a car of 9 sacks fails (${fails(r)})`);

r = run(conf({ largePack: 10 }));
check(r.status === 1 && /large-pack adds 10, no more than small-pack/.test(r.stdout), `a flat pack tier fails (${fails(r)})`);

r = run(conf({ heli: 28 }));
check(r.status === 1 && /helicopter carries 28, as much as the truck/.test(r.stdout), `a helicopter that hauls like a truck fails (${fails(r)})`);

r = run(conf({ vanBed: 8 }));
check(r.status === 1 && /van lists 8 bed units, its prefab's cargo bed holds 6/.test(r.stdout), `a bed that disagrees with its prefab fails (${fails(r)})`);

r = run(conf({ loops: [loop("31", "coal", 4, "pickup")] }));
check(r.status === 1 && /coal best run 4 already fits a car/.test(r.stdout), `a coal loop that fits a car fails (${fails(r)})`);

r = run(conf({ loops: [loop("31", "coal", 9, "pickup")] }));
check(r.status === 1 && /does not fit a pickup/.test(r.stdout), `a loop larger than its class fails (${fails(r)})`);

r = run(conf({ loops: [loop("31", "coal", 3, "helicopter")] }));
check(r.status === 1 && /not a hauling class/.test(r.stdout), `a loop that needs the helicopter fails (${fails(r)})`);

r = run(conf(), "lorry");
check(r.status === 1 && /capacity class "lorry"/.test(r.stdout), `a price row with an unknown class fails (${fails(r)})`);

r = run(conf({ drop: "truck" }));
check(r.status === 1 && /exactly 8 rows/.test(r.stdout), `a missing rung fails (${fails(r)})`);

if (failed) {
  console.log(`capacity-ladder-selftest: ${failed} check(s) failed`);
  process.exit(1);
}
console.log("capacity-ladder-selftest: OK");
