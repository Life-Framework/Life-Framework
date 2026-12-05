#!/usr/bin/env node
// tools\cli audit placement: a ranked placement audit of every entity the DebugWorld layers place
// (docs/placement-audit.md). No game client and no session: it writes the entity list to the test
// profile, runs LF_Test_PlacementAuditTown alone on the dedicated test server (which loads the same
// DebugWorld the playtest mission does), and ranks what LF_PlacementAudit measured there.
//
//   audit placement [--top 40] [--area <name>] [--layer A.layer,B.layer] [--annex | --grid | --world MainWorld] [--from <out.txt>] [--out dir] [--strict]
//     --world MainWorld: the island (the pack's MainWorld_Layers, where `town fit` writes Place_<place>_<slot>.layer), measured on MainWorld at the town bar;
//     with --layer it audits only those layers, and an empty selection fails with the layer names instead of measuring something else.
//     --baseline (with --world MainWorld): judge against tools/place/island-baseline.json, a new finding fails (#3888); --baseline-shrink drops fixed rows.
//     --clutter (the playtest town only): also sweep the town circle for road clutter (LF_PlacementAudit.ClutterLines, the `road-clutter` rule): a prop standing on a road in the open, whoever owns it.
//   audit selftest
//
// red-proof: 2026-11-19, with isTerrainRelative (now the frame from tools/lib/height-frame.mjs) returning false the selftest printed "FAILED a SCR_DestructibleEntity at layer y 19.1 is flagged relative-y"; restored, OK.
// red-proof: 2026-11-14, the fixture layer's twin crate moved 1 m away printed "FAILED duplicate not named"; restored, OK.
// red-proof: 2026-11-15, with the bounds scan reading every "{GUID}path.et" again (loadout-slot clothing counted) the fixture check printed
//   "FAILED entity prefabs read from a layer: ...CombatBoots_US_01.et..." and exited 1; with layerEntityPrefabs it prints OK.
// red-proof: 2026-11-14, LIMITS.sharedOverlap set to 0.08 printed "place-audit selftest: FAILED cups on one counter"; restored, OK.
// In-game (LF_PlacementAudit.c): floating / sunk (a trace down from the bounds base), corners hanging
// off a surface edge, clips through walls and other surfaces, tilt, scale, reach, oriented boxes, doors.
// Here: overlaps between oriented boxes, props in a door's swing, props on a carriageway, absurd scale,
// the largest side against tools/place/expected-sizes.json, what is exempt (a hung sign, a sack laid down, a shelf's contents), the allowlist, and the ranking.
import { spawnSync } from "node:child_process";
import { existsSync, mkdirSync, readFileSync, readdirSync, rmSync, writeFileSync } from "node:fs";
import { dirname, join, resolve } from "node:path";
import { scratchDir } from "../tools/lib/scratch.mjs";
import { fileURLToPath } from "node:url";
import { loadWorld } from "./layers.mjs";
import { boundsGapVerdict, layerEntityPrefabs } from "../tools/lib/layer-prefabs.mjs";
import { judgeStrict } from "../tools/lib/town-findings.mjs";
import { annotateFrames, TERRAIN_FRAME_MAX_Y } from "../tools/lib/height-frame.mjs";
import { layerFile, townWorld, worldLayerDirs } from "../tools/lib/addons.mjs";
import { gridLayerDirs, gridWorldFor, ISLAND_WORLD, islandLayersDir } from "../tools/lib/worlds.mjs";
import { BUDGET, cellBudget, worldFindings } from "./place-budget.mjs";
import { actionProblems, laneFindings, LANE_WEIGHT, selftest as laneSelftest } from "./place-lanes.mjs";
import { floatingRows, runtimeKind, runtimeRows, selftest as runtimeSelftest, vehicleEntry } from "./place-runtime.mjs";

const ROOT = resolve(dirname(fileURLToPath(import.meta.url)), "..");
const LAYERS_DIR = join(ROOT, "addons", "LifeFramework", "Worlds", "DebugWorld", "DebugWorld_Layers");
const ALLOW_FILE = join(ROOT, "agent-box", "place-audit-allow.json");
const AREAS_FILE = join(ROOT, "agent-box", "areas.json");
const SIZES_FILE = join(ROOT, "tools", "place", "expected-sizes.json");
// The test server's $profile: (test-e2e.ps1 recreates it on every boot and copies LF_PLACE_AUDIT_IN in).
export const PROFILE_DIR = join(ROOT, "server", "profile", "test", "profile", "place-audit");
export const TOWN = { x: 220, z: 260, r: 320 }; // door query circle: the whole town and its outskirts
export const GRID_CIRCLE = { x: 66, z: 66, r: 80 }; // the same circle for GridWorld: the annex (x, z 20..112) and its fence

// --grid measures GridWorld at the grid bar (docs/architecture/world-zones.md, "Look bar: Low"): props still stand on
// the ground and are reachable, nothing else is judged (tilt, scale, overlaps, doors and the polish kinds are the town's).
export const GRID_BAR_KINDS = new Set(["floating", "sunk", "contact", "unreachable"]);

// The ranked rows cut to the grid bar: a row keeps only its bar problems and drops out when it has none.
export function gridBar(ranked) {
  return ranked
    .map((r) => ({ ...r, problems: r.problems.filter((p) => GRID_BAR_KINDS.has(p.kind)) }))
    .filter((r) => r.problems.length > 0);
}

// Thresholds (metres, degrees). The physical ones match LF_PlacementAudit (GAP, TILT, SCALE_MIN/MAX).
export const LIMITS = { gap: 0.15, tilt: 5, overlap: 0.08, sharedOverlap: 0.02, door: 0.1, doorClear: 1.0, doorWalk: 3, walk: 1.5, signWalk: 3, scaleMin: 0.5, scaleMax: 2, oddLow: 0.75, oddHigh: 1.6, roadMargin: 0.3, roadMaxWidth: 15, contact: 0.01, contactHeight: 1.5 };

// Layers that hold no props: world settings, managers, factions, the roads themselves (checked as paths).
const SKIP_LAYERS = new Set(["default.layer", "Gamemode.layer", "Factions.layer", "Village_Roads.layer", "Roadmap.layer"]);

// Kinds, from the name and prefab path.
export const RX = {
  vegetation: /Vegetation\/|\/Tree|\bTree\b|Bush|Grass|Shrub/i,
  vehicle: /Prefabs\/Vehicles\/|_Car\b|_Van\b|Van$|Truck|UAZ|S105|S1203|Ural|LF_Vehicle/i,
  building: /Structures\/(Houses|Industrial|Commercial|Cultural|Military|Agriculture|Services|Civilian|Infrastructure\/(?!Lamps))|Building|House|Barn|Garage_|Shed|Office|Church|Station_|Hangar|Wall|Fence|Gate|Ramp/i,
  mounted: /Sign|Board|Poster|Notice|Plaque|(^|[^a-z])Map|Clock|WallLamp|Lamp_?Wall|Picture|Painting|Flag|Banner|Payphone_?Wall|Mirror/i,
  laidDown: /Bag|Sack|Log|Plank|Tire|Tyre|Wheel|Body|Corpse|Lying|Fallen|Rubble|Debris|Pipe|Lumber|Board_|Ladder|Stretcher|Tarp/i,
  holder: /Shelf|Shelves|Rack|Stand|Display|Pallet|Table|Desk|Counter|Workbench|Trailer|Cart|Locker|Cabinet|Crate|Box|Basket|Bucket|Barrel|TradeContainer|Container/i,
  roadFurniture: /Cone|Barrier|Bollard|Speed|Manhole|Drain|Puddle|Decal|Crossing|Marking|Spawn|Trigger|Zone|Area|Point/i,
  // Ground plates and road surfaces: things stand on them, and their edges sit in the ground by design.
  surface: /(^|[^a-z])(Pave|Slab|Concrete|Asphalt|Decal|Tarmac)|RoadEntity|RoadGenerator|SplineShape/i,
  // Rock outcrops overlap each other, wall and fence runs overlap at their joints: that is how they are built.
  chain: /Cliff|Rock|Stone|Boulder|Wall|Fence|Hedge/i,
};
const kindText = (e) => `${e.name || ""} ${e.prefab || ""} ${e.found || ""}`;
export const isKind = (e, k) => RX[k].test(kindText(e));

// --------------------------------------------------------------------- pure geometry

const dot = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
const sub = (a, b) => [a[0] - b[0], a[1] - b[1], a[2] - b[2]];
const cross = (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]];
const vlen = (a) => Math.hypot(a[0], a[1], a[2]);
const r2 = (n) => Math.round(n * 100) / 100;

// Oriented boxes { c, h: [hx, hy, hz], a: [ax0, ax1, ax2] } (unit axes). Penetration depth: the smallest
// overlap over the 15 separating axes, or a negative number (the gap) when they are apart.
export function obbPenetration(A, B) {
  const axes = [...A.a, ...B.a];
  for (const p of A.a) for (const q of B.a) {
    const c = cross(p, q);
    const l = vlen(c);
    if (l > 1e-4) axes.push([c[0] / l, c[1] / l, c[2] / l]);
  }
  const d = sub(B.c, A.c);
  let best = Infinity;
  for (const L of axes) {
    const ra = A.h[0] * Math.abs(dot(A.a[0], L)) + A.h[1] * Math.abs(dot(A.a[1], L)) + A.h[2] * Math.abs(dot(A.a[2], L));
    const rb = B.h[0] * Math.abs(dot(B.a[0], L)) + B.h[1] * Math.abs(dot(B.a[1], L)) + B.h[2] * Math.abs(dot(B.a[2], L));
    const o = ra + rb - Math.abs(dot(d, L));
    if (o < best) best = o;
    if (best < 0) return best;
  }
  return best;
}

// World AABB of an oriented box.
export function obbAabb(B) {
  const ext = [0, 1, 2].map((i) => B.h[0] * Math.abs(B.a[0][i]) + B.h[1] * Math.abs(B.a[1][i]) + B.h[2] * Math.abs(B.a[2][i]));
  return { min: B.c.map((v, i) => v - ext[i]), max: B.c.map((v, i) => v + ext[i]) };
}

// Fraction of box S's AABB volume inside box H's AABB (a shelf's contents sit inside the shelf's box).
export function insideFraction(S, H) {
  const s = obbAabb(S);
  const h = obbAabb(H);
  let inter = 1;
  let vol = 1;
  for (let i = 0; i < 3; i++) {
    inter *= Math.max(0, Math.min(s.max[i], h.max[i]) - Math.max(s.min[i], h.min[i]));
    vol *= Math.max(1e-6, s.max[i] - s.min[i]);
  }
  return inter / vol;
}

// A door's clearance: the leaf's box with its thin horizontal side pushed out doorClear metres both ways.
export function doorZone(D, clear = LIMITS.doorClear) {
  const horiz = [0, 1, 2].filter((i) => Math.abs(D.a[i][1]) < 0.7);
  const up = [0, 1, 2].find((i) => !horiz.includes(i)) ?? 1;
  if (horiz.length < 2) return null;
  const thin = D.h[horiz[0]] <= D.h[horiz[1]] ? horiz[0] : horiz[1];
  const h = [...D.h];
  h[thin] = Math.max(h[thin], clear);
  h[up] = Math.min(h[up], 1.1);
  return { c: D.c, h, a: D.a };
}

// Distance in the ground plane from (x, z) to a polyline.
export function polylineDistance(x, z, pts) {
  let best = Infinity;
  for (let i = 0; i + 1 < pts.length; i++) {
    const [ax, az] = pts[i];
    const [bx, bz] = pts[i + 1];
    const dx = bx - ax;
    const dz = bz - az;
    const l2 = dx * dx + dz * dz || 1e-9;
    const t = Math.max(0, Math.min(1, ((x - ax) * dx + (z - az) * dz) / l2));
    best = Math.min(best, Math.hypot(x - (ax + t * dx), z - (az + t * dz)));
  }
  return best;
}

