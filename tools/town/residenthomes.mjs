// tools/town/residenthomes.mjs - `tools\cli town residenthomes <place>`: the resident cast live in their own houses, with name plates (#3233).
//
//   town residenthomes <place> [--dry] [--out-dir d]
//
// Per home in HOMES below (a building of the place's purpose.json row with purpose "c"):
//   a house marker (Prefabs/Systems/Houses/LF_HouseMarker.et, no owner and no key: the doors stay locked to players for good; residents are AI and
//     walk through) that is also an LF_Places `House` place with its own id, `<place>.home.<resident id>`, at the footprint centre;
//   a brass name plate (LF_Sign_PlateSmall, small, brass colours) on the entrance wall, seated by the drop planner (tools/town/drops.mjs);
//   a `door` resident anchor a metre and a half in front of the plate, so the resident stands on the doorstep, not in the middle of the house.
// Writes addons/LF_Everon1989/Worlds/MainWorld/MainWorld_Layers/Homes_<place>_resident.layer
//        addons/LF_Everon1989/Configs/Signs/LF_Signs_Everon1989/LF_Signs_ResidentHomes.conf (+ .meta): one sign row per plate (#3555: its own file)
//        addons/LF_Everon1989/Language/lf_everon1989_localization.st: the plate titles (append-only; then `tools\cli regen-localization`)
//        docs/everon/places/<place>/resident-homes.json: the homes done; `town locks` drops their Private lock marker (the house marker carries them).
// The resident overlay names each home by `m_sHomePlaceId` (addons/LF_Everon1989/Configs/Residents/LF_Residents_Everon1989.conf).
// A generated file: rerun the script, never hand-edit. The island layer is written only from a ws/town-draft-<place>-* worktree (or --dry / --out-dir).
import { createHash } from "node:crypto";
import { spawnSync } from "node:child_process";
import { existsSync, mkdirSync, readFileSync, writeFileSync } from "node:fs";
import { dirname, join, relative, resolve } from "node:path";
import { fileURLToPath } from "node:url";
import { planDrop } from "./drops.mjs";
import { doorHit, loadDoors, probeSignGround } from "./homes.mjs";
import { toLocal } from "./kit.mjs";
import { shellReader } from "./seat.mjs";
import { pinKey, writePins } from "./terrain.mjs";

export const help = "residenthomes <place> [--dry]   the resident cast's houses (#3233): a locked house marker that is an LF_Places House with its own id, a brass name plate on the entrance wall and a door anchor; writes the layer, the sign rows, the plate strings and resident-homes.json";

