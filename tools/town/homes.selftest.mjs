// tools/town/homes.selftest.mjs - acceptance for slice #3584 (`tools\cli town homes saint-philippe`).
//
// Run: node tools/town/homes.selftest.mjs
//   - every purpose row with purpose "a", a houseId and a tier is a home; the others are not;
//   - the committed layer holds one house marker and one sign per home, both with the home's houseId, markers on the dossier's footprint centre;
//   - the committed overlay prices every home once, by tier, and the tier prices rise with the tier;
//   - no home keeps a ForSaleSoon lock marker, and `town locks --check` agrees with the committed layer;
//   - every sign key the layer names is a row of the pack string table.
//   - a sign beside a door passes and a sign in a leaf's swing or walk-up is refused (fixture), and no committed sign stands in a probed door's swing or walk-up (#3886).
// red-proof (#3886): before the planner checked doors, the committed HomeSign_saint_philippe_sp_b44 stood in a door's swing and the "no committed sign in a door's swing" case printed FAIL.
// red-proof (#6154, 2026-12-02): with tools/town/probes/doors-montignac.json moved away the "every Homes layer has a door probe" case printed FAIL; with the pre-probe Homes_montignac.layer back, "HomeSign_montignac_sp_b52: no committed sign in a door's swing or walk-up (in the walk-up to a door of DoorSet_WoodenFence_03_Gate)" printed FAIL; and `town homes montignac` with no probe printed the WARN NO DOOR PROBE banner and ended its SUMMARY with it.
// red-proof (#6098, 2026-12-03): with the pre-fix Homes_saint-philippe.layer back, "HomeSign_saint_philippe_sp_b108: stands on the ground (origin 2.82 m over the terrain, ...)" and the same case for sp_b75 (1.24 m), sp_b112 (1.25 m), sp_b72, sp_b92, sp_b110, sp_b40 and dk_b45 printed FAIL.
// red-proof: with homes.json moved away, `town locks` put a ForSaleSoon marker back on every home and the "homes.json is committed", "every home is done" and "locks --check" cases printed FAIL (2026-11-19).
import { existsSync, readFileSync, readdirSync } from "node:fs";
import { doorsOfOut, nearSpots } from "./doorprobe.mjs";
import { dirname, join, resolve } from "node:path";
import { fileURLToPath } from "node:url";
import { CONF_DIR, GROUND_BAND, KEY_FOR_SALE, KEY_OWNED, LAYER_DIR, TIERS, doorHit, homeRows, loadDoors, noProbeWarning, outbuildingRows, renderOverlay, settleSignY, signBox } from "./homes.mjs";
// red-proof (#6098, 2026-12-03, Montignac): with the pre-fix Homes_montignac.layer back, "HomeSign_montignac_sp_b52: stands on the ground (origin -0.69 m over the terrain, ...)" and the same case for sp_b53 (0.78), sp_b43 and sp_b57 (0.64), sp_b111, sp_b25 and sp_b125 printed FAIL (sp_b65 stands on the Entry_Block_Platform at 169.73, so it stays: the probe reads that platform, not the terrain under it).
import { pinKey } from "./terrain.mjs";
import { main as locksMain } from "./locks.mjs";

const ROOT = resolve(dirname(fileURLToPath(import.meta.url)), "..", "..");
let failed = 0;
const check = (cond, msg) => {
  if (!cond) {
    failed++;
    console.log(`FAIL ${msg}`);
  }
};

const place = "saint-philippe";
const purpose = JSON.parse(readFileSync(join(ROOT, "docs/everon/places", place, "purpose.json"), "utf8"));
const rows = homeRows(purpose);
check(rows.length > 0, "the purpose file has homes for sale");
check(homeRows({ buildings: [{ id: "x", purpose: "b", houseId: "h", tier: "T1" }, { id: "y", purpose: "a", tier: "T1" }, { id: "z", purpose: "a", houseId: "h", tier: "T9" }] }).length === 0, "a shop, a home with no house id and a home with an unknown tier are no homes");
const tierPrices = Object.keys(TIERS).sort().map((t) => TIERS[t].price);
check(tierPrices.every((p, i) => i === 0 || p > tierPrices[i - 1]), "tier prices rise with the tier");

