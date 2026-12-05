// tools/town/residenthomes.selftest.mjs - acceptance for slice #3233 (`tools\cli town residenthomes saint-philippe`).
//
// Run: node tools/town/residenthomes.selftest.mjs
//   - the committed layer holds, per resident home, a house marker with its own House place id, a name plate and a door anchor (b15 keeps the shared place: plate only);
//   - the resident overlay names, for every resident of HOMES, a `m_sHomePlaceId` that a layer places (this one or the residents slot's);
//   - no resident home keeps a Private lock marker, and `town locks --check` agrees with the committed layer;
//   - every plate hangs on the street side: no shell wall within 10 m in front of it (a fixture room and every committed plate, #3887), and none in a probed door's swing or walk-up;
//   - every plate title is a row of the pack string table, and each plate's sign id is a row of the sign overlay file.
// red-proof (#3887): with the generator seating on the first wall a ray finds, the committed ResidentPlate_saint_philippe_sp_b09 hung 3.7 m inside its house and the "plate faces open air" case printed FAIL.
// red-proof (porch lights): with the four ResidentLight rows removed from Homes_montignac_resident.layer the "has a porch light" and "wall plane" cases printed FAIL for all four Montignac homes (8 failed, 2026-12-03).
// red-proof (#6191): before Levie was listed, `town residenthomes levie` printed `REFUSE  no resident homes listed for levie`, and with Homes_levie_resident.layer moved away the selftest died on the missing layer (2026-12-03).
// red-proof (#6208): before Chotain was listed, `town residenthomes chotain` printed `REFUSE  no resident homes listed for chotain`; with Homes_chotain_resident.layer moved away the selftest died on the missing layer (2026-12-03).
// red-proof (#6208 reland): on the reverted #6662 (no LF-Resident_chotain_besson_Name rows) the "display name is a pack string" case printed FAIL for chotain_besson and chotain_besson_wife, and the game test everon/residents failed `chotain_besson name key resolves` (2026-12-03).
// red-proof (#6808): before Gravette was listed, `town residenthomes gravette` printed `REFUSE  no resident homes listed for gravette`; with Homes_gravette_resident.layer moved away the selftest died on the missing layer (2026-12-04).
// red-proof (#6807): before Tyrone was listed, `town residenthomes tyrone` printed `REFUSE  no resident homes listed for tyrone`; with Homes_tyrone_resident.layer moved away the selftest died on the missing layer (2026-12-04).
// red-proof (#6881): before Villeneuf was listed, `town residenthomes villeneuf` printed `REFUSE  no resident homes listed for villeneuf`; with Homes_villeneuf_resident.layer moved away the selftest died on the missing layer (2026-12-04).
// red-proof (#6924): before Morton was listed, `town residenthomes morton` printed `REFUSE  no resident homes listed for morton`; with Homes_morton_resident.layer moved away the selftest died on the missing layer (2026-12-04).
// red-proof (#6868): before Figari was listed, `town residenthomes figari` printed `REFUSE  no resident homes listed for figari`; with Homes_figari_resident.layer moved away the selftest died on the missing layer (2026-12-04).
// red-proof (#6958): before Lamentin was listed, `town residenthomes lamentin` printed `REFUSE  no resident homes listed for lamentin`; with Homes_lamentin_resident.layer moved away the selftest died on the missing layer (2026-12-04).
// red-proof (#7081): before Saint-Pierre was listed, `town residenthomes saint-pierre` printed `REFUSE  no resident homes listed for saint-pierre`; with Homes_saint-pierre_resident.layer moved away the selftest died on the missing layer (2026-12-05).
// red-proof (#7089): before Étoupe was listed, `town residenthomes etoupe` printed `REFUSE  no resident homes listed for etoupe`; with Homes_etoupe_resident.layer moved away the selftest died on the missing layer (2026-12-05).
// red-proof (#7173): before Erquy was listed, `town residenthomes erquy` printed `REFUSE  no resident homes listed for erquy`; with Homes_erquy_resident.layer moved away the selftest died on the missing layer (2026-12-05).
// red-proof (#6938): before Le Moule was listed, `town residenthomes lemoule` printed `REFUSE  no resident homes listed for lemoule`; with Homes_lemoule_resident.layer moved away the selftest died on the missing layer (2026-12-04).
// red-proof (#7138): before Durras was listed, `town residenthomes durras` printed `REFUSE  no resident homes listed for durras`; with Homes_durras_resident.layer moved away the selftest died on the missing layer (2026-12-05).
// red-proof: with resident-homes.json moved away the "resident-homes.json is committed" and "town locks --check" cases printed FAIL (2026-11-19).
import { existsSync, readFileSync } from "node:fs";
import { dirname, join, resolve } from "node:path";
import { fileURLToPath } from "node:url";
import { readdirSync } from "node:fs";
import { pinKey } from "./terrain.mjs";
import { ANCHOR_BAND, HOMES_BY_PLACE, LAYER_DIR, anchorSpots, settleAnchorY, LIGHT_OUT, LIGHT_PREFAB, SIGN_DIR, ST_FILE, lightAt, placeIdOf, plateProblem, signFileName, signId, titleKey, wallInFront, withTitles } from "./residenthomes.mjs";
import { loadDoors } from "./homes.mjs";
import { shellReader } from "./seat.mjs";
import { main as locksMain } from "./locks.mjs";