const ROOT = resolve(dirname(fileURLToPath(import.meta.url)), "..", "..");
const SLUG_RX = /^[a-z0-9][a-z0-9-]*$/;
export const LAYER_DIR = "addons/LF_Everon1989/Worlds/MainWorld/MainWorld_Layers";
export const SIGN_DIR = "addons/LF_Everon1989/Configs/Signs/LF_Signs_Everon1989";
export const ST_FILE = "addons/LF_Everon1989/Language/lf_everon1989_localization.st";
export const MARKER_PREFAB = "{4D1B7E92A6C03F58}Prefabs/Systems/Houses/LF_HouseMarker.et";
export const LOCK_COMPONENT_GUID = "{A3F1C5D7092E4B68}";
export const PLATE_PREFAB = "{9182BD264965878C}Prefabs/Props/Signs/LF_Sign_PlateSmall.et";
export const PLATE_SIGN_COMPONENT_GUID = "{A19037297E81C6EC}";
export const HOUSE_COMPONENT_GUID = "{6E2F9A13B7D40C85}";
export const KEY_OWNED = "#LF-Everon-Lock_Private";
export const KEY_PRIVATE = "#LF-Everon-Lock_Private";
// A home: the purpose row it stands on, the resident who lives there (LF_Residents_Everon1989.conf) and the plate's wording. The teller's and
// the clerk's names are this card's invention (the pack names neither yet).
export const HOMES_BY_PLACE = {
  "saint-philippe": [
    { row: "sp:b15", resident: "cafe_owner", key: "CafeOwner", plate: "Mr. O. Marchand", existing: "{place}.residents" },
    // `doorLight`: a porch light by the plate; the 22:00 look showed these doorsteps and plates black (#6100). b15 got its own in the residents kit (#6071).
    { row: "sp:b17", resident: "old_man", key: "OldMan", plate: "Mr. G. Lenoir", doorLight: true },
    { row: "sp:b117", resident: "night_shift", key: "NightShift", plate: "Mr. R. Duval", doorLight: true },
    { row: "sp:b50", resident: "teller", key: "Teller", plate: "Mrs. C. Girard", doorLight: true },
    { row: "sp:b09", resident: "store_clerk", key: "StoreClerk", plate: "Mr. P. Roche", doorLight: true },
  ],
  // Montignac (#6155): the four occupied village houses of the purpose table (card MOP, #6141), each the home of one resident.
  montignac: [
    // `doorLight`: a porch light on the wall by the plate. The village has no street lamps, so at 22:00 the door and its plate were black (#6155 follow-up).
    { row: "sp:b146", resident: "montignac_fabre", key: "MontignacFabre", plate: "Mr. J. Fabre", doorLight: true },
    { row: "sp:b151", resident: "montignac_vidal", key: "MontignacVidal", plate: "Mr. A. Vidal", doorLight: true },
    { row: "sp:b155", resident: "montignac_costa", key: "MontignacCosta", plate: "Mr. H. Costa", doorLight: true },
    { row: "sp:b159", resident: "montignac_perrin", key: "MontignacPerrin", plate: "Mr. L. Perrin", doorLight: true },
  ],
  // Meaux (#6173): the one purpose "c" row is the resident townhouse b02 (the house slot, #6167), a couple. The slot's layer already places the House
  // `meaux.house` with the `door` and `bench` anchors and the lit doorstep, so this entry adds the plate, a Private building lock (`lock`: the slot has
  // none, and resident-homes.json keeps `town locks` from writing a second) and the wife as a second resident of the same home (`also`).
  meaux: [
    { row: "sp:b02", resident: "meaux_garnier", key: "MeauxGarnier", plate: "The Garniers", existing: "meaux.house", lock: true, also: ["meaux_garnier_wife"] },
  ],
  // Levie (#6191): b10 is the house slot (Place_levie_house.layer: the House `levie.house`, a doorstep, two benches and a porch lantern), so it
  // takes a plate and a doorstep glow only and keeps its Private lock marker (`keepLock`: the slot has no house marker); b01, the house behind the
  // town board, gets the full set. `glow`: a window glow on the plate's wall so the plate and the doorstep read at 22:00.
  levie: [
    { row: "sp:b10", resident: "levie_garnier", key: "LevieGarnier", plate: "Mr. R. Garnier", existing: "levie.house", existingLayer: "Place_levie_house.layer", keepLock: true, glow: true },
    { row: "sp:b01", resident: "levie_faure", key: "LevieFaure", plate: "Mr. M. Faure", glow: true },
  ],
  // Chotain (#6208): the one purpose "c" row is b05, the house slot (Place_chotain_house.layer: the House `chotain.house`, a doorstep with a lantern, two
  // benches and the door and bench anchors), a couple. Like Meaux's townhouse the slot has no lock, so `lock` adds the Private building lock here, and
  // `also` puts the wife on the door2 anchor. `glow`: a window glow on the plate's wall so the plate reads at 22:00.
  chotain: [
    { row: "sp:b05", resident: "chotain_besson", key: "ChotainBesson", plate: "The Bessons", existing: "chotain.house", lock: true, glow: true, also: ["chotain_besson_wife"] },
  ],
  // Gravette (#6808): the one purpose "c" row is b03, the house south-west of the pub (Mr. P. Lambert). The hamlet has no street lamps, so the home
  // carries a porch light (`doorLight`) for the 22:00 look.
  gravette: [
    { row: "sp:b03", resident: "gravette_lambert", key: "GravetteLambert", plate: "Mr. P. Lambert", doorLight: true },
  ],
  // Figari (#6868): the three resident homes of the purpose table (card FGR, #6854): the townhouse b04 south-west of the square (Mrs. L. Garnier), the
  // main-street house b05 (Mr. G. Perrin) and the west-road house b13 (Mr. H. Duval). The village has no street lamps, so each home carries a porch
  // light (`doorLight`) for the 22:00 look.
  figari: [
    { row: "sp:b04", resident: "figari_garnier", key: "FigariGarnier", plate: "Mrs. L. Garnier", doorLight: true },
    { row: "sp:b05", resident: "figari_perrin", key: "FigariPerrin", plate: "Mr. G. Perrin", doorLight: true, lightOut: 0.12, lightLift: 0.5 },
    { row: "sp:b13", resident: "figari_duval", key: "FigariDuval", plate: "Mr. H. Duval", doorLight: true },
  ],
  // Tyrone (#6807): the two resident homes of the purpose table (card TYL, #6763): the townhouse b01 behind the town board (Mrs. C. Roux) and the
  // north-road house b28 (Mr. J. Moreau). The hamlet has no street lamps, so each home carries a porch light (`doorLight`) for the 22:00 look.
  tyrone: [
    { row: "sp:b01", resident: "tyrone_roux", key: "TyroneRoux", plate: "Mrs. C. Roux", doorLight: true },
    { row: "sp:b28", resident: "tyrone_moreau", key: "TyroneMoreau", plate: "Mr. J. Moreau", doorLight: true },
  ],
  // Villeneuf (#6881): the three resident homes of the purpose table (card VLL, #6855): the wooden cottage b15 by the well (Mr. A. Lefort), the mountain
  // cottage b21 on the west road (Mrs. C. Rousseau) and the village house b28 at the south-west end of the main road (Mr. J. Marchand). The village has no
  // street lamps, so each home carries a porch light (`doorLight`) for the 22:00 look.
  villeneuf: [
    { row: "sp:b15", resident: "villeneuf_lefort", key: "VilleneufLefort", plate: "Mr. A. Lefort", doorLight: true },
    { row: "sp:b21", resident: "villeneuf_rousseau", key: "VilleneufRousseau", plate: "Mrs. C. Rousseau", doorLight: true },
    { row: "sp:b28", resident: "villeneuf_marchand", key: "VilleneufMarchand", plate: "Mr. J. Marchand", doorLight: true, lightOut: 0.1 },
  ],
  // Morton (#6924): the four resident homes of the purpose table (card MTR, #6911): the townhouse b02 north of the fountain (Mrs. H. Girard), the
  // townhouse b09 on the west road (Mr. P. Dubois), the village house b25 on the south-east road (Mr. L. Fontaine) and the village house b28 on the
  // south-west lane (Mrs. S. Bernard). The town has no street lamps at its edges, so each home carries a porch light (`doorLight`) for the 22:00 look.
  morton: [
    { row: "sp:b02", resident: "morton_girard", key: "MortonGirard", plate: "Mrs. H. Girard", doorLight: true },
    { row: "sp:b09", resident: "morton_dubois", key: "MortonDubois", plate: "Mr. P. Dubois", doorLight: true },
    { row: "sp:b25", resident: "morton_fontaine", key: "MortonFontaine", plate: "Mr. L. Fontaine", doorLight: true },
    { row: "sp:b28", resident: "morton_bernard", key: "MortonBernard", plate: "Mrs. S. Bernard", doorLight: true },
  ],
  // Lamentin (#6958): the three resident homes of the purpose table (card LAR, #6946): the green cottage b04 north-west of the crossroads (Mr. T. Lefevre),
  // the main-street townhouse b17 (Mrs. N. Aubert) and the west-lane townhouse b34 (Mr. D. Giraud). The town has no street lamps at its edges, so each home
  // carries a porch light (`doorLight`) for the 22:00 look.
  lamentin: [
    { row: "sp:b04", resident: "lamentin_lefevre", key: "LamentinLefevre", plate: "Mr. T. Lefevre", doorLight: true },
    { row: "sp:b17", resident: "lamentin_aubert", key: "LamentinAubert", plate: "Mrs. N. Aubert", doorLight: true },
    { row: "sp:b34", resident: "lamentin_giraud", key: "LamentinGiraud", plate: "Mr. D. Giraud", doorLight: true },
  ],
  // Le Moule (#6938): the two resident homes of the purpose table (card LMR, #6926): the cottage b04 by the bus stop on the east road (Mr. E. Bertrand)
  // and the wooden cottage b13 on the west lane (Mrs. A. Chevalier). The village has no street lamps, so each home carries a porch light (`doorLight`)
  // for the 22:00 look.
  lemoule: [
    { row: "sp:b04", resident: "lemoule_bertrand", key: "LemouleBertrand", plate: "Mr. E. Bertrand", doorLight: true },
    { row: "sp:b13", resident: "lemoule_chevalier", key: "LemouleChevalier", plate: "Mrs. A. Chevalier", doorLight: true },
  ],
  // Étoupe (#7089): the two resident homes of the purpose table (card ETR, #7041): the Village 1I06 house b35 beside the fuel station on the Saint-Philippe road
  // (Mrs. F. Garnier) and the Village 1I02 house b44 on the south approach of the main road (Mr. B. Renaud). The hamlet has no street lamps, so each home
  // carries a porch light (`doorLight`) for the 22:00 look.
  etoupe: [
    { row: "sp:b35", resident: "etoupe_garnier", key: "EtoupeGarnier", plate: "Mrs. F. Garnier", doorLight: true },
    { row: "sp:b44", resident: "etoupe_renaud", key: "EtoupeRenaud", plate: "Mr. B. Renaud", doorLight: true },
  ],
  // Erquy (#7173): the three resident homes of the purpose table (card ERN, #7045): the green farmhouse b03 east of the road junction (Mr. Y. Guillou),
  // the villa b06 beside the cottage b01 (Mrs. M. Thibault) and the house b17 on the south-east lane (Mr. E. Lemoine). The village has no street lamps,
  // so each home carries a porch light (`doorLight`) for the 22:00 look.
  erquy: [
    { row: "sp:b03", resident: "erquy_guillou", key: "ErquyGuillou", plate: "Mr. Y. Guillou", doorLight: true },
    { row: "sp:b06", resident: "erquy_thibault", key: "ErquyThibault", plate: "Mrs. M. Thibault", doorLight: true },
    { row: "sp:b17", resident: "erquy_lemoine", key: "ErquyLemoine", plate: "Mr. E. Lemoine", doorLight: true },
  ],
  // Durras (#7138): the four resident homes of the purpose table (card DUN, #7043): the townhouse b04 beside the pub on the west lane (Mrs. M. Pichon), the Village
  // house b18 at the north-west end (Mr. T. Delmas), the cottage b36 at the south junction (Mr. A. Roussel) and the farmhouse b44 on the west road (Mr. C. Esteve).
  // The village has no street lamps at its edges, so each home carries a porch light (`doorLight`) for the 22:00 look.
  durras: [
    { row: "sp:b04", resident: "durras_pichon", key: "DurrasPichon", plate: "Mrs. M. Pichon", doorLight: true },
    { row: "sp:b18", resident: "durras_delmas", key: "DurrasDelmas", plate: "Mr. T. Delmas", doorLight: true },
    { row: "sp:b36", resident: "durras_roussel", key: "DurrasRoussel", plate: "Mr. A. Roussel", doorLight: true },
    { row: "sp:b44", resident: "durras_esteve", key: "DurrasEsteve", plate: "Mr. C. Esteve", doorLight: true },
  ],
  // Saint-Pierre (#7081): the thirteen resident homes of the purpose table (card SPRRESID, #7040): the Prefab 2I01/2I02 houses b31, b36, b51, b57, b79 and b91
  // west and north of the square, the village houses b56, b68, b85, b94, b115 and b117 east of it, and the village house b95 on the west lane. The town has no street
  // lamps outside the square, so each home carries a porch light (`doorLight`) for the 22:00 look.
  "saint-pierre": [
    { row: "sp:b31", resident: "saintpierre_rousset", key: "SaintPierreRousset", plate: "Mr. A. Rousset", doorLight: true },
    { row: "sp:b36", resident: "saintpierre_laurent", key: "SaintPierreLaurent", plate: "Mrs. M. Laurent", doorLight: true },
    { row: "sp:b51", resident: "saintpierre_petit", key: "SaintPierrePetit", plate: "Mr. C. Petit", doorLight: true },
    { row: "sp:b56", resident: "saintpierre_mercier", key: "SaintPierreMercier", plate: "Mrs. J. Mercier", doorLight: true },
    { row: "sp:b57", resident: "saintpierre_blanc", key: "SaintPierreBlanc", plate: "Mr. F. Blanc", doorLight: true },
    { row: "sp:b68", resident: "saintpierre_gauthier", key: "SaintPierreGauthier", plate: "Mrs. E. Gauthier", doorLight: true },
    { row: "sp:b79", resident: "saintpierre_fournier", key: "SaintPierreFournier", plate: "Mr. S. Fournier", doorLight: true },
    { row: "sp:b85", resident: "saintpierre_lacroix", key: "SaintPierreLacroix", plate: "Mrs. D. Lacroix", doorLight: true },
    { row: "sp:b91", resident: "saintpierre_boyer", key: "SaintPierreBoyer", plate: "Mr. G. Boyer", doorLight: true },
    { row: "sp:b94", resident: "saintpierre_colin", key: "SaintPierreColin", plate: "Mrs. R. Colin", doorLight: true },
    { row: "sp:b95", resident: "saintpierre_masson", key: "SaintPierreMasson", plate: "Mr. V. Masson", doorLight: true },
    { row: "sp:b115", resident: "saintpierre_guerin", key: "SaintPierreGuerin", plate: "Mrs. T. Guerin", doorLight: true },
    { row: "sp:b117", resident: "saintpierre_barbier", key: "SaintPierreBarbier", plate: "Mr. N. Barbier", doorLight: true },
  ],
};
export const HOMES = HOMES_BY_PLACE["saint-philippe"];
const PLACE_NAMES = { "saint-philippe": "Saint-Philippe", montignac: "Montignac", levie: "Levie", meaux: "Meaux", chotain: "Chotain", tyrone: "Tyrone", gravette: "Gravette", villeneuf: "Villeneuf", figari: "Figari", morton: "Morton", lamentin: "Lamentin", lemoule: "Le Moule", etoupe: "Étoupe", "saint-pierre": "Saint-Pierre", durras: "Durras", erquy: "Erquy" };
// The night glow (#6191): the pack's LF_WindowGlow (tools/town/nightlights.mjs), on the plate's wall plane, a little out and above, so the plate
// and the doorstep in front of it are lit from 18:00 until the hour off (a home goes dark at 23:00, so 22:00 is lit).
export const GLOW_PREFAB = "{E24B79E78F3A5685}Prefabs/Props/Lights/LF_WindowGlow.et";
export const GLOW_COMPONENT_GUID = "{56B3030CD27BB27B}";
export const GLOW_OUT = 0.35; // metres off the wall, along the plate's facing
export const GLOW_UP = 0.3; // metres over the plate
export const GLOW_HOUR_OFF = 23;
// Saint-Philippe keeps the file the first card wrote; another place gets its own sign overlay, so a run never overwrites a sibling's rows.
export const signFileName = (place) => (place === "saint-philippe" ? "LF_Signs_ResidentHomes.conf" : `LF_Signs_${place.split("-").map((w) => w[0].toUpperCase() + w.slice(1)).join("")}_ResidentHomes.conf`);
const PLATE_LIFT = 1.4; // metres over the ground: a name plate sits at about door-handle height
const PLATE_SCALE = 0.5; // the vanilla 90 x 45 cm plate, halved
const DOOR_OUT = 1.5; // the door anchor stands this far in front of the plate
const DOOR2_OUT = 2.8; // the second resident's doorstep anchor: further out than `door`, so the two never stand on one spot
export const LIGHT_PREFAB = "{86D9B6CC9F81ADAF}Prefabs/Props/Lights/LF_LanternGlow.et"; // a warm point light, on from 18:00 to 06:00 (LF_NightLightComponent)
export const LIGHT_OUT = 0.25; // the porch light stands this far off the wall plane: the audit calls a light more than 0.6 m from every surface unattached, and measures along the world axes, so a wall turned 45 degrees reads 1.4 times as far (0.4 m read 0.72 m on b146, yaw 46)
export const LIGHT_LIFT = 0.7; // over the plate: about 2.1 m over the doorstep, the door's head height
const BENCH_OUT = 3.2; // the bench anchor: further out on the street side, and to the side along the wall
const BENCH_SIDE = 1.5;
const SURVEYS = { sp: "", di: "-districts", dk: "-dock" };
const r3 = (n) => Math.round(n * 1000) / 1000;
const guid = (seed) => `{${createHash("sha1").update(seed).digest("hex").slice(0, 16).toUpperCase()}}`;
const entityName = (prefix, place, id) => `${prefix}_${place.replace(/-/g, "_")}_${id.replace(":", "_")}`;

