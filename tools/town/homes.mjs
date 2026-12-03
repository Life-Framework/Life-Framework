// tools/town/homes.mjs - `tools\cli town homes <place>`: every home for sale of a place gets a house, a sign, a price and an unlocked door (#3584).
//
//   town homes <place> [--dry] [--only sp:b01,di:b05] [--no-audit] [--out-dir d]
//
// Reads  docs/everon/places/<place>/purpose.json   the allocation: a row with purpose "a", a houseId and a tier is a home for sale;
//        the place's dossiers (<place>, <place>-districts, <place>-dock) for each building's footprint centre, ground height and entrance.
// Writes addons/LF_Everon1989/Worlds/MainWorld/MainWorld_Layers/Homes_<place>.layer
//          per home: a house marker (Prefabs/Systems/Houses/LF_HouseMarker.et: the lock marker plus LF_HouseManagerComponent, whose
//          m_sDebugIdentifier is the houseId, so the owner and the key pass the doors and the sale saves under the id) at the footprint centre,
//          and LF_HouseSaleSign.et with the same houseId on the entrance wall, seated by the drop planner (tools/town/drops.mjs);
//        addons/LF_Everon1989/Configs/Property/LF_Property_Everon1989/LF_Property_Homes_<Place>.conf (+ .meta)
//          per home: an `m_aHouses` row (tier label and price by tier, TIERS below, display name from the row's `homeName`), in its own file of the overlay folder (#3555);
//        docs/everon/places/<place>/homes.json   the homes done; `town locks` reads it and drops their ForSaleSoon lock marker.
// Each sign is then stood on the terrain under it (one server boot, --no-ground skips it): the seat height is the host's floor, which a slope leaves metres off (#6098).
// A home whose sign cannot be seated is left out whole (it keeps its ForSaleSoon lock), never half done. Rerun the script, never hand-edit.
// Branch rule as `town drops`: the island layer is written only from ws/town-draft-<place>-homes (or --dry / --out-dir).
import { createHash } from "node:crypto";
import { spawnSync } from "node:child_process";
import { existsSync, mkdirSync, readFileSync, writeFileSync } from "node:fs";
import { dirname, join, relative, resolve } from "node:path";
import { fileURLToPath } from "node:url";
import { LIMITS, doorZone, obbPenetration } from "../../agent-box/place-audit.mjs";
import { planDrop } from "./drops.mjs";
import { toWorld } from "./kit.mjs";
import { main as locksMain } from "./locks.mjs";
import { shellReader } from "./seat.mjs";
import { pinKey, writePins } from "./terrain.mjs";

export const help = "homes <place> [--dry] [--only ids] [--no-audit]   the homes for sale of a place: a house marker (owner and key pass the doors), a For sale sign on the entrance wall, a price row in the pack's property overlay, no ForSaleSoon lock; writes the layer, the overlay file and homes.json";

