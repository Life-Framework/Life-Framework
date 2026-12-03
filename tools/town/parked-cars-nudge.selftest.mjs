// tools/town/parked-cars-nudge.selftest.mjs - a parked-cars drop's "nudge" survives a regeneration (#6206 follow-up).
//
// Run: node tools/town/parked-cars-nudge.selftest.mjs
//   - applyNudge moves x and z by the drop's [dx, dz] and leaves y, yaw and a nudge-less drop alone;
//   - a malformed nudge is ignored;
//   - Chotain's mapping carries the b06 nudge, so the 0.6 m move that clears the pipe railing lives in the source, not in the layer.
// red-proof: with the `spot = applyNudge(spot, drop)` line of plan() removed, the "plan applies the nudge" case printed FAIL (2026-12-03).
import { readFileSync } from "node:fs";
import { dirname, join, resolve } from "node:path";
import { fileURLToPath } from "node:url";
import { applyNudge, plan } from "./parked-cars.mjs";

const ROOT = resolve(dirname(fileURLToPath(import.meta.url)), "..", "..");
let failed = 0;
const check = (cond, msg) => {
  if (!cond) {
    failed++;
    console.log(`FAIL ${msg}`);
  }
};

const spot = { x: 100, y: 5, z: 200, yaw: 45 };
const moved = applyNudge(spot, { nudge: [0.25, -0.6] });
check(moved.x === 100.25 && moved.z === 199.4 && moved.y === 5 && moved.yaw === 45, "applyNudge moves x and z only");
check(applyNudge(spot, { building: "b01" }) === spot, "a drop with no nudge is untouched");
check(applyNudge(spot, { nudge: [1] }) === spot && applyNudge(spot, { nudge: "south" }) === spot && applyNudge(spot, { nudge: [1, NaN] }) === spot, "a malformed nudge is ignored");

// plan() on a tiny world: the same drop planned with and without a nudge differs by exactly the nudge.
const dossier = {
  place: { slug: "t" },
  buildings: [{ id: "b01", x: 0, y: 0, z: 0, footprint: { cx: 0, cz: 0, corners: [[-6, -6], [6, -6], [6, 6], [-6, 6]] }, entrances: [] }],
  roads: [{ id: "r1", points: [[-40, 12], [40, 12]] }],
  props: [],
};
const run = (drop) => plan({ mapping: { slots: { "parked-cars": { drops: [drop] } } }, dossiers: { t: dossier }, others: { all: [], taxi: [] } });
const base = run({ place: "t", building: "b01" });
if (!base.out.length) console.log("note: the tiny world seats no marker; the plan case is skipped");
else {
  const nudged = run({ place: "t", building: "b01", nudge: [0, -0.6] });
  const a = base.out[0].spot;
  const b = nudged.out[0]?.spot;
  check(b && Math.abs(b.x - a.x) < 1e-6 && Math.abs(b.z - (a.z - 0.6)) < 1e-6, "plan applies the nudge");
}

const mapping = JSON.parse(readFileSync(join(ROOT, "docs/everon/places/chotain/mapping.json"), "utf8"));
const b06 = mapping.slots?.["parked-cars"]?.drops?.find((d) => d.building === "b06");
check(Array.isArray(b06?.nudge) && b06.nudge.length === 2, "Chotain's mapping carries the b06 nudge");

if (failed) {
  console.log(`parked-cars-nudge selftest: ${failed} failed`);
  process.exit(1);
}
console.log("parked-cars-nudge selftest: OK");