// b15 already has the residents slot's House place, its marker and its anchors (one shared home, #3001) and stays as it is: the plate is all it gains
// and its resident names that place. Two Houses on one spot would tie in LF_ResidentAnchors, so it gets no second.
export const placeIdOf = (place, h) => (h.existing ? h.existing.replace("{place}", place) : `${place}.home.${h.resident}`);
export const titleKey = (h) => `LF-Sign_Home_${h.key}_Title`;
export const signId = (h) => `home_${h.resident}`;

// ---- the plate must hang on the OUTSIDE of the house (#3887). The drop planner seats a plate on the first wall its ray finds, and a ray that
// goes in through the doorway finds a room wall (b09's plate hung over the kitchen sink). A spot is taken only when nothing of the house's
// shell stands in front of it: three horizontal rays from the plate's face (straight out and 40 degrees either side) meet no wall within
// OUT_REACH. In a room they hit the opposite walls; on the street they leave the building behind.
export const OUT_REACH = 10;
export const OUT_SPREAD = 40;
export const OUT_STEP = 0.3; // the rays start this far in front of the plate's origin
const PLATE_BOX = { half: [0.23, 0.12, 0.03] }; // the scaled plate: about 45 x 22 cm, a few cm deep

// Segment/ray against one triangle, both faces (Moller-Trumbore): the distance along `d`, or null.
function rayTri(o, d, [a, b, c], max) {
  const sub = (p, q) => [p[0] - q[0], p[1] - q[1], p[2] - q[2]];
  const cross = (p, q) => [p[1] * q[2] - p[2] * q[1], p[2] * q[0] - p[0] * q[2], p[0] * q[1] - p[1] * q[0]];
  const dot = (p, q) => p[0] * q[0] + p[1] * q[1] + p[2] * q[2];
  const e1 = sub(b, a);
  const e2 = sub(c, a);
  const h = cross(d, e2);
  const det = dot(e1, h);
  if (Math.abs(det) < 1e-9) return null;
  const s = sub(o, a);
  const u = dot(s, h) / det;
  if (u < -1e-4 || u > 1 + 1e-4) return null;
  const q = cross(s, e1);
  const v = dot(d, q) / det;
  if (v < -1e-4 || u + v > 1 + 1e-4) return null;
  const t = dot(e2, q) / det;
  return t > 1e-4 && t <= max ? t : null;
}