const ROOT = resolve(dirname(fileURLToPath(import.meta.url)), "..", "..");
const SLUG_RX = /^[a-z0-9][a-z0-9-]*$/;
export const LAYER_DIR = "addons/LF_Everon1989/Worlds/MainWorld/MainWorld_Layers";
export const CONF_DIR = "addons/LF_Everon1989/Configs/Property/LF_Property_Everon1989";
export const MARKER_PREFAB = "{4D1B7E92A6C03F58}Prefabs/Systems/Houses/LF_HouseMarker.et";
export const LOCK_COMPONENT_GUID = "{A3F1C5D7092E4B68}";
export const HOUSE_COMPONENT_GUID = "{6E2F9A13B7D40C85}";
export const SIGN_PREFAB = "{2F815241C89039BC}Prefabs/Props/Property/LF_HouseSaleSign.et";
export const SALE_COMPONENT_GUID = "{59380F11830D8A96}";
export const KEY_FOR_SALE = "#LF-Everon-Lock_ForSale";
export const KEY_OWNED = "#LF-Everon-Lock_Private";
// Price by the allocation's size tier. A courier earns about $600 an hour (`tools\cli economy`) and the cheapest plot is $2800, so the
// first cottage is a few hours of play and a farmhouse a weekend; a villa is the long goal.
export const TIERS = {
  T1: { label: "Cottage", price: 4000 },
  T2: { label: "Village house", price: 6000 },
  T3: { label: "Family house", price: 8000 },
  T4: { label: "Town house", price: 10000 },
  T5: { label: "Farmhouse", price: 13000 },
  T6: { label: "Villa", price: 20000 },
};
const SURVEYS = { sp: "", di: "-districts", dk: "-dock" };
const r3 = (n) => Math.round(n * 1000) / 1000;
const guid = (seed) => `{${createHash("sha1").update(seed).digest("hex").slice(0, 16).toUpperCase()}}`;
const entityName = (prefix, place, id) => `${prefix}_${place.replace(/-/g, "_")}_${id.replace(":", "_")}`;
const camel = (place) => place.split("-").map((w) => w[0].toUpperCase() + w.slice(1)).join("");

// The sign prefab's bounds (LF_HouseSaleSign.et: a post 7.6 cm square, 2.9 m tall, origin 0.5 m under the ground line), so the door
// test needs no game install.
const SIGN_BOUNDS = { min: [-0.038, -0.505, -0.036], max: [0.038, 2.426, 0.04] };
const DOOR_MARGIN = 0.2; // a sign stands this far clear of a door's swing and walk-up zones, tighter than the audit's 0.1 m push-through

// Pure: the sign's oriented box in the audit's shape ({ c, h, a }) at `coords` (its origin) turned `yaw` degrees.
export function signBox(coords, yaw) {
  const b = SIGN_BOUNDS;
  const k = (yaw * Math.PI) / 180;
  const [ox, oz] = toWorld((b.min[0] + b.max[0]) / 2, (b.min[2] + b.max[2]) / 2, yaw);
  return {
    c: [coords[0] + ox, coords[1] + (b.min[1] + b.max[1]) / 2, coords[2] + oz],
    h: [0, 1, 2].map((i) => (b.max[i] - b.min[i]) / 2),
    a: [[Math.cos(k), 0, -Math.sin(k)], [0, 1, 0], [Math.sin(k), 0, Math.cos(k)]],
  };
}

// The sign is seated on the host's wall at the host building's dossier height (its floor), but the ground at the entrance wall can
// stand metres under or over that floor on a slope: sp-b108 floated 2.8 m, so no player could aim at it (#6098). After the seat, the
// terrain under each sign (`probeSignGround`, one server boot) says where the post really stands. The origin sits 0.5 m over the
// post's foot (SIGN_BOUNDS), so a gap (origin minus ground) from a buried hand's width to a post's foot just clear is a planted sign
// and is left alone; any other is reset to GROUND_GAP over the ground (the post foot about 0.25 m in the ground).
export const GROUND_BAND = { min: -0.4, max: 0.45 };
export const GROUND_GAP = 0.25;

// Pure: the sign's seated height `y` kept when it is within GROUND_BAND of the terrain `ground`, else the ground plus GROUND_GAP.
// No probed ground (null) keeps the seated height.
export function settleSignY(y, ground) {
  if (!Number.isFinite(ground)) return y;
  const gap = y - ground;
  if (gap >= GROUND_BAND.min && gap <= GROUND_BAND.max) return y;
  return r3(ground + GROUND_GAP);
}

// The terrain height under each point of `points` ([x, z]) as { "x,z": y }: one boot of the island's test server (pool). The layer
// the signs were just written to must be on disk. A point the probe cannot answer is absent from the result.
export async function probeSignGround(points, { layerName, aroundY }) {
  const { probeTerrain } = await import("./terrain.mjs");
  const pins = await probeTerrain(points, { layerName, aroundY });
  return pins.points;
}