const homesFile = join(ROOT, "docs/everon/places", place, "homes.json");
check(existsSync(homesFile), "homes.json is committed");
const done = existsSync(homesFile) ? JSON.parse(readFileSync(homesFile, "utf8")).homes : [];
check(done.length === rows.length, `every home is done (${done.length} of ${rows.length})`);
check(new Set(done.map((h) => h.houseId)).size === done.length, "house ids are unique");

const layer = readFileSync(join(ROOT, LAYER_DIR, `Homes_${place}.layer`), "utf8");
for (const h of done) {
  const n = (layer.match(new RegExp(`m_sDebugIdentifier "${h.houseId}"`, "g")) ?? []).length;
  const s = (layer.match(new RegExp(`m_sHouseId "${h.houseId}"`, "g")) ?? []).length;
  check(n === 1 && s === 1, `${h.id}: one house marker and one sign carry ${h.houseId} (${n}, ${s})`);
}
check(layer.includes(KEY_FOR_SALE) && layer.includes(KEY_OWNED), "the markers name the for-sale and owned sign keys");

const overlay = readFileSync(join(ROOT, CONF_DIR, "LF_Property_Homes_SaintPhilippe.conf"), "utf8");
check(overlay === renderOverlay(rows), "the committed overlay matches the script");
for (const h of done) check(overlay.includes(`m_sHouseId "${h.houseId}"`) && overlay.includes(`m_iPrice ${TIERS[h.tier].price}`), `${h.id}: the overlay prices ${h.houseId}`);
check(existsSync(join(ROOT, CONF_DIR, "LF_Property_Homes_SaintPhilippe.conf.meta")), "the overlay has a .meta");
// #5335: every home names itself on its key; the names are unique, plain US English and reach the overlay.
const names = rows.map((r) => r.homeName ?? "");
check(names.every((n) => n.length > 0), "every home has a homeName (the house key shows it)");
check(new Set(names).size === names.length, "home names are unique");
check(rows.every((r) => overlay.includes(`m_sDisplayName "${r.homeName}"`)), "the overlay carries every home's display name");
check(!renderOverlay([{ houseId: "h", tier: "T1" }]).includes("m_sDisplayName"), "a home with no homeName writes no display name (the key falls back to its id)");

const locks = readFileSync(join(ROOT, LAYER_DIR, `Locks_${place}.layer`), "utf8");
for (const h of done) check(!locks.includes(`Lock_${place.replace(/-/g, "_")}_${h.id.replace(":", "_")} `), `${h.id}: no lock marker on a home with a house marker`);
const log = console.log;
console.log = () => {};
const locksOk = locksMain([place, "--check"], { root: ROOT }) === 0;
console.log = log;
check(locksOk, "town locks --check agrees with the committed lock layer");

// A door leaf on the world x axis facing +z, 1.3 m wide, 2.4 m tall, centre at the origin (the audit's door box: half sizes 0.65, 1.2, 0.1).
const door = { root: "Fixture", rp: [0, -1.2, 0], c: [0, 0, 0], h: [0.65, 1.2, 0.1], a: [[1, 0, 0], [0, 1, 0], [0, 0, 1]] };
const at = (x, z) => signBox([x, -1.2, z], 0);
check(doorHit(at(0, 0.5), [door]) !== null, "fixture: a sign 0.5 m in front of the leaf is in its swing");
check(doorHit(at(0, 2.5), [door]) !== null, "fixture: a sign 2.5 m in front of the leaf is in its walk-up");
check(doorHit(at(1.2, 0.05), [door]) === null, "fixture: a sign 1.2 m along the wall from the leaf (beside the frame) is clear");
check(doorHit(at(0, 3.5), [door]) === null, "fixture: a sign 3.5 m in front of the door is out of the walk-up");