// Pure: the nearest wall triangle in front of a plate, or null when it faces open air. `walls` are the host shell's triangles in host-local
// space ({ p: [[x,y,z] x3] }); `host` { x, y, z, yaw } is where that shell stands; `coords` and `yaw` are the plate's world place.
export function wallInFront(walls, host, coords, yaw) {
  const [lx, lz] = toLocal(coords[0] - host.x, coords[2] - host.z, host.yaw ?? 0);
  let best = null;
  for (const off of [0, -OUT_SPREAD, OUT_SPREAD]) {
    const k = ((yaw + off - (host.yaw ?? 0)) * Math.PI) / 180;
    const d = [Math.sin(k), 0, Math.cos(k)];
    const k0 = ((yaw - (host.yaw ?? 0)) * Math.PI) / 180;
    const o = [lx + Math.sin(k0) * OUT_STEP, coords[1] - host.y, lz + Math.cos(k0) * OUT_STEP];
    for (const w of walls) {
      const t = rayTri(o, d, w.p, OUT_REACH);
      if (t !== null && (!best || t < best.t)) best = { t, angle: off };
    }
  }
  return best;
}

// Pure: the plate's oriented box in the audit's shape ({ c, h, a }), for the door swing and walk-up test.
export function plateBox(coords, yaw) {
  const k = (yaw * Math.PI) / 180;
  return { c: [coords[0], coords[1] + PLATE_BOX.half[1], coords[2]], h: PLATE_BOX.half, a: [[Math.cos(k), 0, -Math.sin(k)], [0, 1, 0], [Math.sin(k), 0, Math.cos(k)]] };
}