// Roads from Village_Roads.layer: each top-level spline's points and its road width.
export function parseRoads(text) {
  const roads = [];
  let cur = null;
  let depth = 0;
  let inPoints = false;
  let pointsDone = false;
  for (const raw of text.split(/\r?\n/)) {
    const line = raw.trim();
    const top = /^SplineShapeEntity\s+(\S+)\s*\{$/.exec(line);
    if (top && depth === 0) {
      cur = { name: top[1], origin: [0, 0, 0], pts: [], width: 0 };
      roads.push(cur);
      inPoints = false;
      pointsDone = false;
    }
    if (cur && depth === 1) {
      const c = /^coords\s+(\S+)\s+(\S+)\s+(\S+)$/.exec(line);
      if (c) cur.origin = [Number(c[1]), Number(c[2]), Number(c[3])];
      if (line === "Points {" && !pointsDone) inPoints = true;
    }
    if (cur && inPoints) {
      const p = /^Position\s+(\S+)\s+(\S+)\s+(\S+)$/.exec(line);
      if (p) cur.pts.push([cur.origin[0] + Number(p[1]), cur.origin[2] + Number(p[3])]);
    }
    const w = /^Width\s+(\S+)$/.exec(line);
    if (cur && w && !cur.width) cur.width = Number(w[1]);
    depth += (line.match(/\{/g) || []).length - (line.match(/\}/g) || []).length;
    if (inPoints && depth === 1) {
      inPoints = false;
      pointsDone = true;
    }
    if (depth === 0) cur = cur && line === "}" ? null : cur;
  }
  return roads.filter((r) => r.pts.length >= 2 && r.width > 0);
}

// ---------------------------------------------------------------------- measurements

const triple = (s) => String(s ?? "").split(",").map(Number);

export function parseKv(text) {
  const out = {};
  for (const part of String(text ?? "").split(" ")) {
    const i = part.indexOf("=");
    if (i > 0) out[part.slice(0, i)] = part.slice(i + 1);
  }
  return out;
}

// One out.txt row -> numbers. "<index> missing=1" -> { missing: true }.
export function parseRow(rest) {
  const kv = parseKv(rest);
  // `near` (m) and `nearname`: the closest entity of the row's prefab within 40 m, -1 when none (LF_PlacementAudit.NearestOfPrefab).
  // `at` (x,y,z) and `surfy`: the entity of that NAME exists but stands there, not at the layer position (LF_PlacementAudit.StandsAt).
  if (kv.missing) return { missing: true, near: kv.near === undefined ? null : Number(kv.near), nearName: kv.nearname ?? null, at: kv.at ? triple(kv.at) : null, surfy: kv.surfy === undefined ? null : Number(kv.surfy) };
  return {
    // The row's class said "rel" but the entity was found at the layer's y as written (a bench, bin or flowerpot of that class).
    absolute: kv.absolute === "1",
    gap: Number(kv.gap),
    // LF_PlaceSnap's contact gap: the mesh bottom minus the highest support under a 3x3 footprint, proxy boxes ignored. null: no support found ("cgap=none").
    cgap: kv.cgap === undefined || kv.cgap === "none" || !Number.isFinite(Number(kv.cgap)) ? null : Number(kv.cgap),
    cspread: kv.cspread === undefined ? null : Number(kv.cspread),
    chits: kv.chits ?? null,
    pgap: Number(kv.pgap),
    tilt: Number(kv.tilt),
    walk: Number(kv.walk),
    scale: Number(kv.scale),
    on: kv.on,
    over: Number(kv.over),
    drop: Number(kv.drop),
    backed: kv.backed === "1",
    point: kv.point === "1",
    character: kv.char === "1",
    clip: kv.clip && kv.clip !== "none" ? kv.clip.split(";") : [],
    flags: kv.flags && kv.flags !== "none" ? kv.flags.split(",") : [],
    found: kv.found,
    bmin: triple(kv.bmin),
    bmax: triple(kv.bmax),
    box: { c: triple(kv.c), h: triple(kv.h), a: [triple(kv.a0), triple(kv.a1), triple(kv.a2)] },
  };
}

export function parseDoor(rest) {
  const kv = parseKv(rest);
  return { name: kv.name, root: kv.root, rp: triple(kv.rp), box: { c: triple(kv.c), h: triple(kv.h), a: [triple(kv.a0), triple(kv.a1), triple(kv.a2)] } };
}

const volume = (m) => 8 * m.box.h[0] * m.box.h[1] * m.box.h[2];
const label = (e) => e.name || (e.prefab ? e.prefab.split("/").pop().replace(/\.et$/, "") : "unnamed");

// ----------------------------------------------------------------------------- checks

// Severity points per problem kind; the rank sums them and weights interactables and named areas.
// The clip names LF_PlacementAudit.ClipsWall calls a wall (keep in step with it).
export const WALL_CLIP = /Wall|Building|House|Shop|Office|Barn|Church|Garage|Shed|Warehouse/;
export const WEIGHT = { displaced: 8, floating: 10, contact: 8, sunk: 7, overhang: 6, clips: 6, overlaps: 5, "blocks-door": 7, "door-path": 4, "in-road": 5, scaled: 6, "odd-scale": 2, size: 6, tilted: 2, unreachable: 6, "relative-y": 6, "through-wall": 7, missing: 8, ...LANE_WEIGHT };

// Expected sizes (tools/place/expected-sizes.json): the first entry whose regex matches the prefab file name
// (or, for a bare mesh entity, the mesh file name) gives the sane range for the largest side, in metres, in
// world space (the measured box has scale applied). An entity no entry matches is not checked.
let sizesCache = null;
export function loadSizes(file = SIZES_FILE) {
  if (file === SIZES_FILE && sizesCache) return sizesCache;
  let list = [];
  try {
    list = (JSON.parse(readFileSync(file, "utf8")).sizes ?? []).map((s) => ({ ...s, rx: new RegExp(s.match, "i") }));
  } catch (e) {
    console.log(`audit placement: no size table (${e.message})`);
  }
  if (file === SIZES_FILE) sizesCache = list;
  return list;
}

export function sizeEntry(sizes, e) {
  const text = (e.prefab || e.mesh || "").split("/").pop().replace(/.(et|xob)$/, "");
  return sizes.find((s) => s.rx.test(text)) ?? null;
}

// One problem when the largest side is outside the entry's range; null when covered and sane or not covered.
export function sizeProblem(e, m, sizes) {
  const s = sizeEntry(sizes, e);
  if (!s) return { covered: false, problem: null };
  const side = 2 * Math.max(...m.box.h);
  if (side >= s.min && side <= s.max) return { covered: true, problem: null };
  const amount = side > s.max ? side / s.max - 1 : s.min / side - 1;
  return { covered: true, problem: { kind: "size", amount, text: `size ${r2(side)} m outside ${s.min}-${s.max} m for ${s.id} (${s.why})` } };
}

// Judged by contact (#2953): a small prop (under LIMITS.contactHeight) that must rest on furniture or the ground, whose
// LF_PlaceSnap contact gap was measured. Exempt: vehicles (their bounds include the wheels and the suspension travel,
// cgap 10 to 28 cm on level ground), vegetation, hung kinds, things laid down on purpose (sacks, logs, tilted props),
// buildings and ground surfaces, rock chains, road furniture and markings, characters. Everything else keeps the 15 cm
// bar of the bounds trace (floating / sunk).
export function contactJudged(e, m) {
  if (m.cgap === null || m.cgap === undefined || !Number.isFinite(m.cgap) || m.character || m.point) return false;
  if (2 * m.box.h[1] >= LIMITS.contactHeight || volume(m) > 40) return false;
  if (m.tilt > LIMITS.tilt) return false;
  const mounted = m.backed && (isKind(e, "mounted") || (m.gap > 0.5 && Math.min(m.box.h[0], m.box.h[2]) < 0.15));
  if (mounted) return false;
  return !["vehicle", "vegetation", "mounted", "laidDown", "building", "surface", "chain", "roadFurniture"].some((k) => isKind(e, k));
}

// A contact-judged prop whose LF_PlaceSnap contact reads level and complete: every point of the 3x3 footprint hit one surface
// (chits n/n, spread under 2 cm) within the 1 cm contact bar. The four-corner trace cannot overrule that: a gondola's solid
// volume swallows a trace that starts inside it, and a goods copy over a same-sized copy on the board below then reads
// "hang off the edge of LF_DriedMeat (drop 0.44 m)" for twelve copies that all rest on their boards (#3888 baseline).
export function restsOnLevelSupport(e, m) {
  if (!contactJudged(e, m) || Math.abs(m.cgap) > LIMITS.contact || !(m.cspread <= 0.02)) return false;
  const hits = /^(\d+)\/(\d+)$/.exec(m.chits ?? "");
  return !!hits && Number(hits[1]) === Number(hits[2]) && Number(hits[2]) > 0;
}

// Problems for one measured entity, before pairs (overlaps, doors, roads) are added.
export function singleProblems(e, m) {
  const out = [];
  if (m.missing || m.point) return out;
  const veg = isKind(e, "vegetation");
  // A row whose prefab flags carry RELATIVE_Y reads its y from the terrain (tools/lib/height-frame.mjs): a world height in it stands that high in the air.
  if (e.frame === "terrain" && !m.absolute && Math.abs(e.y) > TERRAIN_FRAME_MAX_Y) out.push({ kind: "relative-y", amount: Math.abs(e.y) / 10, text: `its prefab flags carry RELATIVE_Y, so layer y ${r2(e.y)} counts from the terrain and it stands ${r2(e.y)} m up (write the height over the ground: tools/lib/height-frame.mjs layerY)` });
  // Hung on something: a sign, board or poster with a wall (or another entity) at its back, or any thin thing
  // more than 0.5 m up against one. A pole sign or a board on legs has nothing behind it and must stand.
  const mounted = m.backed && (isKind(e, "mounted") || (m.gap > 0.5 && Math.min(m.box.h[0], m.box.h[2]) < 0.15));
  const building = isKind(e, "building") || volume(m) > 40;
  const vehicle = isKind(e, "vehicle");
  // A contact-judged prop is held to 1 cm either way by the measured contact (the single trace under the bounds centre read
  // 3 to 23 cm for juice standing on its board, and 9.5 cm sunk for a till that is); the 15 cm bar stays for the rest.
  if (contactJudged(e, m)) {
    if (Math.abs(m.cgap) > LIMITS.contact) {
      const cm = (Math.abs(m.cgap) * 100).toFixed(1);
      out.push({ kind: "contact", amount: Math.abs(m.cgap), text: `${m.cgap > 0 ? "hovers" : "sunk"} ${cm} cm ${m.cgap > 0 ? "over" : "into"} its support (contact gap under a 3x3 footprint; surface ${m.on}${m.cspread > 0.02 ? `, support varies ${r2(m.cspread)} m under it` : ""})` });
    }
  } else {
    if (!mounted && m.gap > LIMITS.gap) out.push({ kind: "floating", amount: m.gap, text: `floating ${r2(m.gap)} m above ${m.on}` });
    const sunk = -Math.max(m.gap, m.pgap); // both the bounds bottom and the pivot under the floor (LF_PlacementAudit.Flags)
    if (!mounted && !vehicle && sunk > (building ? 0.5 : LIMITS.gap)) out.push({ kind: "sunk", amount: sunk, text: `sunk ${r2(sunk)} m into ${m.on}` });
  }
  if (!mounted && m.over > 0 && (m.gap <= LIMITS.gap || contactJudged(e, m)) && m.on !== "terrain" && !restsOnLevelSupport(e, m)) out.push({ kind: "overhang", amount: m.over / 4, text: `${m.over}/4 corners hang off the edge of ${m.on} (drop ${r2(m.drop)} m)` });
  if (m.tilt > LIMITS.tilt && !isKind(e, "laidDown") && !veg) out.push({ kind: "tilted", amount: m.tilt / 45, text: `tilted ${Math.round(m.tilt)} deg` });
  if (m.scale < LIMITS.scaleMin || m.scale > LIMITS.scaleMax) out.push({ kind: "scaled", amount: 1, text: `scale ${r2(m.scale)}` });
  else if (!/^Sign_/.test(e.name || "") && (m.scale < LIMITS.oddLow || m.scale > LIMITS.oddHigh)) out.push({ kind: "odd-scale", amount: 1, text: `scale ${r2(m.scale)}` });
  // A building's walls meet roads, fences and its neighbours by design; a prop in a building is reported from the prop.
  const clips = building || isKind(e, "surface") ? [] : m.clip.filter((c) => !(mounted && RX.building.test(c)) && !RX.surface.test(c) && c !== "unnamed" && !(vehicle && c === "GenericEntity") && !(isKind(e, "chain") && RX.chain.test(c)));
  // A prop pushed through a building or a wall (LF_PlacementAudit.ClipsWall) is its own finding: the wardrobe half through an interior wall.
  const walls = clips.filter((c) => WALL_CLIP.test(c));
  const others = clips.filter((c) => !WALL_CLIP.test(c));
  if (walls.length && !veg) out.push({ kind: "through-wall", amount: walls.length, text: `stands through ${walls.join(", ")}` });
  if (others.length && !veg) out.push({ kind: "clips", amount: others.length, text: `clips ${others.join(", ")}` });
  if (e.actions?.length && m.walk >= 0) {
    const lim = /^Sign_/.test(e.name || "") ? LIMITS.signWalk : LIMITS.walk;
    if (m.walk > lim) out.push({ kind: "unreachable", amount: 1, text: m.walk >= 99 ? "unreachable (no standing spot within 3 m of its edge)" : `reach ${r2(m.walk)} m from its edge to standing room` });
  }
  return out;
}

// Both rest (within the float tolerance) on the same named prop, not the ground.
function sharedSurface(a, b) {
  return !!a.on && a.on === b.on && a.on !== "terrain" && a.on !== "none" && Math.abs(a.gap) <= LIMITS.gap && Math.abs(b.gap) <= LIMITS.gap;
}

// Pairs: oriented boxes that interpenetrate beyond LIMITS.overlap. Skips vegetation (canopies have no
// collision), buildings (the ray clip check sees their walls), a layer parent and its child, and an item
// that sits inside an open holder (a shelf, a stand, a table group).
export function overlapProblems(list) {
  const cand = list.filter(({ e, m }) => !m.missing && !m.point && !isKind(e, "vegetation") && !isKind(e, "building") && !isKind(e, "surface") && volume(m) <= 40 && volume(m) > 1e-4);
  const out = new Map();
  // The old loop ran a regex over a freshly built string for both props of every pair and a 15-axis box test for
  // every pair within 12 m: in the dense grid world (2774 props, analysed six times) that was 8 s per run and most
  // of the place-tool selftest. Per-prop facts are computed once, the cheap rejects come first, and a pair whose
  // world AABBs are apart (so the oriented boxes cannot interpenetrate: the depth would be negative, under every
  // limit) never reaches obbPenetration. Pairs are still visited in list order, so the output is unchanged.
  const n = cand.length;
  const chain = cand.map(({ e }) => isKind(e, "chain"));
  const holder = cand.map(({ e }) => isKind(e, "holder"));
  const labels = cand.map(({ e }) => label(e));
  const vol = cand.map(({ m }) => volume(m));
  const bx = new Float64Array(n);
  const bz = new Float64Array(n);
  const lo = new Float64Array(n * 3);
  const hi = new Float64Array(n * 3);
  cand.forEach(({ m }, i) => {
    const w = obbAabb(m.box);
    bx[i] = m.box.c[0];
    bz[i] = m.box.c[2];
    for (let k = 0; k < 3; k++) {
      lo[i * 3 + k] = w.min[k];
      hi[i * 3 + k] = w.max[k];
    }
  });
  const EPS = 1e-3;
  for (let i = 0; i < n; i++) {
    for (let j = i + 1; j < n; j++) {
      if (Math.abs(bx[i] - bx[j]) > 12 || Math.abs(bz[i] - bz[j]) > 12) continue;
      if (lo[i * 3] > hi[j * 3] + EPS || lo[j * 3] > hi[i * 3] + EPS || lo[i * 3 + 1] > hi[j * 3 + 1] + EPS || lo[j * 3 + 1] > hi[i * 3 + 1] + EPS || lo[i * 3 + 2] > hi[j * 3 + 2] + EPS || lo[j * 3 + 2] > hi[i * 3 + 2] + EPS) continue;
      const A = cand[i];
      const B = cand[j];
      if (A.e.parent && (A.e.parent === B.e.name || A.e.parent === B.e.parent)) continue;
      if (B.e.parent && B.e.parent === A.e.name) continue;
      if (chain[i] && chain[j]) continue;
      const depth = obbPenetration(A.m.box, B.m.box);
      // Two props standing on the same table or counter are neighbours, not one inside the other: any
      // push-through counts (a till and a bottle on one counter overlapped by 0.05 m and passed the 0.08 m limit).
      const sameSurface = sharedSurface(A.m, B.m);
      if (depth <= (sameSurface ? LIMITS.sharedOverlap : LIMITS.overlap)) continue;
      const aSmall = vol[i] <= vol[j];
      const si = aSmall ? i : j;
      const bi = aSmall ? j : i;
      const small = cand[si];
      const big = cand[bi];
      // Contents: something much smaller sitting inside a shelf, a stand, a crate (apples in the press crate).
      if (!sameSurface && holder[bi] && vol[si] < vol[bi] * 0.5 && insideFraction(small.m.box, big.m.box) > 0.6) continue;
      // Resting on it: the surface found under the small one is the big one (a jerrycan on a workbench whose
      // back panel rises above the top), or the small one's bottom is at the big one's top.
      if (small.m.gap <= LIMITS.gap && small.m.gap >= -LIMITS.gap && (small.m.on === big.m.found || small.m.on === labels[bi])) continue;
      // Resting on top: the small one's bottom is at the big one's top.
      if (lo[si * 3 + 1] >= hi[bi * 3 + 1] - LIMITS.overlap * 1.5) continue;
      const amount = Math.min(depth, 1);
      const deep = r2(depth);
      for (const [x, y] of [[i, j], [j, i]]) {
        const key = cand[x].idx;
        let rows = out.get(key);
        if (!rows) out.set(key, (rows = []));
        rows.push({ kind: "overlaps", amount, text: `overlaps ${labels[y]} by ${deep} m` });
      }
    }
  }
  return out;
}

// Doors: anything (but the door's own building, and a hung sign) inside a door leaf's clearance zone.
export function doorProblems(list, doors) {
  const out = new Map();
  // Ground-level leaves only for the walk-up (a first-floor balcony door has no path to it).
  const zones = doors.map((d) => ({ d, swing: doorZone(d.box), walk: doorZone(d.box, LIMITS.doorWalk), ground: d.box.c[1] - d.box.h[1] < 1.2 })).filter((x) => x.swing);
  // The building each door belongs to (its layer entity), so furniture inside it is not on the street path.
  const buildingOf = (d) => list.find(({ e, m }) => !m.missing && (m.found === d.root || label(e) === d.root) && Math.hypot(e.x - d.rp[0], e.z - d.rp[2]) < 1.5);
  const inside = (b, p) => b && p[0] > b.m.bmin[0] && p[0] < b.m.bmax[0] && p[2] > b.m.bmin[2] && p[2] < b.m.bmax[2];
  for (const { idx, e, m } of list) {
    // Walls and fences frame a door; a sign hung above it is above the zone.
    if (m.missing || m.point || isKind(e, "chain")) continue;
    // A whole building next door is a wall, not a prop in the way; a low thing (a kerb, a mat) is stepped over.
    if (volume(m) > 40 || m.box.h[1] < 0.25) continue;
    let hit = null;
    for (const { d, swing, walk, ground } of zones) {
      if (Math.abs(swing.c[0] - m.box.c[0]) > 15 || Math.abs(swing.c[2] - m.box.c[2]) > 15) continue;
      const own = (m.found === d.root || label(e) === d.root) && Math.hypot(e.x - d.rp[0], e.z - d.rp[2]) < 1.5;
      if (own) continue;
      const depth = obbPenetration(swing, m.box);
      if (depth > LIMITS.door) {
        hit = { kind: "blocks-door", amount: 1, text: `in the swing of a door of ${d.root} (${r2(depth)} m in)` };
        break;
      }
      if (!hit && ground && obbPenetration(walk, m.box) > LIMITS.door && !inside(buildingOf(d), m.box.c))
        hit = { kind: "door-path", amount: 0.5, text: `stands in the walk-up to a door of ${d.root} (within ${LIMITS.doorWalk} m in front of it)` };
    }
    if (hit) out.set(idx, [hit]);
  }
  return out;
}

// Carriageways (roads narrower than LIMITS.roadMaxWidth; the square is a plaza): a prop whose centre
// stands on the driving surface. Vehicles, markings and road furniture are exempt.
export function roadProblems(list, roads) {
  const out = new Map();
  // The market street, the square and the fuel apron are walked, not driven: stalls and people stand there.
  const narrow = roads.filter((r) => r.width < LIMITS.roadMaxWidth && !/Market|Square|Apron|Plaza|Yard/i.test(r.name));
  for (const { idx, e, m } of list) {
    if (m.missing || m.point || isKind(e, "vehicle") || isKind(e, "roadFurniture") || isKind(e, "building")) continue;
    if (m.box.h[1] < 0.05) continue;
    for (const r of narrow) {
      const d = polylineDistance(m.box.c[0], m.box.c[2], r.pts);
      if (d < r.width / 2 - LIMITS.roadMargin) {
        if (!out.has(idx)) out.set(idx, []);
        out.get(idx).push({ kind: "in-road", amount: 1, text: `stands on ${r.name} (${r2(d)} m from its centre line, road ${r.width} m wide)` });
        break;
      }
    }
  }
  return out;
}

// Allowlist: [{ "match": "<regex on name or prefab>", "kind": "<problem kind>", "why": "..." }].
export function allowed(allow, e, p) {
  return allow.some((a) => (!a.kind || a.kind === p.kind) && new RegExp(a.match).test(`${e.name || ""} ${e.prefab || ""}`) && (!a.layer || a.layer === e.layer));
}

export function areaOf(areas, e) {
  let best = null;
  for (const a of areas) {
    const d = Math.hypot(e.x - a.x, e.z - a.z);
    if (d <= a.radius && (!best || d < best.d)) best = { name: a.name, d };
  }
  return best ? best.name : "";
}

// Rank: the sum of weight x (1 + amount) per problem, x1.5 for an interactable, x1.3 inside a named area.
export function rank(rows) {
  for (const r of rows) {
    let s = 0;
    for (const p of r.problems) s += (WEIGHT[p.kind] ?? 1) * (1 + Math.min(p.amount ?? 0, 2));
    if (r.actions?.length) s *= 1.5;
    if (r.area) s *= 1.3;
    r.score = Math.round(s * 10) / 10;
  }
  return rows.filter((r) => r.problems.length).sort((a, b) => b.score - a.score || a.layer.localeCompare(b.layer));
}

// A prefab whose root is a meshless BuildingFurniture_base group: the engine flattens it at load (see analyse). Read from the addon
// that holds the file; vanilla prefabs are never groups of this kind.
const groupCache = new Map();
export function isFlattenedGroup(prefab, root = ROOT) {
  if (!prefab) return false;
  if (!groupCache.has(prefab)) {
    let hit = false;
    for (const addon of ["LifeFramework", "LF_Everon1989"]) {
      const file = join(root, "addons", addon, prefab);
      if (!existsSync(file)) continue;
      const first = readFileSync(file, "utf8").split("\n", 1)[0];
      hit = first.includes('Prefabs/Structures/Core/BuildingFurniture_base.et"');
      break;
    }
    groupCache.set(prefab, hit);
  }
  return groupCache.get(prefab);
}

// A layer row whose entity is not at its position: a finding, with how far the nearest entity of its prefab stands (the fuel pumps, a furniture
// prefab that never spawned). `near` -1: none within 40 m, it never spawned.
export function missingRow(e, m) {
  // The entity of that name exists but not at its layer position: the engine stood it at terrain + the layer's y (a lamp, net fence or pump whose
  // prefab counts height from the ground, #3566), or the row's own y is wrong. Say where it really is.
  if (m.at && m.at.every(Number.isFinite)) {
    const rel = m.surfy === null || m.surfy === undefined ? "" : `; terrain there is ${r2(m.surfy)}, so it stands ${r2(m.at[1] - m.surfy)} m over the ground${Math.abs(m.at[1] - (m.surfy + e.y)) < 0.5 ? " (the layer's y counted from the terrain)" : ""}`;
    const off = m.at[1] - e.y;
    return { name: label(e), layer: e.layer, x: e.x, y: e.y, z: e.z, actions: e.actions, area: null, problems: [{ kind: "displaced", amount: Math.min(Math.abs(off) / 5, 2), text: `stands at y ${r2(m.at[1])} where its layer says y ${r2(e.y)}${rel}` }], allowed: [] };
  }
  const where = m.near === null || m.near === undefined ? "" : m.near < 0 ? "; no entity of its prefab within 40 m (it never spawned)" : `; the nearest ${m.nearName || "entity"} of its prefab stands ${r2(m.near)} m away`;
  return { name: label(e), layer: e.layer, x: e.x, y: e.y, z: e.z, actions: e.actions, area: null, problems: [{ kind: "missing", amount: m.near > 0 ? Math.min(m.near / 5, 2) : 1, text: `not in the world at its layer position${where}` }], allowed: [] };
}

// The allowlist for the rows the sweep and the lane tests write (a base-map cone, a vanilla building's baked-in child): their
// name plus the finding's text, the way a room is matched (place-lanes.mjs); a row left with no problem is dropped.
export function allowSweepRows(rows, allow) {
  if (!allow.length) return rows;
  const out = [];
  for (const r of rows) {
    if (!/^\((runtime|prefab child)/.test(r.layer ?? "")) {
      out.push(r);
      continue;
    }
    const kept = r.problems.filter((p) => !allow.some((a) => (!a.kind || a.kind === p.kind) && new RegExp(a.match).test(`${r.name} ${p.text}`) && (!a.layer || a.layer === r.layer)));
    if (kept.length) out.push({ ...r, problems: kept });
  }
  return out;
}

export function analyse(records, outText, { allow = [], areas = [], roads = [], sizes = loadSizes() } = {}) {
  const list = [];
  const doors = [];
  for (const raw of outText.split(/\r?\n/)) {
    const line = raw.trim();
    if (!line) continue;
    if (line.startsWith("door ")) {
      doors.push(parseDoor(line.slice(5)));
      continue;
    }
    const sp = line.indexOf(" ");
    // What a spawner put out (place-runtime.mjs): a car or vehicle is measured like a placed prop; lights, characters and loose props are judged there.
    if (runtimeKind(line)) {
      const v = vehicleEntry(line, records);
      if (v) {
        const m = parseRow(v.rest);
        if (!m.missing) list.push({ idx: `rt:${list.length}`, e: { ...v.e, x: m.box.c[0], y: m.box.c[1], z: m.box.c[2], found: m.found }, m });
      }
      continue;
    }
    if (line.startsWith("shelf ")) {
      // A display copy a store spawned at load (no layer entry): measured like a placed prop.
      const sp2 = line.indexOf(" ", 6);
      const tag = line.slice(6, sp2);
      const m = parseRow(line.slice(sp2 + 1));
      if (m.missing) continue;
      list.push({ idx: `shelf:${tag}`, e: { name: `Stock_${tag.replace(/[/@]/g, "_")}`, prefab: tag.split("/")[1].split("@")[0], layer: "(store stock)", x: m.box.c[0], y: m.box.c[1], z: m.box.c[2], actions: [], found: m.found }, m });
      continue;
    }
    const idx = Number(line.slice(0, sp));
    const e = records[idx];
    if (!e) continue;
    const m = parseRow(line.slice(sp + 1));
    if (m.found) e.found = m.found;
    list.push({ idx, e, m });
  }
  const pairs = [overlapProblems(list), doorProblems(list, doors), roadProblems(list, roads), actionProblems(list)];
  const rows = [];
  const missing = [];
  const missingRows = [];
  let covered = 0;
  let groups = 0;
  let displaced = 0;
  let seated = 0;
  for (const { idx, e, m } of list) {
    if (m.missing) {
      // A meshless group prefab (the *_furniture_01 sets: BuildingFurniture_base) is flattened when the world loads: its children stand at
      // the top level with no prefab or name and the parent is no entity, so nothing of that name or prefab can be found. The furniture
      // is there (the cabinets stand at the offsets the prefab gives); it is not a missing row.
      if (!m.at && m.near !== null && m.near < 0 && isFlattenedGroup(e.prefab)) { groups++; continue; }
      // A row seated terrain-relative on purpose (layer y 0 to 2, the entity at terrain + y: an orchard tree, `town fit`'s y about 0) stands where it was meant to.
      if (m.at && m.surfy !== null && Math.abs(e.y) <= TERRAIN_FRAME_MAX_Y && Math.abs(m.at[1] - (m.surfy + e.y)) < 0.5) { seated++; continue; }
      // A row the allowlist names for this kind (a bird flock the engine moves, #4479) is not a finding.
      if (allowed(allow, e, { kind: m.at ? "displaced" : "missing" })) { seated++; continue; }
      if (m.at) displaced++;
      missing.push({ ...e, near: m.near, nearName: m.nearName, at: m.at });
      missingRows.push(missingRow(e, m));
      continue;
    }
    let problems = singleProblems(e, m);
    if (!m.point) {
      const sz = sizeProblem(e, m, sizes);
      if (sz.covered) covered++;
      if (sz.problem) problems.push(sz.problem);
    }
    for (const p of pairs) problems.push(...(p.get(idx) ?? []));
    const suppressed = problems.filter((p) => allowed(allow, e, p));
    problems = problems.filter((p) => !allowed(allow, e, p));
    rows.push({ name: label(e), layer: e.layer, x: e.x, y: e.y, z: e.z, actions: e.actions, area: areaOf(areas, e), problems, allowed: suppressed.map((p) => p.kind) });
  }
  const runtime = allowSweepRows(runtimeRows(outText, records), allow);
  // Shop walk lanes, action reach, room crowding and furniture baked into a building prefab (place-lanes.mjs, card #3883).
  const lanes = allowSweepRows(laneFindings(list, doors, outText, { allow, propRows: rows }), allow);
  const ranked = [...rank(rows), ...rank(missingRows), ...lanes, ...runtime].sort((a, b) => b.score - a.score || a.layer.localeCompare(b.layer));
  return { ranked, measured: list.length, sizeCovered: covered, missing, groups, displaced, seated, doors: doors.length, runtime: runtime.length };
}

// ----------------------------------------------------------------------------- inputs

// The debug annex (south-west of the town: the old per-feature test stations) is not part of the playtest town.
export const inAnnex = (e) => e.x < 110 && e.z < 120;

export function auditRecords({ layers, area, areas, annex, grid, island } = {}) {
  // --grid: every entity of GridWorld's own layers (all of it is annex); the town is not read.
  // --world MainWorld: every entity of the island's own layers (the Place_<place>_<slot>.layer files), the playtest town is not read.
  let recs = island ? loadWorld(ROOT, islandLayersDir(ROOT)).filter((e) => !SKIP_LAYERS.has(e.layer)) : grid ? loadWorld(ROOT, gridLayerDirs(ROOT)).filter((e) => !SKIP_LAYERS.has(e.layer)) : loadWorld(ROOT).filter((e) => !SKIP_LAYERS.has(e.layer) && (annex || !inAnnex(e)));
  if (layers) recs = recs.filter((e) => layers.includes(e.layer));
  // Which frame each row's y is in (its own Flags, else the prefab chain's RELATIVE_Y bit): a terrain-frame row is sent as `rel`.
  annotateFrames(ROOT, recs);
  if (area) {
    const a = areas.find((x) => x.name === area);
    if (!a) throw new Error(`unknown area ${area}`);
    recs = recs.filter((e) => Math.hypot(e.x - a.x, e.z - a.z) <= a.radius);
  }
  return recs;
}

const tokenOf = (s) => (s && /^[A-Za-z0-9_]+$/.test(s) ? s : "-");

export function inputText(records, extra = [], circle = TOWN) {
  const lines = [`town ${circle.x} ${circle.z} ${circle.r}`, ...extra];
  records.forEach((e, i) => {
    const base = e.prefab ? e.prefab.split("/").pop().replace(/\.et$/, "") : "";
    lines.push(`${i} ${tokenOf(e.name)} ${tokenOf(base)} ${e.x} ${e.y} ${e.z} ${e.actions?.length ? 1 : 0}${e.frame === "terrain" ? " rel" : ""}`);
  });
  return lines.join("\n") + "\n";
}

// The `tools\cli test` arguments of one audit boot. It goes through the pool's "any" choice like every
// other test run (the machine with the RAM headroom takes it; `tools\cli test` ships the input list up
// and brings out.txt back); only an interactive caller that wants the quick local loop pins it (local).
// preferLocal: still the pool's choice, but this PC goes first while it has RAM room (the placement tool's
// probe: seconds on a booted server, so a sync to another machine is the slower path when this PC can run it).
// The door query circle of an island run: the records' own bounding circle (the island is far from the town's).
export function islandCircle(records) {
  if (!records.length) return TOWN;
  const xs = records.map((e) => e.x), zs = records.map((e) => e.z);
  const x = (Math.min(...xs) + Math.max(...xs)) / 2, z = (Math.min(...zs) + Math.max(...zs)) / 2;
  const r = Math.max(...records.map((e) => Math.hypot(e.x - x, e.z - z))) + 60;
  return { x: Math.round(x), z: Math.round(z), r: Math.ceil(r) };
}

// One `clutter <x> <z> <r>` input line per place dossier (docs/everon/places/<slug>/dossier.json): the road-clutter sweep
// (LF_PlacementAudit.ClutterLines, place-runtime.mjs) covers every town and site the pack furnishes, not the whole island.
// An umbrella dossier (`sites` array, as docs/everon/places/prison-break/ has: a 5000 m overview of six pull-offs, each with
// its own dossier in a sub-folder) is not a place: its radius reaches across the island, and #5486 made the sweep flag a
// vanilla bin 4.5 km from the jail. The umbrella is skipped and each of its site dossiers is swept on its own.
export function placeClutterLines(root = ROOT) {
  const dir = join(root, "docs", "everon", "places");
  if (!existsSync(dir)) return [];
  const lines = [];
  const add = (d) => {
    const at = d?.place;
    if (!at || !Number.isFinite(at.x) || !Number.isFinite(at.z) || !Number.isFinite(d.radius)) return;
    lines.push(`clutter ${Math.round(at.x)} ${Math.round(at.z)} ${Math.round(d.radius)}`);
  };
  for (const slug of readdirSync(dir).sort()) {
    const d = readJson(join(dir, slug, "dossier.json"), null);
    if (!Array.isArray(d?.sites)) {
      add(d);
      continue;
    }
    for (const s of d.sites) {
      if (typeof s?.id === "string" && /^[\w-]+$/.test(s.id)) add(readJson(join(dir, slug, s.id, "dossier.json"), null));
    }
  }
  return lines;
}

// red-proof: 2026-11-30 with the `sites` branch removed the selftest printed "FAILED placeClutterLines swept an umbrella dossier's 5000 m circle"; restored, OK.
function clutterSweepSelftest(fail) {
  const root = scratchDir("lf-clutter-sweep-");
  const put = (rel, obj) => {
    mkdirSync(dirname(join(root, rel)), { recursive: true });
    writeFileSync(join(root, rel), JSON.stringify(obj));
  };
  const place = (slug, x, z) => ({ slug, x, z });
  put("docs/everon/places/town/dossier.json", { place: place("town", 100, 200), radius: 150 });
  put("docs/everon/places/umbrella/dossier.json", { place: place("umbrella", 4556, 10751), radius: 5000, sites: [{ id: "site-a" }, { id: "../escape" }] });
  put("docs/everon/places/umbrella/site-a/dossier.json", { place: place("site-a", 5216, 12120), radius: 100 });
  const got = placeClutterLines(root);
  const want = ["clutter 5216 12120 100", "clutter 100 200 150"].sort().join("|");
  if (got.slice().sort().join("|") !== want) fail(`placeClutterLines swept an umbrella dossier's 5000 m circle or lost a site: ${JSON.stringify(got)}`);
}

export function auditTestArgs({ local = false, grid = false, island = false, preferLocal = false } = {}) {
  return ["test", "--no-build", "--only", "LF_Test_PlacementAuditTown", "--world", island ? ISLAND_WORLD : grid ? gridWorldFor(ROOT) : townWorld(), ...(local ? ["--local"] : preferLocal ? ["--prefer-local"] : []), "--verbose"];
}

// Why a probe or audit run left no out.txt, in lines an agent can act on: the exit, a timeout or kill, the test run's own log
// (its SUMMARY `log=` path), the newest server console.log on this machine (a run the pool sent elsewhere leaves none here),
// and the pool lines. A silent "wrote no output" is what two agents met on the fence yard (#2301); this names where to look.
export function noOutputDiagnosis({ status, signal, error, text = "", outFile, root = ROOT }) {
  const lines = [`audit placement: the test server wrote no ${outFile} (exit ${status}${signal ? `, signal ${signal}` : ""}${error ? `, ${error.code ?? error.message}` : ""}): the placement probe or audit did not run to the end`];
  if (error?.code === "ETIMEDOUT" || (status === null && !signal)) lines.push("  it was killed at the run's 10 minute limit: the server hung or the pool queue never gave it a lane");
  const runLog = /\blog=(\S+)/.exec(text)?.[1];
  lines.push(`  test run log:   ${runLog ?? "none printed (the test command died before its SUMMARY; read the lines above, or run: tools\\cli test --no-build --only LF_Test_PlacementAuditTown --verbose)"}`);
  const logsDir = join(root, "server", "profile", "test", "logs");
  let newest = null;
  try {
    const dirs = readdirSync(logsDir).sort();
    for (let i = dirs.length - 1; i >= 0 && !newest; i--) if (existsSync(join(logsDir, dirs[i], "console.log"))) newest = join(logsDir, dirs[i], "console.log");
  } catch {
    // no logs folder: said below
  }
  lines.push(`  server log:     ${newest ?? `none under ${logsDir} (the pool ran it on another machine, or the server never booted; tools\\cli pool status names the machines)`}`);
  const pool = text.split(/\r?\n/).filter((l) => /^\s*pool:/.test(l)).slice(-2).map((l) => l.trim());
  if (pool.length) lines.push(`  pool:           ${pool.join(" | ")}`);
  lines.push("  rerun the same command once; a second miss on a different machine is the machine, a second miss on the same one is the prefab or the layer");
  return lines;
}

// One boot of the dedicated test server: LF_Test_PlacementAuditTown measures `records` and traces the
// `extra` input lines (the placement tool's probe rays). Returns the raw out.txt (null when the server
// wrote none) and whether the test failed. The list goes in and the result comes out through this
// checkout's test profile, on whichever machine the pool picked.
export function measureTown(records, { outDir = join(ROOT, "tmp", "place-audit"), extra = [], log = console.log, local = false, preferLocal = false, grid = false, island = false, runtime = false, clutter = false } = {}) {
  mkdirSync(outDir, { recursive: true });
  const inFile = join(outDir, "in.txt");
  const outFile = join(PROFILE_DIR, "out.txt");
  rmSync(outFile, { force: true });
  const circle = island ? islandCircle(records) : grid ? GRID_CIRCLE : TOWN;
  // runtime: also sweep the circle for what spawners put out (LF_PlacementAudit.RuntimeLines, place-runtime.mjs).
  writeFileSync(inFile, inputText(records, runtime ? [`runtime ${circle.x} ${circle.z} ${circle.r}`, ...(island ? placeClutterLines() : []), ...extra] : clutter ? [`clutter ${circle.x} ${circle.z} ${circle.r}`, ...extra] : extra, circle));
  writeFileSync(join(outDir, "records.json"), JSON.stringify(records));
  const r = spawnSync(process.execPath, [join(ROOT, "tools", "cli.mjs"), ...auditTestArgs({ local, grid, island, preferLocal })], { cwd: ROOT, encoding: "utf8", windowsHide: true, timeout: 600000, env: { ...process.env, LF_PLACE_AUDIT_IN: inFile } });
  const text = `${r.stdout ?? ""}${r.stderr ?? ""}`;
  const keep = text.split(/\r?\n/).filter((l) => /SUMMARY|^pool:|FAILED|TIMEOUT|error/i.test(l));
  for (const l of keep.slice(-4)) log(`  ${l.trim()}`);
  if (!existsSync(outFile)) {
    for (const l of noOutputDiagnosis({ status: r.status, signal: r.signal, error: r.error, text, outFile, root: ROOT })) log(l);
    return { outText: null, failed: true };
  }
  const outText = readFileSync(outFile, "utf8");
  writeFileSync(join(outDir, "out.txt"), outText);
  return { outText, failed: r.status !== 0 };
}

export function readJson(file, fallback) {
  try {
    return JSON.parse(readFileSync(file, "utf8"));
  } catch {
    return fallback;
  }
}

function parseArgs(argv) {
  const out = { _: [], flags: {} };
  const valued = new Set(["top", "area", "layer", "from", "out", "hard-layer", "world"]);
  for (let i = 0; i < argv.length; i++) {
    const a = argv[i];
    if (a.startsWith("--")) {
      const k = a.slice(2);
      out.flags[k] = valued.has(k) ? argv[++i] : true;
    } else out._.push(a);
  }
  return out;
}

// --------------------------------------------------------------------------- commands

async function placement(argv) {
  const { flags } = parseArgs(argv);
  const areas = readJson(AREAS_FILE, { areas: [] }).areas;
  const allow = readJson(ALLOW_FILE, { allow: [] }).allow ?? [];
  const grid = !!flags.grid;
  const worldArg = flags.world === undefined ? null : String(flags.world);
  if (worldArg !== null && !/^MainWorld$/i.test(worldArg)) {
    console.log(`audit placement: --world ${worldArg} is not one it audits (only MainWorld, the island; the town and --grid have their own flags)`);
    return 1;
  }
  const island = worldArg !== null;
  if (island && (grid || flags.annex || flags.area)) {
    console.log("audit placement: --world MainWorld measures the island's layers; --grid, --annex and --area are for the other worlds");
    return 1;
  }
  if (grid && (flags.annex || flags.area)) {
    console.log("audit placement: --grid measures all of GridWorld; --annex and --area are for the town");
    return 1;
  }
  // GridWorld has no roads: the town's would only mark annex props "in road".
  const roads = grid || island ? [] : parseRoads(readFileSync(layerFile(ROOT, "Village_Roads.layer"), "utf8"));
  const layerNames = flags.layer ? String(flags.layer).split(",") : null;
  let records = auditRecords({ layers: layerNames, area: flags.area, areas, annex: !!flags.annex, grid, island });
  // A layer scope that selects nothing is a mistake (a layer in another world, a typo), never "the whole world is clean".
  // On the island it fails; the town's callers (maintainer layers can all be skipped ones) keep their exit code and get the line.
  if (layerNames && !records.length && !flags.from) {
    console.log(`audit placement: no entity in ${layerNames.join(", ")} in ${island ? `the island layers (${islandLayersDir(ROOT)})` : grid ? "the GridWorld layers" : "the playtest world's layers"}; nothing was measured (is the layer in another world? pass --world MainWorld for an island layer)`);
    if (island) return 1;
  }
  const outDir = resolve(flags.out ?? join(ROOT, "tmp", "place-audit"));
  mkdirSync(outDir, { recursive: true });
  const t0 = Date.now();
  let outText;
  let testFailed = false;
  if (flags.from) {
    outText = readFileSync(resolve(flags.from), "utf8");
    // The rows are indexed by the list that run measured, which a later layer edit can shift.
    const saved = join(dirname(resolve(flags.from)), "records.json");
    if (existsSync(saved)) records = JSON.parse(readFileSync(saved, "utf8"));
    else console.log("audit placement: no records.json beside " + flags.from + "; matching rows to the current layers");
  } else {
    // The whole island (no --layer) also audits what spawners put out; a slot's own fit (--layer) judges only its rows unless --runtime.
    const runtime = island && (!layerNames || !!flags.runtime);
    const run = measureTown(records, { outDir, grid, island, runtime, clutter: !island && !grid && !!flags.clutter });
    if (run.outText == null) return 1;
    outText = run.outText;
    testFailed = run.failed;
    if (testFailed) console.log("audit placement: LF_Test_PlacementAuditTown failed (lines above); ranking what it measured");
  }
  const res = analyse(records, outText, { allow, areas, roads });
  if (grid) res.ranked = gridBar(res.ranked);
  // Static world checks on the layer entries: duplicates and the per-cell entity budget.
  const world = worldFindings(records, { allow });
  const cells = cellBudget(records);
  const top = Number(flags.top ?? 40);
  const fmt = (r, i) => `${String(i + 1).padStart(3)}. ${String(r.score).padStart(5)}  ${r.name} [${r.layer}${r.area ? `, ${r.area}` : ""}] @${r2(r.x)},${r2(r.y)},${r2(r.z)}: ${r.problems.map((p) => p.text).join("; ")}`;
  const byKind = {};
  for (const r of res.ranked) for (const p of r.problems) byKind[p.kind] = (byKind[p.kind] ?? 0) + 1;
  const lines = [
    `placement audit${grid ? " (GridWorld, grid bar: on the ground and reachable)" : ""}: ${res.ranked.length} of ${res.measured} entities flagged (${res.missing.length - (res.displaced ?? 0)} not found in the world, ${res.displaced ?? 0} stand elsewhere than their layer position${res.groups ? `, ${res.groups} furniture group(s) flattened by the engine and not counted` : ""}, ${res.doors} door leaves checked, sizes: ${res.sizeCovered} covered by expected-sizes.json), ${((Date.now() - t0) / 1000).toFixed(0)} s`,
    `by kind: ${Object.entries(byKind).sort((a, b) => b[1] - a[1]).map(([k, n]) => `${k} ${n}`).join(", ") || "none"}`,
    `world: ${cells.length} cells of ${BUDGET.cell} m, busiest ${cells[0] ? `${cells[0].cell} with ${cells[0].count} of ${BUDGET.limit}` : "none"}; ${world.length} world finding(s)`,
    ...world.map((w) => `  ${w.text}`),
    ...res.ranked.map(fmt),
  ];
  if (res.missing.length) lines.push("", "not found at their layer position:", ...res.missing.map((e) => `  ${label(e)} [${e.layer}] @${e.x},${e.y},${e.z}${e.at ? ` (stands at y ${r2(e.at[1])})` : ""}`));
  writeFileSync(join(outDir, "report.txt"), lines.join("\n") + "\n");
  writeFileSync(join(outDir, "report.json"), JSON.stringify({ at: new Date().toISOString(), limits: LIMITS, budget: BUDGET, world, cells, ...res, missing: res.missing.map((e) => ({ name: label(e), layer: e.layer, x: e.x, y: e.y, z: e.z })) }, null, 2));
  console.log(lines.slice(0, 3 + world.length + top).join("\n"));
  if (res.ranked.length > top) console.log(`  ... ${res.ranked.length - top} more`);
  console.log(`report: ${join(outDir, "report.txt")} (json beside it)`);
  // --strict: the town is hand-edited and never blocks anyone (maintainer rule 2026-11-15), so a flagged town
  // entity prints as WARN on every branch. What blocks is a flagged entity in a non-town layer the branch itself
  // adds or moves (--hard-layer A.layer,B.layer; without it every non-town layer, measured with --annex).
  // docs/architecture/world-zones.md, tools/lib/town-findings.mjs.
  // --baseline (island gate, #3888): a finding in tools/place/island-baseline.json warns, a new one fails; --baseline-shrink
  // (a whole-island run only) drops the rows it no longer finds and writes the first baseline when there is none.
  if (island && (flags.baseline || flags["baseline-shrink"])) {
    const g = await import("../tools/lib/placement-gate.mjs");
    const file = join(ROOT, ...g.ISLAND_BASELINE.split("/"));
    const base = g.readBaseline(existsSync(file) ? readFileSync(file, "utf8") : null);
    console.log(`floating: ${floatingRows(res.ranked).length} row(s) hang in the air`);
    if (flags["baseline-shrink"]) {
      if (layerNames) { console.log("audit placement: --baseline-shrink needs the whole island (no --layer)"); return 1; }
      const now = g.findingKeys(res.ranked, world).map((f) => f.key);
      const rows = base === null ? now : g.shrinkBaseline(base, now);
      writeFileSync(file, g.baselineText(rows));
      console.log(`baseline: ${base === null ? "written" : `${base.length - rows.length} fixed row(s) dropped`}, ${rows.length} left in ${g.ISLAND_BASELINE}`);
      return testFailed ? 1 : 0;
    }
    const verdict = g.judgeIsland(res.ranked, world, base ?? []);
    for (const l of verdict.lines) console.log(l);
    return testFailed || verdict.fail ? 1 : 0;
  }
  // --floating: exit 1 when anything hangs in the air (a prop, a runtime car, a light attached to nothing, a character), in every zone.
  if (flags.floating) {
    const fl = floatingRows(res.ranked);
    console.log(`floating: ${fl.length} row(s) hang in the air${fl.length ? "" : " (none)"}`);
    for (const r of fl.slice(0, 60)) console.log(`  ${r.name} [${r.layer}] @${r.x},${r.y},${r.z}: ${r.problems.map((p) => p.text).join("; ")}`);
    if (fl.length) return 1;
  }
  if (!flags.strict) return testFailed ? 1 : 0;
  const hardLayers = flags["hard-layer"] ? String(flags["hard-layer"]).split(",").filter(Boolean) : null;
  const verdict = judgeStrict(res.ranked, world, { hardLayers });
  for (const l of verdict.lines) console.log(l);
  return testFailed || verdict.fail ? 1 : 0;
}

// The fixture layer (agent-box/fixtures/place-budget/Fixture.layer): a crate and its twin 1 cm apart, a barrel
// 1.4 m up in the air and five cups in a row. With a cell limit of 5 the cups' cell is over-full; each finding
// must name its prop or cell. The floating barrel goes through the measured-row path (analyse), the rest is static.
function worldSelftest(fail) {
  const recs = loadWorld(ROOT, join(ROOT, "agent-box", "fixtures", "place-budget"));
  if (recs.length !== 8) fail(`fixture layer entities: ${recs.length}`);
  const found = worldFindings(recs, { limit: 5 });
  const dup = found.find((f) => f.kind === "duplicate");
  if (!dup || !dup.text.includes("FixtureCrate_Twin") || !dup.text.includes("FixtureCrate_A")) fail(`duplicate not named: ${JSON.stringify(found)}`);
  if (found.filter((f) => f.kind === "duplicate").length !== 1) fail("the cups 0.5 m apart are not duplicates");
  const over = found.find((f) => f.kind === "budget");
  if (!over || !over.text.includes("cell 0,0") || !over.text.includes("8 entities") || !over.text.includes("Cup_01 x5")) fail(`over-full cell not named: ${JSON.stringify(found)}`);
  if (worldFindings(recs, { limit: 50 }).some((f) => f.kind === "budget")) fail("a cell under the limit is flagged");
  if (worldFindings(recs, { limit: 5, allow: [{ match: "^FixtureCrate_Twin", kind: "duplicate", why: "t" }, { match: "cell:0,0", kind: "budget", why: "t" }] }).length) fail("the allowlist suppresses world findings");
  const row = "bmin=19.7,1.1,9.7 bmax=20.3,1.7,10.3 gap=1.4 tilt=0 walk=-1 pgap=1.4 clip=none scale=1 on=terrain over=0 drop=0 backed=0 c=20,1.4,10 h=0.3,0.3,0.3 a0=1,0,0 a1=0,1,0 a2=0,0,1 flags=none found=Barrel_01";
  const floater = recs.findIndex((e) => e.name === "FixtureFloater");
  const res = analyse(recs, `${floater} ${row}`, {});
  if (!res.ranked.some((r) => r.name === "FixtureFloater" && r.problems.some((p) => p.kind === "floating"))) fail("the fixture's floating barrel is flagged floating");
  // The measured bounds list covers every vanilla prefab the layers use, or lists it as unmeasured.
  const list = readJson(join(ROOT, "tools", "place", "prefab-bounds.json"), null);
  if (!list?.prefabs) fail("tools/place/prefab-bounds.json missing; run tools\\cli place measure");
  else {
    const addon = join(ROOT, "addons", "LifeFramework");
    const unlisted = new Set();
    for (const f of worldLayerDirs(ROOT).flatMap((d) => readdirSync(d).filter((n) => n.endsWith(".layer")).map((n) => join(d, n)))) {
      for (const p of layerEntityPrefabs(readFileSync(f, "utf8"))) {
        if (!existsSync(join(addon, p)) && !existsSync(join(ROOT, "addons", "LF_Everon1989", p)) && !list.prefabs[p] && !(list.unmeasured ?? []).includes(p)) unlisted.add(p);
      }
    }
    const verdict = boundsGapVerdict(unlisted.size, currentBranch());
    const msg = `vanilla prefabs missing from prefab-bounds.json (run tools\\cli place measure): ${[...unlisted].slice(0, 3)}`;
    if (verdict === "fail") fail(msg);
    else if (verdict === "warn") console.log(`WARN  place-audit selftest: ${msg} (a warning on a maintainer branch)`);
  }
  // Only a prefab an entity is placed from needs bounds. A clothing prefab in a character's loadout slot, an item in
  // an inventory or a spawner's resource is a Prefab/ResourceName property, not a world prop (the maintainer's NPC
  // Dresser wrote 30 of them into the town layer and the audit demanded bounds for each).
  const layerText = [
    'LF_NpcBaseEntity Roadmap_Civilian_3 : "{61550FC3CB30580E}Prefabs/Characters/Npcs/Outfits/LF_Npc_Townsfolk_2_Civilian.et" {',
    " components {",
    '  BaseLoadoutManagerComponent "{5A4B0B84C86D5843}" {',
    "   Slots {",
    "    SCR_FeetLoadoutSlotInfo Boots {",
    "     Enabled 1",
    '     Prefab "{DAAFD15478BDE1C3}Prefabs/Characters/Footwear/CombatBoots_US_01.et"',
    "    }",
    "   }",
    "  }",
    " }",
    ' {',
    '  GenericEntity Child : "{1111111111111111}Prefabs/Props/Child_01.et" {',
    "   coords 0 0 0",
    "  }",
    " }",
    "}",
    '$grp GenericEntity : "{2222222222222222}Prefabs/Props/Crate_01.et" {',
    " coords 1 0 1",
    "}",
    "",
  ].join("\n");
  const seen = [...layerEntityPrefabs(layerText)].sort().join();
  if (seen !== "Prefabs/Characters/Npcs/Outfits/LF_Npc_Townsfolk_2_Civilian.et,Prefabs/Props/Child_01.et,Prefabs/Props/Crate_01.et") fail(`entity prefabs read from a layer: ${seen}`);
  if (boundsGapVerdict(2, "ws/town-maintainer-edits") !== "warn" || boundsGapVerdict(2, "town-maintainer-x") !== "warn") fail("missing bounds warn on a maintainer branch");
  if (boundsGapVerdict(2, "ws/some-slice") !== "fail" || boundsGapVerdict(2, "") !== "fail") fail("missing bounds fail off a maintainer branch");
  if (boundsGapVerdict(0, "ws/town-maintainer-edits") !== "ok" || boundsGapVerdict(0, "main") !== "ok") fail("no gap is ok");
}

// The branch this checkout is on ("" when unknown); CI passes the PR's head in GITHUB_HEAD_REF.
function currentBranch() {
  if (process.env.GITHUB_HEAD_REF) return process.env.GITHUB_HEAD_REF;
  const r = spawnSync("git", ["rev-parse", "--abbrev-ref", "HEAD"], { cwd: ROOT, encoding: "utf8", windowsHide: true });
  return r.status === 0 ? r.stdout.trim() : "";
}

function selftest() {
  const fail = (m) => {
    console.log(`place-audit selftest: FAILED ${m}`);
    process.exitCode = 1;
  };
  const I = [[1, 0, 0], [0, 1, 0], [0, 0, 1]];
  const box = (c, h, a = I) => ({ c, h, a });
  if (!(obbPenetration(box([0, 0, 0], [1, 1, 1]), box([1.5, 0, 0], [1, 1, 1])) > 0.4)) fail("overlapping boxes");
  if (!(obbPenetration(box([0, 0, 0], [1, 1, 1]), box([2.5, 0, 0], [1, 1, 1])) < 0)) fail("separate boxes");
  const s = Math.SQRT1_2;
  const rot = [[s, 0, -s], [0, 1, 0], [s, 0, s]];
  if (!(obbPenetration(box([0, 0, 0], [1, 1, 1]), box([2.3, 0, 0], [1, 1, 1], rot)) > 0)) fail("rotated box reaching in");
  if (!(obbPenetration(box([0, 0, 0], [1, 1, 1]), box([2.5, 0, 0], [1, 1, 1], rot)) < 0)) fail("rotated box apart");
  const z = doorZone(box([0, 1, 0], [0.5, 1, 0.03]));
  if (!z || z.h[2] !== LIMITS.doorClear || z.h[0] !== 0.5) fail("door zone pushes the thin side out");
  if (Math.abs(polylineDistance(5, 3, [[0, 0], [10, 0]]) - 3) > 1e-9) fail("polyline distance");
  const roads = parseRoads("SplineShapeEntity R {\n coords 10 0 20\n Points {\n  ShapePoint \"{A}\" {\n   Position 0 0 0\n  }\n  ShapePoint \"{B}\" {\n   Position 10 0 0\n  }\n }\n {\n  RoadGeneratorEntity : \"{1}x.et\" {\n   {\n    RoadEntity {\n     Width 6\n    }\n   }\n  }\n }\n}\n");
  if (roads.length !== 1 || roads[0].width !== 6 || roads[0].pts[1][0] !== 20 || roads[0].pts[1][1] !== 20) fail(`roads ${JSON.stringify(roads)}`);

  // A fixture town: a floating crate, a grounded one, a crate pushed half off a table, a crate inside
  // another, a barrel in a door's swing, a bench on the road, a sign that hangs (backed) and is exempt.
  const row = (o) => {
    const c = o.c ?? [0, 0.3, 0];
    const h = o.h ?? [0.3, 0.3, 0.3];
    return `bmin=${c[0] - h[0]},${c[1] - h[1]},${c[2] - h[2]} bmax=${c[0] + h[0]},${c[1] + h[1]},${c[2] + h[2]} gap=${o.gap ?? 0} tilt=${o.tilt ?? 0} walk=${o.walk ?? -1} pgap=${o.pgap ?? 0} clip=${o.clip ?? "none"} scale=${o.scale ?? 1} on=${o.on ?? "terrain"} over=${o.over ?? 0} drop=0 backed=${o.backed ?? 0} c=${c.join(",")} h=${h.join(",")} a0=1,0,0 a1=0,1,0 a2=0,0,1 flags=none found=${o.found ?? "x"}${o.cgap === undefined ? "" : ` cgap=${o.cgap} cspread=${o.cspread ?? 0} chits=${o.chits ?? "9/9"}`}`;
  };
  const recs = [
    { name: "FloatCrate", layer: "T.layer", x: 0, y: 1, z: 0, prefab: "Prefabs/Props/Crates/BoxWooden_01.et" },
    { name: "GroundCrate", layer: "T.layer", x: 5, y: 0, z: 0, prefab: "Prefabs/Props/Crates/BoxWooden_01.et" },
    { name: "EdgeCrate", layer: "T.layer", x: 10, y: 0.9, z: 0, prefab: "Prefabs/Props/Crates/BoxWooden_01.et" },
    { name: "CrateA", layer: "T.layer", x: 20, y: 0, z: 0, prefab: "Prefabs/Props/Crates/BoxWooden_01.et" },
    { name: "CrateB", layer: "T.layer", x: 20.2, y: 0, z: 0, prefab: "Prefabs/Props/Crates/BoxWooden_01.et" },
    { name: "DoorBarrel", layer: "T.layer", x: 30, y: 0, z: 0.6, prefab: "Prefabs/Props/Barrel_01.et" },
    { name: "RoadBench", layer: "T.layer", x: 15, y: 0, z: 20, prefab: "Prefabs/Props/BenchStreet_01.et" },
    { name: "Sign_Hung", layer: "T.layer", x: 40, y: 2, z: 0, prefab: "Prefabs/Props/Sign_01.et" },
    { name: "BigCrate", layer: "T.layer", x: 50, y: 0, z: 0, prefab: "Prefabs/Props/Crates/BoxWooden_01.et" },
    { name: "PathBoard", layer: "T.layer", x: 30, y: 0, z: 2.5, prefab: "Prefabs/Comms/LF_DispatchBoard.et" },
    { name: "BigBag", layer: "T.layer", x: 60, y: 0, z: 0, prefab: "Prefabs/Items/Roleplay/LF_MoneyBag.et" },
    { name: "GoodBag", layer: "T.layer", x: 62, y: 0, z: 0, prefab: "Prefabs/Items/Roleplay/LF_MoneyBag.et" },
    { name: "Mystery", layer: "T.layer", x: 64, y: 0, z: 0, prefab: "Prefabs/Props/Mystery_01.et" },
    { name: "CupA", layer: "T.layer", x: 70, y: 1, z: 0, prefab: "Prefabs/Props/Cup_01.et" },
    { name: "CupB", layer: "T.layer", x: 70.26, y: 1, z: 0, prefab: "Prefabs/Props/Cup_01.et" },
    { name: "CupC", layer: "T.layer", x: 70.6, y: 1, z: 5, prefab: "Prefabs/Props/Cup_01.et" },
    { name: "CupD", layer: "T.layer", x: 70.86, y: 1, z: 5, prefab: "Prefabs/Props/Cup_01.et" },
    { name: "ShelfCopy", layer: "T.layer", x: 80, y: 1, z: 0, prefab: "Prefabs/Items/Food/LF_DriedMeat.et" },
    { name: "HalfOnShelf", layer: "T.layer", x: 84, y: 1, z: 0, prefab: "Prefabs/Items/Food/LF_DriedMeat.et" },
  ];
  const out = [
    `0 ${row({ c: [0, 1.3, 0], gap: 1, pgap: 1 })}`,
    `1 ${row({ c: [5, 0.3, 0] })}`,
    `2 ${row({ c: [10, 1.2, 0], on: "TableRecreation_01", over: 2 })}`,
    `3 ${row({ c: [20, 0.3, 0] })}`,
    `4 ${row({ c: [20.2, 0.3, 0] })}`,
    `5 ${row({ c: [30, 0.4, 0.6], h: [0.3, 0.4, 0.3] })}`,
    `6 ${row({ c: [15, 0.4, 20], h: [0.8, 0.4, 0.3] })}`,
    `7 ${row({ c: [40, 2.3, 0], gap: 2, pgap: 2, backed: 1 })}`,
    `8 ${row({ c: [50, 0.9, 0], h: [0.9, 0.9, 0.9], scale: 3 })}`,
    `9 ${row({ c: [30, 0.6, 2.5], h: [0.9, 0.6, 0.02] })}`,
    `10 ${row({ c: [60, 0.7, 0], h: [0.4, 0.7, 0.4] })}`,
    `11 ${row({ c: [62, 0.275, 0], h: [0.15, 0.275, 0.1] })}`,
    `12 ${row({ c: [64, 5, 0], h: [5, 5, 5] })}`,
    // Two cups on one counter, 0.26 m apart with 0.15 m half widths: 0.04 m deep, under the 0.08 m limit.
    `13 ${row({ c: [70, 1.15, 0], h: [0.15, 0.15, 0.15], on: "Counter_01" })}`,
    `14 ${row({ c: [70.26, 1.15, 0], h: [0.15, 0.15, 0.15], on: "Counter_01" })}`,
    // The same overlap on two different surfaces is a coincidence of two props, kept at the 0.08 m limit.
    `15 ${row({ c: [70.6, 1.15, 5], h: [0.15, 0.15, 0.15], on: "Counter_01" })}`,
    `16 ${row({ c: [70.86, 1.15, 5], h: [0.15, 0.15, 0.15], on: "Shelf_01" })}`,
    // A goods copy on a gondola board: the corner trace lands on the copy below (drop 0.44) but the contact probe hit the board at 9/9 points.
    `17 ${row({ c: [80, 1.3, 0], h: [0.13, 0.025, 0.15], on: "LF_DriedMeat", over: 4, cgap: 0.001 })}`,
    // The same corners with a contact probe that found the board under 5 of 9 points: a real overhang, still reported.
    `18 ${row({ c: [84, 1.3, 0], h: [0.13, 0.025, 0.15], on: "LF_DriedMeat", over: 2, cgap: 0.001, cspread: 0.3, chits: "5/9" })}`,
    "door name=Door_01 root=House_01 rp=30,0,-5 c=30,1,0 h=0.5,1,0.03 a0=1,0,0 a1=0,1,0 a2=0,0,1",
  ].join("\n");
  const res = analyse(recs, out, { roads: [{ name: "Lane", pts: [[0, 20], [30, 20]], width: 4 }] });
  const kinds = (n) => (res.ranked.find((r) => r.name === n)?.problems ?? []).map((p) => p.kind);
  if (!kinds("FloatCrate").includes("floating")) fail(`floating crate: ${kinds("FloatCrate")}`);
  if (kinds("GroundCrate").length) fail(`grounded crate flagged: ${kinds("GroundCrate")}`);
  if (!kinds("EdgeCrate").includes("overhang") || kinds("EdgeCrate").includes("floating")) fail(`edge crate: ${kinds("EdgeCrate")}`);
  if (kinds("ShelfCopy").includes("overhang")) fail(`a copy resting 9/9 on its board flagged overhang: ${kinds("ShelfCopy")}`);
  if (!kinds("HalfOnShelf").includes("overhang")) fail(`a copy with 5/9 contact hits lost its overhang: ${kinds("HalfOnShelf")}`);
  if (!kinds("CrateA").includes("overlaps") || !kinds("CrateB").includes("overlaps")) fail("crates inside each other");
  if (!kinds("CupA").includes("overlaps") || !kinds("CupB").includes("overlaps")) fail(`cups on one counter: ${kinds("CupA")}`);
  if (kinds("CupC").includes("overlaps") || kinds("CupD").includes("overlaps")) fail("cups on two surfaces held to the 0.08 m limit");
  const stock = analyse(recs, `${out}
shelf shop/Water@0 ${row({ c: [70.1, 1.15, 0], h: [0.15, 0.15, 0.15], on: "Counter_01", found: "WaterBottle" })}`, {});
  if (!stock.ranked.some((r) => r.layer === "(store stock)" && r.problems.some((p) => p.kind === "overlaps"))) fail("a store stock row is measured and paired with the placed props");
  if (!kinds("DoorBarrel").includes("blocks-door")) fail(`door barrel: ${kinds("DoorBarrel")}`);
  if (!kinds("RoadBench").includes("in-road")) fail(`road bench: ${kinds("RoadBench")}`);
  if (kinds("Sign_Hung").length) fail(`hung sign flagged: ${kinds("Sign_Hung")}`);
  if (!kinds("BigCrate").includes("scaled")) fail(`scaled crate: ${kinds("BigCrate")}`);
  if (!kinds("PathBoard").includes("door-path")) fail(`board in front of the door: ${kinds("PathBoard")}`);
  if (!kinds("BigBag").includes("size")) fail(`1.4 m money bag: ${kinds("BigBag")}`);
  if (kinds("GoodBag").length) fail(`0.55 m money bag flagged: ${kinds("GoodBag")}`);
  if (kinds("Mystery").length) fail("a prefab outside the size table is flagged");
  if (kinds("GroundCrate").includes("size") || kinds("BigCrate").includes("size") === false) fail(`crate sizes: ${kinds("BigCrate")}`);
  if (res.sizeCovered !== 11) fail(`size coverage ${res.sizeCovered}`);
  if (res.ranked[0]?.name !== "FloatCrate") fail(`rank order: ${res.ranked.map((r) => r.name)}`);
  const suppressed = analyse(recs, out, { allow: [{ match: "^FloatCrate", kind: "floating", why: "test" }] });
  if (suppressed.ranked.some((r) => r.name === "FloatCrate")) fail("the allowlist suppresses a problem");
  // The allowlist also covers a sweep row and a prefab-child row (a base-map cone, a vanilla shed's baked-in child).
  const sweep = [{ name: "ConeTraffic_01_red", layer: "(runtime: loose props)", problems: [{ kind: "orphan", text: "ConeTraffic_01_red.et stands here" }] }, { name: "GenericEntity", layer: "(prefab child of Shed_X)", problems: [{ kind: "blocks-door", text: "baked into Shed_X: in the swing" }] }, { name: "Glow_x", layer: "(runtime: night lights)", problems: [{ kind: "unattached-light", text: "a light" }] }];
  const swept = allowSweepRows(sweep, [{ match: "^ConeTraffic_01", kind: "orphan", why: "t" }, { match: "^GenericEntity baked into Shed_X", kind: "blocks-door", why: "t" }]);
  if (swept.length !== 1 || swept[0].name !== "Glow_x") fail(`the allowlist covers sweep and prefab-child rows: ${swept.map((r) => r.name)}`);
  const text = inputText(recs.slice(0, 2));
  if (!text.startsWith("town ") || !text.includes("\n0 FloatCrate BoxWooden_01 0 1 0 0")) fail(`input text: ${text}`);
  // "Roadmap_" holds "map": a backed prop named that way was read as a hung map and never checked for floating or
  // sinking (the fuel counter stood 0.35 m into the kiosk floor and through its wall, #936).
  const kioskCounter = { name: "Roadmap_Fuel_Counter", prefab: "Prefabs/Props/Commercial/CounterShop_01.et" };
  const sunkM = { gap: -0.346, pgap: -0.345, over: 0, tilt: 0, scale: 1, walk: -1, backed: true, clip: [], box: { h: [0.75, 0.52, 0.56] } };
  if (!singleProblems(kioskCounter, sunkM).some((p) => p.kind === "sunk")) fail("a backed prop named Roadmap_* sunk 0.35 m into a floor is flagged");
  if (singleProblems({ name: "Roadmap_Sign_Map", prefab: "Prefabs/Props/Signs/Map_01.et" }, sunkM).length !== 0) fail("a real map on a wall is still hung");
  // Terrain-frame rows (RELATIVE_Y in the prefab flags, tools/lib/height-frame.mjs): a net fence at layer y 19.1 stands 19 m up (flagged by its y alone), is sent to the server
  // as a "rel" row (found at terrain + y), and one at y 0 is clean.
  const fenceHigh = { name: "Fence_High", layer: "T.layer", x: 1, y: 19.1, z: 2, prefab: "Prefabs/Structures/Walls/Net/NetFence_01/NetFence_01_4m.et", frame: "terrain" };
  const fenceSeated = { ...fenceHigh, name: "Fence_Seated", y: 0 };
  const fenceM = { gap: 0, pgap: 0, over: 0, tilt: 0, scale: 1, walk: -1, backed: false, clip: [], box: { h: [2, 1, 0.1] } };
  if (!singleProblems(fenceHigh, fenceM).some((p) => p.kind === "relative-y")) fail("a terrain-frame row at layer y 19.1 is flagged relative-y");
  if (singleProblems(fenceSeated, fenceM).length) fail("a terrain-frame row at layer y 0 is clean");
  if (singleProblems({ ...fenceHigh, frame: "world", name: "Plain_High" }, fenceM).some((p) => p.kind === "relative-y")) fail("a world-frame row is not flagged relative-y");
  // #3884: a prop standing through a building or wall is `through-wall` (not plain `clips`); a missing row says how far the nearest entity of its prefab is.
  // red-proof: 2026-11-21, with WALL_CLIP never matching the selftest printed "FAILED a prop clipping Office_E_01 is flagged through-wall"; restored, OK.
  const wardrobe = { name: "Wardrobe_1", prefab: "Prefabs/Props/Furniture/Wardrobe_01.et", layer: "t.layer", x: 0, y: 0, z: 0 };
  const wardrobeM = { gap: 0, pgap: 0, over: 0, tilt: 0, scale: 1, walk: -1, backed: false, clip: ["Office_E_01", "GenericEntity"], box: { h: [0.5, 1, 0.3] } };
  const wardrobeKinds = singleProblems(wardrobe, wardrobeM).map((p) => p.kind);
  if (!wardrobeKinds.includes("through-wall")) fail(`a prop clipping Office_E_01 is flagged through-wall (got ${wardrobeKinds})`);
  if (!wardrobeKinds.includes("clips")) fail(`a prop clipping a GenericEntity is still plain clips (got ${wardrobeKinds})`);
  const gone = parseRow("missing=1 near=2.05 nearname=BoxWooden_01");
  if (!gone.missing || gone.near !== 2.05 || gone.nearName !== "BoxWooden_01") fail(`missing row carries near=: ${JSON.stringify(gone)}`);
  if (parseRow("missing=1").near !== null) fail("a missing row from before the near= field has near null");
  // 2026-11-21 (diag-audit-missing-rows): the entity of that name stands elsewhere than its layer position (a lamp counted from the terrain: layer y 9.28, terrain 9.28, entity at 18.56) is
  // `displaced` and says where it stands; a *_furniture_01 group prefab is flattened by the engine and is not a missing row.
  // red-proof: 2026-11-21, with the `m.at` branch of missingRow removed the lamp printed kind "missing" and "FAILED a lamp the engine stood at terrain + y is displaced"; restored, OK.
  const lampRow = parseRow("missing=1 near=9.27573 nearname=Lamp_1 at=4364.88,18.5557,10699.1 surfy=9.27573");
  const lampMiss = missingRow({ name: "Lamp_1", layer: "L.layer", x: 4364.88, y: 9.28, z: 10699.1 }, lampRow);
  if (lampMiss.problems[0].kind !== "displaced" || !lampMiss.problems[0].text.includes("18.56") || !lampMiss.problems[0].text.includes("counted from the terrain")) fail(`a lamp the engine stood at terrain + y is displaced: ${JSON.stringify(lampMiss.problems)}`);
  if (parseRow("0.1 gap=0 absolute=1").absolute !== true || parseRow("gap=0").absolute !== false) fail("a row found at the layer's absolute y carries absolute");
  if (!isFlattenedGroup("Prefabs/Buildings/Bank/Furniture/Bank_furniture_01.et") || isFlattenedGroup("Prefabs/Props/Fuel/LF_FuelPump.et") || isFlattenedGroup("")) fail("only a BuildingFurniture_base prefab is a flattened group");
  const groupOut = "0 missing=1 near=-1\n";
  const groupRes = analyse([{ name: "Fit_bank_furniture_01", layer: "L.layer", x: 1, y: 2, z: 3, prefab: "Prefabs/Buildings/Bank/Furniture/Bank_furniture_01.et" }], groupOut);
  if (groupRes.groups !== 1 || groupRes.missing.length !== 0 || groupRes.ranked.length !== 0) fail(`a flattened furniture group is not a missing row: ${JSON.stringify(groupRes)}`);
  const treeRow = parseRow("missing=1 near=19.1 nearname=Tree_1 at=10,19.1163,20 surfy=19.1163");
  const treeRes = analyse([{ name: "Tree_1", layer: "L.layer", x: 10, y: 0, z: 20, prefab: "Prefabs/Vegetation/Tree.et" }], "0 missing=1 near=19.1 nearname=Tree_1 at=10,19.1163,20 surfy=19.1163\n");
  if (!treeRow.at || treeRes.seated !== 1 || treeRes.missing.length !== 0 || treeRes.ranked.length !== 0) fail(`an entity at terrain + a layer y of 0 is seated, not missing: ${JSON.stringify(treeRes)}`);
  const goneRow = missingRow(wardrobe, gone);
  if (goneRow.problems[0].kind !== "missing" || !/2.05 m away/.test(goneRow.problems[0].text) || !/BoxWooden_01/.test(goneRow.problems[0].text)) fail(`missing row text: ${goneRow.problems[0].text}`);
  if (!/never spawned/.test(missingRow(wardrobe, parseRow("missing=1 near=-1")).problems[0].text)) fail("near=-1 says it never spawned");
  const relLines = inputText([fenceHigh, fenceSeated, { name: "P", prefab: "a/B.et", x: 0, y: 0, z: 0 }]).split(/\r?\n/);
  if (!relLines.includes("0 Fence_High NetFence_01_4m 1 19.1 2 0 rel") || !relLines.includes("2 P B 0 0 0 0")) fail("only a terrain-relative row is sent with the rel flag");
  // A payphone (a GenericEntity row of a prefab that stands terrain-relative) is sent with the rel flag too.
  const booth = { name: "Booth", prefab: "{8F2C6E1D4B7A5093}Prefabs/Comms/LF_Payphone.et", x: 0, y: 0.5, z: 0, frame: "terrain" };
  if (!inputText([booth]).split(/\r?\n/).includes("0 Booth LF_Payphone 0 0.5 0 0 rel")) fail("a payphone row is sent with the rel flag");
  worldSelftest(fail);
  runtimeSelftest(fail);
  laneSelftest(fail);
  contactSelftest(fail);
  gridSelftest(fail);
  islandSelftest(fail);
  noOutputSelftest(fail);
  clutterSweepSelftest(fail);
  ceilingLampRuleSelftest(fail);
  if (!process.exitCode) console.log("place-audit selftest: OK");
  return process.exitCode ?? 0;
}

// The ceiling-lamp allow rule names no place: a village hall, pub or garage kit row `Fit_<place>_<slot>_<slot>_lamp_<n>` on
// the vanilla-looking LF_LightCeiling_Interior is allowed for the three kinds a hung fitting reads as, whichever village it
// is, and nothing else is (other kinds, other prefabs, a row whose slot is not repeated). Every new village used to add its
// `<place>_` prefix to three regex lines and the PRs conflicted on them.
// red-proof: 2026-12-05, with the three rows back on the old `Fit_(?:saint_philippe_|chotain_|...)` list the selftest printed
// "FAILED ceiling lamp rule: Fit_zzvillage_hall_hall_lamp_1 is not allowed for floating"; with the `LF_LightCeiling_Interior\.et`
// tail dropped it printed "FAILED ceiling lamp rule: a LF_LightInteriorFill row is allowed for floating"; restored, OK.
function ceilingLampRuleSelftest(fail) {
  const allow = readJson(ALLOW_FILE, { allow: [] }).allow ?? [];
  const CEILING = "Prefabs/Props/Lights/LF_LightCeiling_Interior.et";
  const row = (name, prefab = CEILING) => ({ name, prefab, layer: "Place_x.layer" });
  const names = ["Fit_zzvillage_hall_hall_lamp_1", "Fit_zz_village_pub_pub_lamp_12", "Fit_saint_philippe_districts_garage_garage_lamp_3", "Fit_zz_village_town_hall_town_hall_lamp_2"];
  for (const name of names) {
    for (const kind of ["floating", "contact", "overhang"]) {
      if (!allowed(allow, row(name), { kind })) fail(`ceiling lamp rule: ${name} is not allowed for ${kind}`);
    }
    if (allowed(allow, row(name), { kind: "sunk" })) fail(`ceiling lamp rule: ${name} is allowed for sunk (only floating, contact, overhang)`);
    if (allowed(allow, row(name), { kind: "missing" })) fail(`ceiling lamp rule: ${name} is allowed for missing`);
  }
  if (allowed(allow, row("Fit_zzvillage_hall_hall_lamp_1", "Prefabs/Props/Lights/LF_LightInteriorFill.et"), { kind: "floating" })) fail("ceiling lamp rule: a LF_LightInteriorFill row is allowed for floating");
  if (allowed(allow, row("Fit_zzvillage_hall_hall_lamp_1", "Prefabs/Structures/Infrastructure/Lamps/LampStreet_E_01/LampStreet_E_01_4m.et"), { kind: "floating" })) fail("ceiling lamp rule: a street lamp row is allowed for floating");
  if (allowed(allow, row("Fit_zzvillage_hall_pub_lamp_1"), { kind: "floating" })) fail("ceiling lamp rule: a row whose slot is not repeated is allowed for floating");
  if (allowed(allow, row("Fit_zzvillage_hall_hall_fill_1"), { kind: "floating" })) fail("ceiling lamp rule: a fill row is allowed for floating");
}

// Contact (#2953): agent-box/fixtures/place-audit-contact/ holds the placement spike's measured rows (out.txt, records.json).
// red-proof: 2026-11-18 before cgap was read the selftest printed "FAILED contact: AppleJuice ... flagged floating" (old gap 0.23)
// and "FAILED contact: IronNugget_01 (cgap -0.031) not flagged sunk"; with contactJudged it prints OK.
function contactSelftest(fail) {
  const dir = join(ROOT, "agent-box", "fixtures", "place-audit-contact");
  const records = readJson(join(dir, "records.json"), null);
  if (!records) return fail("contact: agent-box/fixtures/place-audit-contact/records.json missing");
  const outText = readFileSync(join(dir, "out.txt"), "utf8");
  const res = analyse(records, outText, {});
  // Only the resting checks: the fixture crates are not checked against the size table here.
  const REST = new Set(["contact", "floating", "sunk"]);
  const kinds = (n) => (res.ranked.find((r) => r.name === n)?.problems ?? []).map((p) => p.kind).filter((k) => REST.has(k));
  const text = (n) => (res.ranked.find((r) => r.name === n)?.problems ?? []).map((p) => p.text).join(";");
  if (kinds("AppleJuice").length) fail(`contact: AppleJuice on its board (old gap 0.23, cgap 0.0005) flagged ${kinds("AppleJuice")}`);
  if (!kinds("IronNugget_01").includes("contact") || !/sunk 3\.1 cm/.test(text("IronNugget_01"))) fail(`contact: IronNugget_01 (cgap -0.031) not flagged sunk: ${text("IronNugget_01")}`);
  if (kinds("IronNugget_01").includes("sunk")) fail("contact: a contact-judged prop is also flagged by the old sunk bar");
  if (!kinds("Farm_PressApple_1").includes("contact") || !/hovers 8\.7 cm/.test(text("Farm_PressApple_1"))) fail(`contact: Farm_PressApple_1 (cgap 0.087) not flagged: ${text("Farm_PressApple_1")}`);
  if (kinds("Van_Delivery").length) fail(`contact: a vehicle (cgap 0.18, wheels) flagged ${kinds("Van_Delivery")}`);
  if (kinds("Sign_Hung").length) fail(`contact: a hung sign flagged ${kinds("Sign_Hung")}`);
  if (kinds("Sack_Laid").length) fail(`contact: a sack laid down flagged ${kinds("Sack_Laid")}`);
  if (kinds("Shed_Big").length) fail(`contact: a building under the old 15 cm bar flagged ${kinds("Shed_Big")}`);
  if (kinds("Crate_Tall").length) fail(`contact: a 1.6 m prop at 5 cm (old bar) flagged ${kinds("Crate_Tall")}`);
  if (kinds("Crate_Edge").length) fail(`contact: 8 mm (under 1 cm) flagged ${kinds("Crate_Edge")}`);
  if (!kinds("Crate_Over").includes("contact")) fail(`contact: a 1.2 cm hover is not flagged: ${kinds("Crate_Over")}`);
  if (!kinds("Crate_Under").includes("contact")) fail(`contact: a 1.2 cm sink is not flagged: ${kinds("Crate_Under")}`);
  if (!kinds("Crate_NoHit").includes("floating")) fail(`contact: no support found (cgap=none) falls back to the 15 cm trace: ${kinds("Crate_NoHit")}`);
  if (!kinds("Crate_Big").includes("floating")) fail(`contact: a 1.6 m prop 0.4 m up keeps the old floating bar: ${kinds("Crate_Big")}`);
  const allowed = analyse(records, outText, { allow: [{ match: "^IronNugget_01", kind: "contact", why: "t" }] });
  if (allowed.ranked.some((r) => r.name === "IronNugget_01")) fail("contact: the allowlist does not suppress a contact problem");
  if (parseRow("gap=0.1 cgap=none cspread=0 chits=0/18").cgap !== null) fail("contact: cgap=none parses as a number");
}

// A run that leaves no out.txt says why and where to look (#2301). red-proof: 2026-11-17 with the old one-line message the selftest printed
// "FAILED no-output diagnosis: no test run log line".
function noOutputSelftest(fail) {
  const d = noOutputDiagnosis({ status: null, signal: null, text: "  pool: test only on lf-testbox: exit 1\n  test-e2e: SUMMARY tier=only passed=0 failed=1 total=1 log=tmp/logs/test-1.log\n", outFile: "X/out.txt", root: join(ROOT, "tmp", "no-such-root") }).join("\n");
  if (!d.includes("wrote no X/out.txt")) fail("no-output diagnosis: the missing file is not named");
  if (!/test run log:\s+tmp\/logs\/test-1\.log/.test(d)) fail("no-output diagnosis: no test run log line");
  if (!/server log:\s+none under/.test(d)) fail("no-output diagnosis: no server log line");
  if (!d.includes("10 minute limit")) fail("no-output diagnosis: a kill at the limit is not named");
  if (!/pool:\s+pool: test only on lf-testbox/.test(d)) fail("no-output diagnosis: the pool line is missing");
}

// --world MainWorld: the island's layers at the town bar. red-proof: 2026-11-17 before --world existed `audit placement --world MainWorld --layer
// Place_x.layer` ignored the world, found the layer in no playtest folder and went on; the selftest printed "FAILED island audit: a layer that selects nothing exited 0".
function islandSelftest(fail) {
  if (auditTestArgs({ island: true })[auditTestArgs({ island: true }).indexOf("--world") + 1] !== ISLAND_WORLD) fail("--world MainWorld does not boot the island world");
  if (auditTestArgs().includes(ISLAND_WORLD)) fail("the town audit boots the island");
  const c = islandCircle([{ x: 1000, z: 2000 }, { x: 1040, z: 2030 }]);
  if (c.x !== 1020 || c.z !== 2015 || c.r < 25 + 60) fail(`island door circle ${JSON.stringify(c)}`);
  const run = (...a) => spawnSync(process.execPath, [fileURLToPath(import.meta.url), "placement", ...a], { encoding: "utf8", windowsHide: true, timeout: 60000 });
  const none = run("--world", "MainWorld", "--layer", "Place_no_such_layer.layer");
  if (none.status !== 1 || !/no entity in Place_no_such_layer\.layer/.test(none.stdout)) fail(`island audit: a layer that selects nothing exited ${none.status}: ${none.stdout}`);
  // The test server boots MainWorld alone: with no LF_TestRunner in the island's layers it never runs LF_Test_PlacementAuditTown, so
  // no out.txt is written and the audit waits for the 10 minute kill (2026-11-17, #2394 proof run).
  const runner = readdirSync(islandLayersDir(ROOT)).filter((n) => n.endsWith(".layer")).some((n) => readFileSync(join(islandLayersDir(ROOT), n), "utf8").includes("LF_TestRunnerComponent"));
  if (!runner) fail("island audit: MainWorld_Layers has no LF_TestRunner, so the test server never runs the audit");
  const bad = run("--world", "Elsewhere");
  if (bad.status !== 1 || !/not one it audits/.test(bad.stdout)) fail(`island audit: an unknown world was accepted (${bad.status})`);
}

// --grid (docs/architecture/three-worlds.md): GridWorld at the grid bar. red-proof: 2026-11-16 written before gridBar,
// auditTestArgs({ grid }) and the grid input circle existed: the selftest threw "gridBar is not defined"; then passed.
function gridSelftest(fail) {
  const args = auditTestArgs({ grid: true });
  // GridWorld, or the pack's grid world (a SubScene of it) once a pack cell exists in the tree.
  if (args[args.indexOf("--world") + 1] !== gridWorldFor(ROOT)) fail(`--grid boots ${args[args.indexOf("--world") + 1]}, not ${gridWorldFor(ROOT)}`);
  if (auditTestArgs().includes("Worlds/GridWorld/GridWorld.ent")) fail("the town audit boots GridWorld");
  const gridText = inputText([], [], GRID_CIRCLE);
  if (!gridText.startsWith(`town ${GRID_CIRCLE.x} ${GRID_CIRCLE.z} ${GRID_CIRCLE.r}\n`) || GRID_CIRCLE.x > 112 || GRID_CIRCLE.x < 20) fail(`grid input line: ${gridText}`);
  if (!inputText([]).startsWith(`town ${TOWN.x} `)) fail("the town input line changed");
  const rows = [
    { name: "Floater", layer: "Grid_a.layer", score: 3, problems: [{ kind: "floating", text: "floating 1 m" }, { kind: "tilted", text: "tilted 30 deg" }] },
    { name: "Tilted", layer: "Grid_a.layer", score: 1, problems: [{ kind: "tilted", text: "tilted 30 deg" }, { kind: "overlaps", text: "overlaps X" }, { kind: "odd-scale", text: "scale 1.5" }] },
    { name: "Boxed", layer: "Grid_a.layer", score: 2, problems: [{ kind: "unreachable", text: "unreachable" }] },
  ];
  const kept = gridBar(rows);
  if (kept.map((r) => r.name).join() !== "Floater,Boxed") fail(`grid bar kept ${kept.map((r) => r.name)}`);
  if (kept[0].problems.length !== 1 || kept[0].problems[0].kind !== "floating") fail("the grid bar kept a polish problem on a row it kept");
  if (rows[0].problems.length !== 2) fail("the grid bar rewrote its input");
}

export async function main(argv) {
  const [sub, ...rest] = argv;
  if (sub === "placement") return placement(rest);
  if (sub === "selftest") return selftest();
  console.log("usage: tools\\cli audit placement [--top 40] [--area <name>] [--layer A.layer,B.layer] [--annex|--grid] [--from <out.txt>] [--out dir] [--strict]\n       tools\\cli audit selftest");
  return 1;
}

if (process.argv[1] && resolve(process.argv[1]) === fileURLToPath(import.meta.url)) {
  main(process.argv.slice(2)).then((c) => process.exit(c ?? 0));
}