const doors = loadDoors(ROOT, place);
check(doors.length > 0, `the door probe tools/town/probes/doors-${place}.json has door leaves`);
for (const m of layer.matchAll(/GenericEntity (HomeSign_\S+) : [^\n]*\{[\s\S]*?coords (\S+) (\S+) (\S+)\s+angleY (\S+)/g)) {
  const hit = doorHit(signBox([Number(m[2]), Number(m[3]), Number(m[4])], Number(m[5])), doors);
  check(!hit, `${m[1]}: no committed sign in a door's swing or walk-up (${hit?.text ?? ""})`);
}

// #6154: every Homes layer belongs to a place with a door probe, and no committed sign of any of them stands in a probed door's swing or
// walk-up; `town homes` warns loudly for a place with none (noProbeWarning).
for (const f of readdirSync(join(ROOT, LAYER_DIR)).filter((n) => /^Homes_.+\.layer$/.test(n))) {
  const p = f.replace(/^Homes_/, "").replace(/\.layer$/, "").replace(/_resident$/, "");
  const pd = loadDoors(ROOT, p);
  check(pd.length > 0, `every Homes layer has a door probe: ${f} needs tools/town/probes/doors-${p}.json (tools\\cli town doorprobe ${p})`);
  if (p === place || !pd.length) continue;
  const text = readFileSync(join(ROOT, LAYER_DIR, f), "utf8");
  for (const m of text.matchAll(/GenericEntity (HomeSign_\S+) : [^\n]*\{[\s\S]*?coords (\S+) (\S+) (\S+)\s+angleY (\S+)/g)) {
    const hit = doorHit(signBox([Number(m[2]), Number(m[3]), Number(m[4])], Number(m[5])), pd);
    check(!hit, `${m[1]}: no committed sign in a door's swing or walk-up (${hit?.text ?? ""})`);
  }
}
const warn = noProbeWarning("x-place").join("\n");
check(warn.includes("NO DOOR PROBE") && warn.includes("doors-x-place.json") && warn.includes("town doorprobe x-place"), "the missing-probe warning names the probe file and the command that makes it");
check(doorsOfOut("door name=G root=R rp=1,2,3 c=4,5,6 h=0.5,1,0.1 a0=1,0,0 a1=0,1,0 a2=0,0,1\nnoise").length === 1, "doorprobe reads a door line of the audit dump");
check(nearSpots([{ c: [0, 0, 0] }, { c: [50, 0, 0] }], [{ x: 10, z: 0 }], 22).length === 1, "doorprobe keeps only the leaves near a sale sign");

// #6098: every purpose "a" row is a home or a named outbuilding of one, and every sale sign has its own dusk light.
const outRows = outbuildingRows(purpose);
const allA = purpose.buildings.filter((r) => r.purpose === "a");
check(rows.length + outRows.length === allA.length, `every purpose a row is a home or an outbuilding of one (${rows.length} + ${outRows.length} of ${allA.length})`);
const homeIds = new Set(rows.map((r) => r.id));
check(outRows.every((r) => homeIds.has(r.partOf)), "every outbuilding row is part of a home that has a sign");
const leftOut = existsSync(homesFile) ? JSON.parse(readFileSync(homesFile, "utf8")).leftOut ?? [] : [];
check(leftOut.length === outRows.length && outRows.every((r) => leftOut.some((o) => o.id === r.id && o.partOf === r.partOf)), `homes.json names every outbuilding left out (${leftOut.length} of ${outRows.length})`);
// The sign prefab lights its own plate at dusk (a for-sale house has no window glow): 18:00 to 23:00, 0.4 m in front of the plate.
const signPrefab = readFileSync(join(ROOT, "addons/LifeFramework/Prefabs/Props/Property/LF_HouseSaleSign.et"), "utf8");
const nl = /LF_NightLightComponent "\{[0-9A-F]{16}\}" \{([^}]*)\}/.exec(signPrefab)?.[1] ?? "";
check(nl.includes("m_fHourOn 18") && nl.includes("m_fHourOff 23"), "the sale sign prefab carries a night light, on 18:00 to 23:00");
check(/m_vLightOffset 0 1\.9 0\.4/.test(nl), "the sale sign's light stands in front of its plate (local +z), at plate height");
check(!layer.includes("HomeSignGlow"), "no loose glow rows in the homes layer: the light rides on the sign (one entity per sign)");

// #6098: a sign stands on the ground under it, not at its host's floor height (sp-b108 floated 2.8 m on a slope; no player could aim at it).
check(settleSignY(15.73, 12.906) === 13.156, "a sign 2.8 m over the terrain is reset to the ground plus GROUND_GAP");
check(settleSignY(10.23, 8.992) === 9.242, "a sign 1.2 m over the terrain is reset");
check(settleSignY(14.83, 14.425) === 14.83, "a sign 0.4 m over the terrain is a planted post and stays");
check(settleSignY(18.23, 18.421) === 18.23, "a sign 0.2 m under the terrain stays");
check(settleSignY(169.93, 170.623) === 170.873, "a sign 0.7 m under the terrain is reset");
check(settleSignY(5, null) === 5, "no probed ground keeps the seated height");
const pinFile = join(ROOT, "tools/town/terrain", `${place}-homes.json`);
check(existsSync(pinFile), `the homes' ground probe ${place}-homes.json is committed`);
if (existsSync(pinFile)) {
  const pins = JSON.parse(readFileSync(pinFile, "utf8")).points ?? {};
  const signs = [...layer.matchAll(/GenericEntity (HomeSign_\S+) :[\s\S]*?coords ([-\d.]+) ([-\d.]+) ([-\d.]+)/g)];
  check(signs.length === rows.length, `a sign per home (${signs.length} of ${rows.length})`);
  for (const m of signs) {
    const g = pins[pinKey(+m[2], +m[4])];
    const gap = +m[3] - g;
    check(Number.isFinite(g), `${m[1]}: the ground probe has its spot`);
    check(Number.isFinite(g) && gap >= GROUND_BAND.min - 0.001 && gap <= GROUND_BAND.max + 0.001, `${m[1]}: stands on the ground (origin ${Math.round(gap * 100) / 100} m over the terrain, band ${GROUND_BAND.min} to ${GROUND_BAND.max})`);
  }
}
// #6098: the same ground rule for every other place's Homes layer (Montignac: b65 floated 1.33 m, b52 stood 0.69 m in the ground).
for (const f of readdirSync(join(ROOT, LAYER_DIR)).filter((n) => /^Homes_.+\.layer$/.test(n) && !/_resident\.layer$/.test(n))) {
  const p = f.replace(/^Homes_/, "").replace(/\.layer$/, "");
  if (p === place) continue;
  const pf = join(ROOT, "tools/town/terrain", `${p}-homes.json`);
  check(existsSync(pf), `every Homes layer has a ground probe: ${f} needs tools/town/terrain/${p}-homes.json (tools\\cli town homes ${p})`);
  if (!existsSync(pf)) continue;
  const pins = JSON.parse(readFileSync(pf, "utf8")).points ?? {};
  const text = readFileSync(join(ROOT, LAYER_DIR, f), "utf8");
  for (const m of text.matchAll(/GenericEntity (HomeSign_\S+) :[\s\S]*?coords ([-\d.]+) ([-\d.]+) ([-\d.]+)/g)) {
    const g = pins[pinKey(+m[2], +m[4])];
    const gap = +m[3] - g;
    check(Number.isFinite(g), `${m[1]}: the ground probe has its spot`);
    check(Number.isFinite(g) && gap >= GROUND_BAND.min - 0.001 && gap <= GROUND_BAND.max + 0.001, `${m[1]}: stands on the ground (origin ${Math.round(gap * 100) / 100} m over the terrain, band ${GROUND_BAND.min} to ${GROUND_BAND.max})`);
  }
}

const st = readFileSync(join(ROOT, "addons/LF_Everon1989/Language/lf_everon1989_localization.st"), "utf8");
for (const key of [KEY_FOR_SALE, KEY_OWNED]) check(st.includes(`Id "${key.slice(1)}"`), `${key} is a row of the pack string table`);

if (failed) {
  console.log(`SUMMARY homes-selftest fail ${failed} case(s)`);
  process.exit(1);
}
console.log(`SUMMARY homes-selftest ok ${done.length} homes`);