// Pure-ish: why a plate at `coords` is not on a street-side wall, or null when it is. `walls` null (no readable shell) judges by the doors alone.
export function plateProblem({ walls, host, doors = [], coords, yaw }) {
  const hit = walls ? wallInFront(walls, host, coords, yaw) : null;
  if (hit) return `a wall stands ${Math.round(hit.t * 100) / 100} m in front of it (${hit.angle} deg): it hangs inside the house`;
  const door = doorHit(plateBox(coords, yaw), doors);
  return door ? door.text : null;
}

// ---- the anchors stand on the ground (#6078). The plate is seated on the host's wall at the building's dossier height (its floor), and the door and
// bench anchors were that height minus the plate's lift. The ground a doorstep really has can be a metre either way: Montignac b146's anchors
// stood 0.65 and 0.87 m under the terrain (the resident spawned in the ground) and Saint-Philippe b117's bench 1.62 m over it (a body in the
// air). After the first write the island's server probes the terrain under every anchor (`probeSignGround`, one boot, `--no-ground` skips it);
// an anchor within ANCHOR_BAND of it is left alone, any other is set to it. The residents' spawner snaps from 0.5 m over the anchor down 1.5 m.
export const ANCHOR_BAND = 0.2;

// Pure: the anchor's seated height `y` kept when it is within ANCHOR_BAND of the terrain `ground`, else the ground. No ground (null) keeps `y`.
export function settleAnchorY(y, ground) {
  if (!Number.isFinite(ground)) return y;
  return Math.abs(y - ground) <= ANCHOR_BAND ? y : r3(ground);
}

// Pure: the anchors a home writes, { door, bench, door2 } as [x, y, z] (absent when the home's slot places it), from its plate ({ coords, yaw }).
// `ground` is the probed terrain ({ "x,z": y }) or null: each anchor's height is settled on it.
export function anchorSpots(h, plate, ground = null) {
  const a = (plate.yaw * Math.PI) / 180;
  const at = (x, z) => [x, settleAnchorY(r3(plate.coords[1] - PLATE_LIFT), ground?.[pinKey(x, z)]), z];
  const spots = {};
  if (!h.existing) spots.door = at(r3(plate.coords[0] + Math.sin(a) * DOOR_OUT), r3(plate.coords[2] + Math.cos(a) * DOOR_OUT));
  if (h.also) spots.door2 = at(r3(plate.coords[0] + Math.sin(a) * DOOR2_OUT), r3(plate.coords[2] + Math.cos(a) * DOOR2_OUT));
  if (!h.existing) spots.bench = at(r3(plate.coords[0] + Math.sin(a) * BENCH_OUT + Math.cos(a) * BENCH_SIDE), r3(plate.coords[2] + Math.cos(a) * BENCH_OUT - Math.sin(a) * BENCH_SIDE));
  return spots;
}

// Pure: where a home's porch light stands, from its plate ({ coords, yaw }): out along the plate's facing, up a little.
// A home may set `lightOut` / `lightLift` when the default reads unattached on its wall (the audit measures along the world axes, #6868).
export function lightAt(plate, h = {}) {
  const a = (plate.yaw * Math.PI) / 180;
  const out = h.lightOut ?? LIGHT_OUT;
  const lift = h.lightLift ?? LIGHT_LIFT;
  return [r3(plate.coords[0] + Math.sin(a) * out), r3(plate.coords[1] + lift), r3(plate.coords[2] + Math.cos(a) * out)].join(" ");
}