// Pure: the first door whose swing (the leaf pushed 1 m both ways) or ground-level walk-up (3 m) the box stands in, or null.
// `doors` are the audit's door leaves: { root, rp (the building's origin), c, h, a }. Same zones as `audit placement` (doorZone).
export function doorHit(box, doors) {
  for (const d of doors) {
    const leaf = { c: d.c, h: d.h, a: d.a };
    if (Math.abs(leaf.c[0] - box.c[0]) > 15 || Math.abs(leaf.c[2] - box.c[2]) > 15) continue;
    const swing = doorZone(leaf);
    if (!swing) continue;
    const depth = obbPenetration(swing, box);
    if (depth > -DOOR_MARGIN) return { kind: "swing", root: d.root, depth, text: `in the swing of a door of ${d.root} (${r3(depth)} m in)` };
    const ground = d.c[1] - d.h[1] - d.rp[1] < 1.2;
    if (ground && obbPenetration(doorZone(leaf, LIMITS.doorWalk), box) > -DOOR_MARGIN) return { kind: "walk-up", root: d.root, depth, text: `in the walk-up to a door of ${d.root}` };
  }
  return null;
}

// The door leaves of a place's probe (tools/town/probes/doors-<place>.json), [] when it has none.
export function loadDoors(root, place) {
  const f = join(root, "tools", "town", "probes", `doors-${place}.json`);
  return existsSync(f) ? JSON.parse(readFileSync(f, "utf8")).doors ?? [] : [];
}

// The warning a place with no door probe gets (#6154): its signs were seated with no door test, so the run says so, loudly, and how to fix it.
export function noProbeWarning(place) {
  return [
    "!!! WARN  NO DOOR PROBE !!!",
    `!!! tools/town/probes/doors-${place}.json does not exist, so no For sale sign was checked against a door's swing or walk-up.`,
    `!!! Run \`tools\\cli town doorprobe ${place}\` (it reads the dump this run's audit wrote), then \`tools\\cli town homes ${place}\` again, and commit the probe.`,
  ];
}

// Pure: the homes of a purpose file: a row with purpose "a", a houseId and a known tier.
export function homeRows(purpose) {
  return (purpose.buildings ?? []).filter((r) => r.purpose === "a" && r.houseId && TIERS[r.tier]);
}

// Pure: the outbuildings the purpose table files under a home ("partOf": a shed, garage or greenhouse of a house). They are
// part of the house's plot, so they get no sale sign of their own; the run names them so no row is left out unexplained.
export function outbuildingRows(purpose) {
  return (purpose.buildings ?? []).filter((r) => r.purpose === "a" && !r.houseId && r.partOf);
}

// Pure: the layer text for one home: the house marker, then the sign.
export function renderHome({ place, row, marker, sign }) {
  const id = row.id;
  return [
    `GenericEntity ${entityName("Home", place, id)} : "${MARKER_PREFAB}" {`,
    " components {",
    `  LF_BuildingLockComponent "${LOCK_COMPONENT_GUID}" {`,
    `   m_sSignKey "${KEY_FOR_SALE}"`,
    `   m_sOwnedSignKey "${KEY_OWNED}"`,
    "  }",
    `  LF_HouseManagerComponent "${HOUSE_COMPONENT_GUID}" {`,
    `   m_sDebugIdentifier "${row.houseId}"`,
    "  }",
    " }",
    ` coords ${marker.x} ${marker.y} ${marker.z}`,
    "}",
    `GenericEntity ${entityName("HomeSign", place, id)} : "${SIGN_PREFAB}" {`,
    " components {",
    `  LF_HouseSaleComponent "${SALE_COMPONENT_GUID}" {`,
    `   m_sHouseId "${row.houseId}"`,
    "  }",
    " }",
    ` coords ${sign.coords.join(" ")}`,
    ` angleY ${sign.yaw}`,
    "}",
    "",
  ].join("\n");
}