const ROOT = resolve(dirname(fileURLToPath(import.meta.url)), "..", "..");
let failed = 0;
const check = (cond, msg) => {
  if (!cond) {
    failed++;
    console.log(`FAIL ${msg}`);
  }
};
const read = (f) => readFileSync(join(ROOT, f), "utf8");

// Every place with a cast (#3233 Saint-Philippe, #6155 Montignac): the pack's resident overlay is the main file plus the folder beside it.
const RES_DIR = "addons/LF_Everon1989/Configs/Residents";
const confAll = [read(`${RES_DIR}/LF_Residents_Everon1989.conf`), ...readdirSync(join(ROOT, RES_DIR, "LF_Residents_Everon1989")).filter((f) => f.endsWith(".conf")).map((f) => read(`${RES_DIR}/LF_Residents_Everon1989/${f}`))].join("\n");
for (const place of Object.keys(HOMES_BY_PLACE)) {
const HOMES = HOMES_BY_PLACE[place];
const snake = place.replace(/-/g, "_");
const layer = read(`${LAYER_DIR}/Homes_${place}_resident.layer`);
// A home that keeps its slot's House place: Saint-Philippe's residents slot, Levie's house slot (`existingLayer`), Meaux's house slot (the slot layer that holds the place id).
const slotLayers = readdirSync(join(ROOT, LAYER_DIR)).filter((f) => f.startsWith(`Place_${place}_`)).map((f) => read(`${LAYER_DIR}/${f}`)).join("\n");
const sharedOf = (h) => (h.existingLayer ? read(`${LAYER_DIR}/${h.existingLayer}`) : slotLayers);
const conf = confAll;
const signs = read(`${SIGN_DIR}/${signFileName(place)}`);
const st = read(ST_FILE);
check(new Set(HOMES.map((h) => placeIdOf(place, h))).size >= HOMES.length - 1, "the homes' place ids are distinct (b15 names the shared place)");
for (const h of HOMES) {
  const id = placeIdOf(place, h);
  if (h.existing) {
    check(sharedOf(h).includes(`m_sId "${id}"`), `${h.resident}: the slot places ${id}`);
    check(layer.includes(`m_sSignId "${signId(h)}"`), `${h.resident}: the layer has a plate`);
    if (h.lock) check(layer.includes("LF_BuildingLock.et") && layer.includes('m_sSignKey "#LF-Everon-Lock_Private"'), `${h.resident}: the layer locks the house (the slot has no lock)`);
    if (h.lock) check(!layer.includes("LF_HouseMarker"), `${h.resident}: no second House place beside the slot's ${id}`);
    for (const c of h.also ?? []) {
      const cAt = conf.indexOf(`m_sId "${c}"`);
      const cNext = conf.indexOf("m_sOp", cAt);
      check(cAt >= 0 && conf.slice(cAt, cNext < 0 ? conf.length : cNext).includes(`m_sHomePlaceId "${id}"`), `${c}: lives in ${id} too`);
    }
  } else {
    check(layer.includes(`m_sId "${id}"`) && layer.includes('m_sKind "House"'), `${h.resident}: the layer places the House ${id}`);
    check(layer.includes(`m_sSignId "${signId(h)}"`), `${h.resident}: the layer has a plate`);
    check(layer.includes(`ResidentBench_${snake}_${h.row.replace(":", "_")} `) && layer.includes('m_sAnchorId "bench"'), `${h.resident}: the layer has a bench anchor outside the house`);
    check(layer.includes("LF_HouseManagerComponent"), "the markers are house markers");
    // A home with `doorLight` has a porch light on the plate's wall plane: the lantern glow, 0.25 m out and 0.7 m up from the plate (an unseated glow fails the island audit).
    const plate = layer.match(new RegExp(String.raw`GenericEntity ResidentPlate_${snake}_${h.row.replace(":", "_")} [^\n]*\{[\s\S]*?coords (\S+) (\S+) (\S+)\s+angleY (\S+)`));
    const lamp = layer.match(new RegExp(String.raw`GenericEntity ResidentLight_${snake}_${h.row.replace(":", "_")} : "([^"]+)" \{\s+coords (\S+) (\S+) (\S+)`));
    if (!h.doorLight) check(!lamp, `${h.resident}: no porch light was asked for`);
    else if (!plate) check(false, `${h.resident}: the plate is found for its porch light`);
    else {
      check(lamp && lamp[1] === LIGHT_PREFAB, `${h.resident}: the layer has a porch light (the lantern glow) by the plate`);
      const at = lightAt({ coords: [Number(plate[1]), Number(plate[2]), Number(plate[3])], yaw: Number(plate[4]) }, h).split(" ");
      check(lamp && [2, 3, 4].every((i) => Math.abs(Number(lamp[i]) - Number(at[i - 2])) < 0.002), `${h.resident}: the porch light stands on the plate's wall plane (${at.join(" ")})`);
    }
  }
  const at = conf.indexOf(`m_sId "${h.resident}"`);
  const next = conf.indexOf("m_sOp", at); // the next record starts at its own m_sOp
  const body = at < 0 ? "" : conf.slice(at, next < 0 ? conf.length : next);
  check(body.includes(`m_sHomePlaceId "${id}"`), `${h.resident}: the resident overlay names the home ${id}`);
  check(signs.includes(`m_sId "${signId(h)}"`) && signs.includes(`#${titleKey(h)}`), `${h.resident}: the sign overlay has the plate`);
  check(st.includes(`Id "${titleKey(h)}"`), `${h.resident}: the plate title is a pack string`);
  // Every resident of the home (the test everon/residents resolves `#LF-Resident_<id>_Name`; #6208 shipped without them and the main guard reverted it).
  for (const r of [h.resident, ...(h.also ?? [])]) check(st.includes(`Id "LF-Resident_${r}_Name"`), `${r}: the resident's display name is a pack string`);
}
check(!/m_sOwner/.test(layer), "no resident home has an owner");
check(withTitles(st, HOMES) === st, "the string table already holds every plate title (the generator adds nothing)");
check(existsSync(join(ROOT, "docs/everon/places", place, "resident-homes.json")), "resident-homes.json is committed");
// Every home with a glow (#6191): a lit window glow on the plate's wall, on from 18:00 and still on at 22:00.
for (const h of HOMES) {
  const glow = layer.match(new RegExp(String.raw`ResidentGlow_${snake}_${h.row.replace(":", "_")} [^\n]*\{[\s\S]*?m_fHourOff (\d+)`));
  if (h.glow) check(glow && Number(glow[1]) >= 23, `${h.resident}: a doorstep glow that is still on at 22:00`);
  else check(!glow, `${h.resident}: no glow row without the flag`);
}
// #6078: every door, door2 and bench anchor of a home stands on the ground the island's server probed under it (a place with no probe file has not been regenerated yet).
const anchorPins = join(ROOT, "tools/town/terrain", `${place}-resident-homes.json`);
if (existsSync(anchorPins)) {
  const pins = JSON.parse(readFileSync(anchorPins, "utf8")).points ?? {};
  let seen = 0;
  for (const m of layer.matchAll(/GenericEntity (Resident(?:Door|Door2|Bench)_\S+) \{[\s\S]*?coords (\S+) (\S+) (\S+)/g)) {
    const g = pins[pinKey(Number(m[2]), Number(m[4]))];
    const gap = Number(m[3]) - g;
    seen++;
    check(Number.isFinite(g), `${m[1]}: the ground probe has its spot`);
    check(Number.isFinite(g) && Math.abs(gap) <= ANCHOR_BAND + 0.001, `${m[1]}: stands on the ground (origin ${Math.round(gap * 100) / 100} m over the terrain, band +-${ANCHOR_BAND})`);
  }
  check(seen > 0, `${place}: the layer's anchors are found for the ground check`);
}
const hasLocks = existsSync(join(ROOT, LAYER_DIR, `Locks_${place}.layer`)); // Meaux's lock card has not run yet: its resident house carries its own lock
if (hasLocks) check(locksMain([place, "--check"], { root: ROOT }) === 0, "`town locks --check` agrees with the committed layer");
const locks = hasLocks ? read(`${LAYER_DIR}/Locks_${place}.layer`) : "";
for (const h of HOMES) if (!h.existing) check(!locks.includes(`Lock_${snake}_${h.row.replace(":", "_")} `), `${place} ${h.row} keeps no Private lock marker`);
}

// #6078: an anchor stands on the probed ground (Montignac b146's door and bench stood 0.65 and 0.87 m under it, Saint-Philippe b117's bench 1.62 m over it).
check(settleAnchorY(164.1, 164.75) === 164.75, "an anchor 0.65 m under the terrain is set to the ground");
check(settleAnchorY(22.2, 20.576) === 20.576, "an anchor 1.62 m over the terrain is set to the ground");
check(settleAnchorY(12.5, 12.4) === 12.5, "an anchor within the band keeps its height");
check(settleAnchorY(5, null) === 5, "no probed ground keeps the seated height");
{
  const plate = { coords: [100, 11.7, 200], yaw: 0 };
  const seated = anchorSpots({ row: "sp:b00" }, plate);
  const ground = { [pinKey(seated.door[0], seated.door[2])]: 9.5, [pinKey(seated.bench[0], seated.bench[2])]: 10.2 };
  const settled = anchorSpots({ row: "sp:b00" }, plate, ground);
  check(seated.door[1] === 10.3 && settled.door[1] === 9.5 && settled.bench[1] === 10.3, "anchorSpots seats a door and a bench on the plate's floor, and settles each on its probed ground");
  check(!anchorSpots({ row: "sp:b00", existing: "x.house" }, plate).door && !!anchorSpots({ row: "sp:b00", existing: "x.house", also: ["w"] }, plate).door2, "a home whose slot places the anchors writes only door2");
}

// A fixture room, 4 x 4 m and 3 m tall, centred on the origin: a plate on its outside face looks at open air, one on an inside face looks at the far wall.
const quad = (a, b, c, d) => [{ p: [a, b, c] }, { p: [a, c, d] }];
const room = [
  ...quad([-2, 0, 2], [2, 0, 2], [2, 3, 2], [-2, 3, 2]),
  ...quad([-2, 0, -2], [2, 0, -2], [2, 3, -2], [-2, 3, -2]),
  ...quad([2, 0, -2], [2, 0, 2], [2, 3, 2], [2, 3, -2]),
  ...quad([-2, 0, -2], [-2, 0, 2], [-2, 3, 2], [-2, 3, -2]),
];
const fx = { x: 0, y: 0, z: 0, yaw: 0 };
check(wallInFront(room, fx, [0, 1.4, -2.03], 180) === null, "fixture: a plate on the outside of the south wall faces open air");
check(wallInFront(room, fx, [0, 1.4, -1.97], 0) !== null, "fixture: a plate on the inside of the south wall faces the north wall");
check(plateProblem({ walls: room, host: fx, coords: [0, 1.4, -1.97], yaw: 0 }) !== null, "fixture: plateProblem names the plate inside the room");
check(plateProblem({ walls: room, host: fx, coords: [0, 1.4, -2.03], yaw: 180 }) === null, "fixture: plateProblem passes the plate on the street side");

// The committed plates, against the real shells (needs the game's paks; skipped without them).
for (const place of Object.keys(HOMES_BY_PLACE)) {
const HOMES = HOMES_BY_PLACE[place];
const layer = read(`${LAYER_DIR}/Homes_${place}_resident.layer`);
const purpose = JSON.parse(read(`docs/everon/places/${place}/purpose.json`));
const dossier = JSON.parse(read(`docs/everon/places/${place}/dossier.json`));
const doors = loadDoors(ROOT, place);
const reader = shellReader(ROOT);
let judged = 0;
for (const h of HOMES) {
  const building = dossier.buildings.find((b) => b.id === purpose.buildings.find((r) => r.id === h.row)?.building);
  const m = layer.match(new RegExp(String.raw`GenericEntity ResidentPlate_${place.replace(/-/g, "_")}_${h.row.replace(":", "_")} [^\n]*\{[\s\S]*?coords (\S+) (\S+) (\S+)\s+angleY (\S+)`));
  if (!m || !building) {
    check(false, `${h.resident}: the plate and its building are found`);
    continue;
  }
  const walls = (await reader.shell(building.prefab))?.walls ?? null;
  if (!walls) continue;
  judged++;
  const why = plateProblem({ walls, host: building, doors, coords: [Number(m[1]), Number(m[2]), Number(m[3])], yaw: Number(m[4]) });
  check(!why, `${h.resident}: the plate faces open air (${why ?? ""})`);
}
console.log(judged ? `residenthomes ${place}: ${judged} committed plate(s) judged against their shells` : `residenthomes ${place}: no game paks here, the committed plates were not judged against their shells`);
}

if (failed) {
  console.log(`residenthomes selftest: ${failed} failed`);
  process.exit(1);
}
console.log("residenthomes selftest: OK");