// Pure: the layer text for one home: the marker that is the House place, the plate, the porch light (a home with `doorLight`) and the door anchor.
export function renderHome({ place, h, marker, plate, ground = null }) {
  const id = h.row;
  const a = (plate.yaw * Math.PI) / 180;
  const spots = anchorSpots(h, plate, ground);
  const door = spots.door;
  // `lock`: the House place comes from the slot's own layer, which has no lock; the building lock is the one `town locks` writes (a Private key).
  const locked = h.existing && h.lock ? [
    `GenericEntity ${entityName("ResidentLock", place, id)} : "{9D4A2E6B1F83C570}Prefabs/Systems/Houses/LF_BuildingLock.et" {`,
    " components {",
    '  LF_BuildingLockComponent "{5C81D0A7E3F2B469}" {',
    `   m_sSignKey "${KEY_PRIVATE}"`,
    "  }",
    " }",
    ` coords ${marker.x} ${marker.y} ${marker.z}`,
    "}",
  ] : [];
  const marked = h.existing ? locked : [
    `GenericEntity ${entityName("ResidentHome", place, id)} : "${MARKER_PREFAB}" {`,
    " components {",
    `  LF_BuildingLockComponent "${LOCK_COMPONENT_GUID}" {`,
    `   m_sSignKey "${KEY_PRIVATE}"`,
    `   m_sOwnedSignKey "${KEY_OWNED}"`,
    "  }",
    `  LF_HouseManagerComponent "${HOUSE_COMPONENT_GUID}" {`,
    "  }",
    `  LF_PlaceComponent "${guid(`resident-home-place:${placeIdOf(place, h)}`)}" {`,
    '   m_sKind "House"',
    `   m_sId "${placeIdOf(place, h)}"`,
    "  }",
    " }",
    ` coords ${marker.x} ${marker.y} ${marker.z}`,
    "}",
  ];
  const plated = [
    `GenericEntity ${entityName("ResidentPlate", place, id)} : "${PLATE_PREFAB}" {`,
    " components {",
    `  LF_SignComponent "${PLATE_SIGN_COMPONENT_GUID}" {`,
    `   m_sSignId "${signId(h)}"`,
    "   m_vRimColor 0.42 0.3 0.1",
    "   m_vPaintColor 0.72 0.55 0.22",
    "   m_vTextColor 0.1 0.07 0.03",
    "  }",
    " }",
    ` coords ${plate.coords.join(" ")}`,
    ` angleY ${plate.yaw}`,
    ` scale ${PLATE_SCALE}`,
    "}",
  ];
  // The `bench` anchor stands outside too: without one a resident sits at the house marker origin, inside the shell, and the walk out is a
  // 34 s stuck timeout (teller, 2026-11-19). b15 keeps the residents slot anchors (door and bench); the others get both outside.
  const benchAt = spots.bench;
  const benchstep = h.existing ? [] : [
    `GenericEntity ${entityName("ResidentBench", place, id)} {`,
    " components {",
    `  LF_ResidentAnchorComponent "${guid(`resident-home-bench:${id}`)}" {`,
    '   m_sAnchorId "bench"',
    "  }",
    " }",
    ` coords ${benchAt.join(" ")}`,
    ` angleY ${plate.yaw}`,
    "}",
  ];
  // b15 keeps its own door anchor (the residents slot placed it); the others get one on the doorstep.
  const doorstep = h.existing ? [] : [
    `GenericEntity ${entityName("ResidentDoor", place, id)} {`,
    " components {",
    `  LF_ResidentAnchorComponent "${guid(`resident-home-door:${id}`)}" {`,
    '   m_sAnchorId "door"',
    "  }",
    " }",
    ` coords ${door.join(" ")}`,
    ` angleY ${plate.yaw}`,
    "}",
  ];
  // A home with a second resident gets a `door2` anchor on the same doorstep, further out than the slot's `door` (two residents never share one
  // anchor: validate-npc-spots), as the residents slot's own `door2` does.
  const door2At = spots.door2;
  const doorstep2 = h.also ? [
    `GenericEntity ${entityName("ResidentDoor2", place, id)} {`,
    " components {",
    `  LF_ResidentAnchorComponent "${guid(`resident-home-door2:${id}`)}" {`,
    '   m_sAnchorId "door2"',
    "  }",
    " }",
    ` coords ${door2At.join(" ")}`,
    ` angleY ${plate.yaw}`,
    "}",
  ] : [];
  // The porch light: the plate's own wall plane, a little out and up, so it lights the plate and the doorstep and stays on the wall.
  const lit = !h.doorLight ? [] : [
    `GenericEntity ${entityName("ResidentLight", place, id)} : "${LIGHT_PREFAB}" {`,
    ` coords ${lightAt(plate, h)}`,
    "}",
  ];
  const glowAt = [r3(plate.coords[0] + Math.sin(a) * GLOW_OUT), r3(plate.coords[1] + GLOW_UP), r3(plate.coords[2] + Math.cos(a) * GLOW_OUT)];
  const glowed = !h.glow ? [] : [
    `GenericEntity ${entityName("ResidentGlow", place, id)} : "${GLOW_PREFAB}" {`,
    " components {",
    `  LF_NightLightComponent "${GLOW_COMPONENT_GUID}" {`,
    `   m_fHourOff ${GLOW_HOUR_OFF}`,
    "  }",
    " }",
    ` coords ${glowAt.join(" ")}`,
    "}",
  ];
  return [...marked, ...plated, ...lit, ...doorstep, ...doorstep2, ...benchstep, ...glowed, ""].join(String.fromCharCode(10));
}