// Pure: the overlay file: one m_aHouses row per home, added by house id.
export function renderOverlay(rows) {
  const out = ["LF_PropertyConfig {", " m_aHouses {"];
  for (const r of rows) {
    const t = TIERS[r.tier];
    out.push(`  LF_PropertyHouseDef "${guid(`home-row:${r.houseId}`)}" {`, '   m_sOp "add"', `   m_sHouseId "${r.houseId}"`, `   m_sTierLabel "${t.label}"`);
    // The house's own name (purpose.json `homeName`, US English, street or landmark style): the house key shows it (#5335).
    if (r.homeName) out.push(`   m_sDisplayName "${r.homeName}"`);
    out.push(`   m_iPrice ${t.price}`, "  }");
  }
  out.push(" }", "}", "");
  return out.join("\n");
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

function parseArgs(args) {
  const flags = {};
  const pos = [];
  const bad = [];
  for (let i = 0; i < args.length; i++) {
    const a = args[i];
    if (a === "--out-dir" || a === "--only") flags[a.slice(2)] = args[++i];
    else if (["--dry", "--no-audit", "--no-ground", "--help"].includes(a)) flags[a.slice(2)] = true;
    else if (a.startsWith("--")) bad.push(a);
    else pos.push(a);
  }
  return { flags, pos, bad };
}

const USAGE = "usage: tools\\cli town homes <place> [--dry] [--only sp:b01,di:b05] [--no-audit] [--no-ground] [--out-dir d]";

export async function main(args, { root = ROOT, shell: ctxShell = null, ground: ctxGround = null } = {}) {
  const { flags, pos, bad } = parseArgs(args);
  if (flags.help || bad.length || pos.length !== 1 || !SLUG_RX.test(pos[0])) {
    console.log(bad.length ? `unknown flag ${bad.join(", ")}\n${USAGE}` : USAGE);
    return flags.help ? 0 : 2;
  }
  const place = pos[0];
  const branch = (() => {
    const r = spawnSync("git", ["rev-parse", "--abbrev-ref", "HEAD"], { cwd: root, encoding: "utf8", windowsHide: true });
    return r.status === 0 ? String(r.stdout).trim() : null;
  })();
  // The slot's own worktree, or a follow-up on it (`...-homes-<word>`, brief town) once the first PR has merged.
  if (!flags.dry && !flags["out-dir"] && !(branch === `ws/town-draft-${place}-homes` || branch?.startsWith(`ws/town-draft-${place}-homes-`))) {
    console.log(`REFUSE  town homes writes an island layer only from the worktree ws/town-draft-${place}-homes or ws/town-draft-${place}-homes-<word> (this is ${branch ?? "unknown"}); or pass --dry`);
    return 1;
  }
  const placeDir = join(root, "docs", "everon", "places", place);
  if (!existsSync(join(placeDir, "purpose.json"))) {
    console.log(`REFUSE  no docs/everon/places/${place}/purpose.json`);
    return 1;
  }
  const purpose = JSON.parse(readFileSync(join(placeDir, "purpose.json"), "utf8"));
  const dossiers = {};
  for (const [prefix, suffix] of Object.entries(SURVEYS)) {
    const f = join(root, "docs", "everon", "places", `${place}${suffix}`, "dossier.json");
    if (existsSync(f)) dossiers[prefix] = JSON.parse(readFileSync(f, "utf8"));
  }
  let rows = homeRows(purpose);
  if (flags.only) {
    const want = new Set(String(flags.only).split(",").map((s) => s.trim()));
    rows = rows.filter((r) => want.has(r.id));
  }
  const shell = ctxShell ?? shellReader(root);
  const readGame = await gameReader();

  const doors = loadDoors(root, place);
  const noProbe = doors.length === 0;
  if (noProbe) for (const l of noProbeWarning(place)) console.log(l);
  const done = [];
  const refused = [];
  const entries = [];
  for (const row of rows) {
    const prefix = row.id.split(":")[0];
    const dossier = dossiers[prefix];
    const building = dossier?.buildings?.find((b) => b.id === row.building);
    const fp = building?.footprint ?? {};
    const marker = building ? { x: fp.cx ?? building.x, y: building.y, z: fp.cz ?? building.z } : null;
    if (!marker || ![marker.x, marker.y, marker.z].every(Number.isFinite)) {
      refused.push(`${row.id}: no footprint centre or ground height in the dossier`);
      continue;
    }
    // The entrance side first; a building whose entrance wall takes no sign (a porch, a doorway the whole width) tries its other sides.
    let plan = null;
    let e = null;
    // A wall spot is taken only when the sign (its final spot, a hair off the wall) is out of every door's swing and walk-up (#3886).
    const accept = (ent) => {
      const k = (ent.yaw * Math.PI) / 180;
      const at = [ent.coords[0] + Math.sin(k) * 0.1, ent.coords[1], ent.coords[2] + Math.cos(k) * 0.1];
      return !doorHit(signBox(at, ent.yaw), doors);
    };
    for (const turn of [0, 1, 3, 2]) {
      plan = await planDrop({ drop: { place: dossier.place.slug, building: row.building, turn }, slotId: "homes", dossier, root, shell, readGame, kitName: "house-sale", accept });
      e = plan?.ok ? plan.ents?.rowEnts?.[0] : null;
      if (e && plan.seat?.rows?.[0]?.wall) break;
      e = null;
    }
    if (!e) {
      refused.push(`${row.id}: the sign could not be seated on a wall${plan?.errors?.length ? ` (${plan.errors.join("; ")})` : ""}`);
      continue;
    }
    // Off the wall by a hair along the sign's facing, as a drop (the wall it was seated on is behind it).
    const a = (e.yaw * Math.PI) / 180;
    const coords = [r3(e.coords[0] + Math.sin(a) * 0.05), e.coords[1], r3(e.coords[2] + Math.cos(a) * 0.05)];
    entries.push({ place, row, marker, sign: { coords, yaw: e.yaw } });
    done.push(row);
    console.log(`home  ${row.id} ${row.houseId} ${TIERS[row.tier].label} $${TIERS[row.tier].price}: sign ${coords.join(" ")} yaw ${e.yaw}`);
  }
  for (const r of refused) console.log(`REFUSE  ${r}`);
  // Every purpose "a" row is a home or an outbuilding of one: the second kind is named here and in homes.json, never silently skipped.
  const leftOut = flags.only ? [] : outbuildingRows(purpose).map((r) => ({ id: r.id, type: r.type, partOf: r.partOf, reason: "outbuilding of the home it is part of; it shares that house's plot, sign and door pass" }));
  if (leftOut.length) console.log(`left out ${leftOut.length} outbuilding row(s), each part of a home above: ${leftOut.map((o) => `${o.id}->${o.partOf}`).join(" ")}`);

  const outRoot = resolve(root, flags["out-dir"] ?? ".");
  const layerFile = join(outRoot, LAYER_DIR, `Homes_${place}.layer`);
  const confName = `LF_Property_Homes_${camel(place)}.conf`;
  const confFile = join(outRoot, CONF_DIR, confName);
  const homesFile = join(outRoot, "docs", "everon", "places", place, "homes.json");
  const shown = (f) => relative(outRoot, f).replaceAll("\\", "/");
  if (flags.dry) {
    console.log(`SUMMARY town-homes dry ${place}: ${done.length} of ${rows.length} home(s); would write ${shown(layerFile)}, ${shown(confFile)}, ${shown(homesFile)}${noProbe ? "; WARN NO DOOR PROBE" : ""}`);
    return refused.length ? 1 : 0;
  }
  for (const f of [layerFile, confFile, homesFile]) mkdirSync(dirname(f), { recursive: true });
  writeFileSync(layerFile, entries.map(renderHome).join(""));
  // Stand each sign on the ground it really has (#6098): the layer is on disk, so the island's server can probe under every sign.
  let groundNote = "";
  if (entries.length && !flags["out-dir"] && !flags["no-ground"]) {
    const probe = ctxGround ?? probeSignGround;
    let ground = null;
    try {
      ground = await probe(entries.map((en) => [en.sign.coords[0], en.sign.coords[2], en.sign.coords[1]]),{ layerName: `Homes_${place}.layer`, aroundY: entries[0].sign.coords[1] });
    } catch (err) {
      console.log(`WARN  ground probe failed (${err.message}); the signs keep their seated height`);
    }
    let lowered = 0;
    let missing = 0;
    for (const en of entries) {
      const g = ground?.[pinKey(en.sign.coords[0], en.sign.coords[2])];
      if (!Number.isFinite(g)) {
        missing++;
        continue;
      }
      const y = settleSignY(en.sign.coords[1], g);
      if (y === en.sign.coords[1]) continue;
      console.log(`ground  ${en.row.id} sign y ${en.sign.coords[1]} -> ${y} (terrain ${g})`);
      en.sign.coords = [en.sign.coords[0], y, en.sign.coords[2]];
      lowered++;
    }
    writeFileSync(layerFile, entries.map(renderHome).join(""));
    // The probed ground is kept (tools/town/terrain/<place>-homes.json) so the selftest checks every committed sign against it offline.
    if (ground) writePins(root, place, "homes", ground, new Date().toISOString().slice(0, 10));
    groundNote = `; ground ${lowered} reset${missing ? `, ${missing} unprobed` : ""}`;
  }
  writeFileSync(confFile, renderOverlay(done));
  writeFileSync(`${confFile}.meta`, metaText(`${guid(`home-conf:${place}`)}Configs/Property/LF_Property_Everon1989/${confName}`));
  const homes = done.map((r) => ({ id: r.id, houseId: r.houseId, tier: r.tier, price: TIERS[r.tier].price }));
  writeFileSync(homesFile, `${JSON.stringify(leftOut.length ? { schema: 1, place, homes, leftOut } : { schema: 1, place, homes }, null, 1)}\n`);
  // The homes that are done lose their ForSaleSoon lock marker.
  const lockCode = locksMain([place], { root: outRoot });
  let ok = refused.length === 0 && lockCode === 0;
  const steps = [];
  if (!flags["no-audit"] && !flags["out-dir"]) {
    const cli = join(root, "tools", process.platform === "win32" ? "cli.cmd" : "cli");
    const layerName = `Homes_${place}.layer`;
    const r = spawnSync(cli, ["audit", "placement", "--strict", "--world", "MainWorld", "--layer", layerName, "--hard-layer", layerName], { cwd: root, encoding: "utf8", shell: process.platform === "win32", timeout: 600000 });
    steps.push(`audit ${r.status === 0 ? "ok" : "fail"}`);
    if (r.status !== 0) {
      console.log(String(r.stdout ?? "").split("\n").filter((l) => /FAIL|REFUSE|ERROR|SUMMARY/.test(l)).slice(0, 20).join("\n"));
      ok = false;
    }
  }
  console.log(`SUMMARY town-homes ${ok ? "ok" : "fail"} ${place}: ${done.length} of ${rows.length} home(s), ${shown(layerFile)}, ${shown(confFile)}${steps.length ? `; ${steps.join(", ")}` : "; audit skipped"}${groundNote}${noProbe ? "; WARN NO DOOR PROBE (signs not checked against doors)" : ""}`);
  if (noProbe) for (const l of noProbeWarning(place)) console.log(l);
  return ok ? 0 : 1;
}

if (process.argv[1] && resolve(process.argv[1]) === fileURLToPath(import.meta.url)) process.exit(await main(process.argv.slice(2), { root: ROOT }));