// Pure: the sign rows (one per plate): the title only; the card shows just the name.
export function renderSigns(homes) {
  const out = ["LF_SignConfig {", " m_aSigns {"];
  for (const h of homes) out.push(`  LF_SignDef "${guid(`resident-home-sign:${h.resident}`)}" {`, '   m_sOp "add"', `   m_sId "${signId(h)}"`, `   m_sTitle "#${titleKey(h)}"`, "  }");
  out.push(" }", "}", "");
  return out.join("\n");
}

// Pure: the string table with the plate titles appended (rows already there are left alone). Never rewrites a row.
export function withTitles(st, homes, placeName = "Saint-Philippe") {
  const add = homes.filter((h) => !st.includes(`Id "${titleKey(h)}"`));
  if (!add.length) return st;
  const rows = add.map((h) => `    CustomStringTableItem "${guid(`resident-home-title:${h.resident}`)}" {\n     Id "${titleKey(h)}"\n     Target_en_us "${h.plate}"\n     Comment "Brass name plate beside the door of ${h.resident}'s home on ${placeName} (Everon 1989 pack, #3233). Printed on the plate and shown in the prompt as Read: ${h.plate}."\n    }`);
  const at = st.search(/\n {1,2}\}\n\}\s*$/); // the list closes one space in (the file's own layout), two in an older one
  if (at < 0) throw new Error("the pack string table does not end as expected");
  return `${st.slice(0, at)}\n${rows.join("\n")}${st.slice(at)}`;
}

export const metaText = (name) => `MetaFileClass {
 Name "${name}"
 Configurations {
  CONFResourceClass PC {
  }
  CONFResourceClass XBOX_ONE : PC {
  }
  CONFResourceClass XBOX_SERIES : PC {
  }
  CONFResourceClass PS4 : PC {
  }
  CONFResourceClass HEADLESS : PC {
  }
 }
}
`;

async function gameReader() {
  try {
    const vfs = await (await import("../lib/game-prefab.mjs")).gameVfs();
    return (rel) => (vfs.exists(rel) ? vfs.readTextFile(rel) : null);
  } catch {
    return null;
  }
}

const USAGE = "usage: tools\\cli town residenthomes <place> [--dry] [--no-ground] [--out-dir d]";

export async function main(args, { root = ROOT, shell: ctxShell = null, ground: ctxGround = null } = {}) {
  const flags = {};
  const pos = [];
  for (let i = 0; i < args.length; i++) {
    if (args[i] === "--out-dir") flags["out-dir"] = args[++i];
    else if (args[i] === "--dry" || args[i] === "--no-ground" || args[i] === "--help") flags[args[i].slice(2)] = true;
    else pos.push(args[i]);
  }
  if (flags.help || pos.length !== 1 || !SLUG_RX.test(pos[0])) {
    console.log(USAGE);
    return flags.help ? 0 : 2;
  }
  const place = pos[0];
  const branch = (() => {
    const r = spawnSync("git", ["rev-parse", "--abbrev-ref", "HEAD"], { cwd: root, encoding: "utf8", windowsHide: true });
    return r.status === 0 ? String(r.stdout).trim() : null;
  })();
  if (!flags.dry && !flags["out-dir"] && !new RegExp(`^ws/town-draft-${place}-[a-z0-9-]+$`).test(branch ?? "")) {
    console.log(`REFUSE  town residenthomes writes an island layer only from a ws/town-draft-${place}-<word> worktree (this is ${branch ?? "unknown"}); or pass --dry`);
    return 1;
  }
  const purposeFile = join(root, "docs", "everon", "places", place, "purpose.json");
  if (!existsSync(purposeFile)) {
    console.log(`REFUSE  no docs/everon/places/${place}/purpose.json`);
    return 1;
  }
  const purpose = JSON.parse(readFileSync(purposeFile, "utf8"));
  const dossiers = {};
  for (const [prefix, suffix] of Object.entries(SURVEYS)) {
    const f = join(root, "docs", "everon", "places", `${place}${suffix}`, "dossier.json");
    if (existsSync(f)) dossiers[prefix] = JSON.parse(readFileSync(f, "utf8"));
  }
  const shell = ctxShell ?? shellReader(root);
  const readGame = await gameReader();

  const homesOfPlace = HOMES_BY_PLACE[place];
  if (!homesOfPlace) {
    console.log(`REFUSE  no resident homes listed for ${place} (HOMES_BY_PLACE in tools/town/residenthomes.mjs)`);
    return 1;
  }
  const doors = loadDoors(root, place);
  const done = [];
  const refused = [];
  const placed = [];
  for (const h of homesOfPlace) {
    const row = (purpose.buildings ?? []).find((r) => r.id === h.row);
    if (!row || row.purpose !== "c") {
      refused.push(`${h.row}: not a purpose "c" row of ${place}`);
      continue;
    }
    const dossier = dossiers[h.row.split(":")[0]];
    const building = dossier?.buildings?.find((b) => b.id === row.building);
    const fp = building?.footprint ?? {};
    const marker = building ? { x: fp.cx ?? building.x, y: building.y, z: fp.cz ?? building.z } : null;
    if (!marker || ![marker.x, marker.y, marker.z].every(Number.isFinite)) {
      refused.push(`${h.row}: no footprint centre or ground height in the dossier`);
      continue;
    }
    // The entrance side first; a building with no known entrance, or one whose wall takes no plate, tries its other sides.
    let plan = null;
    let e = null;
    // A wall spot is taken only when it is on the street side of the house and clear of every door's swing and walk-up (#3887).
    const walls = (await shell.shell(building.prefab))?.walls ?? null;
    const accept = (ent) => {
      const k = (ent.yaw * Math.PI) / 180;
      const at = [r3(ent.coords[0] + Math.sin(k) * 0.03), ent.coords[1], r3(ent.coords[2] + Math.cos(k) * 0.03)];
      return !plateProblem({ walls, host: building, doors, coords: at, yaw: ent.yaw });
    };
    for (const turn of [0, 1, 3, 2]) {
      plan = await planDrop({ drop: { place: dossier.place.slug, building: row.building, turn, lift: PLATE_LIFT }, slotId: "resident-homes", dossier, root, shell, readGame, kitName: "resident-plate", accept });
      e = plan?.ok ? plan.ents?.rowEnts?.[0] : null;
      if (e && plan.seat?.rows?.[0]?.wall) break;
      e = null;
    }
    if (!e) {
      refused.push(`${h.row}: the plate could not be seated on a wall${plan?.errors?.length ? ` (${plan.errors.join("; ")})` : ""}`);
      continue;
    }
    const a = (e.yaw * Math.PI) / 180;
    const coords = [r3(e.coords[0] + Math.sin(a) * 0.03), e.coords[1], r3(e.coords[2] + Math.cos(a) * 0.03)];
    placed.push({ place, h, marker, plate: { coords, yaw: e.yaw } });
    done.push(h);
    console.log(`home  ${h.row} ${placeIdOf(place, h)} "${h.plate}": plate ${coords.join(" ")} yaw ${e.yaw}`);
  }
  for (const r of refused) console.log(`REFUSE  ${r}`);

  const outRoot = resolve(root, flags["out-dir"] ?? ".");
  const layerFile = join(outRoot, LAYER_DIR, `Homes_${place}_resident.layer`);
  const signFile = join(outRoot, SIGN_DIR, signFileName(place));
  const stFile = join(outRoot, ST_FILE);
  const homesFile = join(outRoot, "docs", "everon", "places", place, "resident-homes.json");
  const shown = (f) => relative(outRoot, f).replaceAll("\\", "/");
  if (flags.dry) {
    console.log(`SUMMARY town-residenthomes dry ${place}: ${done.length} of ${homesOfPlace.length} home(s); would write ${shown(layerFile)}, ${shown(signFile)}, ${shown(homesFile)}`);
    return refused.length ? 1 : 0;
  }
  if (refused.length) {
    console.log(`SUMMARY town-residenthomes fail ${place}: ${refused.length} home(s) refused, nothing written`);
    return 1;
  }
  for (const f of [layerFile, signFile, homesFile]) mkdirSync(dirname(f), { recursive: true });
  const renderAll = (ground) => placed.map((p) => renderHome({ ...p, ground })).join("");
  writeFileSync(layerFile, renderAll(null));
  // Stand each door and bench anchor on the ground it really has (#6078): the layer is on disk, so the island's server can probe under every anchor.
  let groundNote = "";
  const spots = placed.flatMap((p) => Object.values(anchorSpots(p.h, p.plate)));
  if (spots.length && !flags["out-dir"] && !flags["no-ground"]) {
    const probe = ctxGround ?? probeSignGround;
    let ground = null;
    try {
      ground = await probe(spots.map((s) => [s[0], s[2], s[1]]), { layerName: `Homes_${place}_resident.layer`, aroundY: spots[0][1] });
    } catch (err) {
      console.log(`WARN  ground probe failed (${err.message}); the anchors keep their seated height`);
    }
    let reset = 0;
    let missing = 0;
    for (const p of placed) {
      const seated = anchorSpots(p.h, p.plate);
      const settled = anchorSpots(p.h, p.plate, ground);
      for (const [k, s] of Object.entries(seated)) {
        if (!Number.isFinite(ground?.[pinKey(s[0], s[2])])) missing++;
        else if (settled[k][1] !== s[1]) {
          reset++;
          console.log(`ground  ${p.h.row} ${k} y ${s[1]} -> ${settled[k][1]} (terrain ${ground[pinKey(s[0], s[2])]})`);
        }
      }
    }
    writeFileSync(layerFile, renderAll(ground));
    // The probed ground is kept (tools/town/terrain/<place>-resident-homes.json) so the selftest checks every committed anchor against it offline.
    if (ground) writePins(root, place, "resident-homes", ground, new Date().toISOString().slice(0, 10));
    groundNote = `; ground ${reset} reset${missing ? `, ${missing} unprobed` : ""}`;
  }
  writeFileSync(signFile, renderSigns(done));
  const metaSeed = place === "saint-philippe" ? "resident-homes-sign-conf" : `resident-homes-sign-conf:${place}`;
  writeFileSync(`${signFile}.meta`, metaText(`${guid(metaSeed)}Configs/Signs/LF_Signs_Everon1989/${signFileName(place)}`));
  if (existsSync(stFile)) writeFileSync(stFile, withTitles(readFileSync(stFile, "utf8"), done, PLACE_NAMES[place] ?? place));
  writeFileSync(homesFile, `${JSON.stringify({ schema: 1, place, homes: done.map((h) => ({ id: h.row, resident: h.resident, placeId: placeIdOf(place, h), ...(h.also ? { also: h.also } : {}), ...(h.keepLock ? { keepLock: true } : {}) })) }, null, 1)}
`);
  console.log(`SUMMARY town-residenthomes ok ${place}: ${done.length} home(s), ${shown(layerFile)}, ${shown(signFile)}${groundNote}`);
  return 0;
}

if (process.argv[1] && resolve(process.argv[1]) === fileURLToPath(import.meta.url)) process.exit(await main(process.argv.slice(2), { root: ROOT }));
