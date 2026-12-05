import { readFileSync, existsSync } from "node:fs";
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";
import { arrive, clientBox, sessionDir } from "../session.mjs";

// #2207: `townreach <from> <to>` paths a civilian on the world's navmesh (GM_Eden.nmn on the island) and fails on no path or
// a path over 3 times the straight line (LF_TownReachHarness.c). Run in a `--mission island` session
// (`tools\cli session up --mission island`).
//
//   town-reach                       the acceptance: a reachable marker (a junction of the place's road net) passes and a marker
//                                    outside the map fails. Markers come from the place's dossier; the verb gets x,y,z.
//   town-reach --place <slug>        the real proof `town ready` runs: from the arrival slot's entrance to every other mapped
//                                    slot's entrance, from the place's dossier and approved mapping.
//   town-reach --place <slug> --json   the same, one JSON line `TOWNREACH {...}` at the end for `town ready`.
const ROOT = join(dirname(fileURLToPath(import.meta.url)), "..", "..");
const r1 = (n) => Math.round(n * 10) / 10;
const spec = (p) => `${p.x},${p.y ?? 0},${p.z}`;
const dist = (a, b) => Math.hypot(a.x - b.x, a.z - b.z);

function readPlace(place) {
  const dir = join(ROOT, "docs", "everon", "places", place);
  const dossier = JSON.parse(readFileSync(join(dir, "dossier.json"), "utf8"));
  const mFile = join(dir, "mapping.json");
  return { dossier, mapping: existsSync(mFile) ? JSON.parse(readFileSync(mFile, "utf8")) : null };
}

const OFF_MAP_M = 20000; // the maps are 12.8 km square: 20 km east of any point is outside the world

// Pure: the acceptance's two markers. `reach` is the junction nearest 50..150 m from the first junction (open road); `offmap` is a point
// 20 km east of it, outside the world: no navmesh tile exists there, so the verb must refuse. Geography is no control: a point 40 m, and
// 300 m, past the dossier's shore was still reached (the soldier navmesh wades), and a walker paths to the centre of a warehouse or a church.
export function acceptanceMarkers(dossier) {
  const j = dossier.junctions ?? [];
  if (j.length < 2) throw new Error("the dossier has fewer than two junctions");
  const from = { x: j[0].x, z: j[0].z };
  const far = j.slice(1).map((p) => ({ x: p.x, z: p.z, d: dist(from, p) })).filter((p) => p.d >= 50 && p.d <= 150).sort((a, b) => a.d - b.d)[0];
  if (!far) throw new Error("no junction 50 to 150 m from the first one");
  return { from, reach: far, offmap: { x: r1(from.x + OFF_MAP_M), z: from.z } };
}

// Pure: the board sign's x,y,z in a village's board layer text (`Fit_<place>_board_sign_town_map`), or null.
export function boardSignPoint(layerText) {
  const m = /^\w+ Fit_[\w-]+_board_sign_town_map\b[^\n]*\{([\s\S]*?)\n\}/m.exec(String(layerText ?? ""));
  const c = m && /^ coords (\S+) (\S+) (\S+)/m.exec(m[1]);
  return c ? { x: Number(c[1]), y: Number(c[2]), z: Number(c[3]) } : null;
}

// Pure: the spot a player reads the board from, `metres` in front of the sign (Enfusion yaw: forward is sin, cos in x, z), or null.
// A walker spawned on the sign's own point wedged in its posts (Gravette: 0.5 m in 41 s; the same walk from the road 7 m away arrived).
export function boardFrontPoint(layerText, metres = 2.5) {
  const sign = boardSignPoint(layerText);
  const m = /^\w+ Fit_[\w-]+_board_sign_town_map\b[^\n]*\{([\s\S]*?)\n\}/m.exec(String(layerText ?? ""));
  if (!sign || !m) return null;
  const yaw = /^ angleY (\S+)/m.exec(m[1]);
  const a = yaw ? (Number(yaw[1]) * Math.PI) / 180 : 0;
  return { x: r1(sign.x + Math.sin(a) * metres), y: sign.y, z: r1(sign.z + Math.cos(a) * metres) };
}

// Pure: the survey ids of the buildings a player is never meant to enter (purpose a for sale, c resident, e locked), from purpose.json.
export function lockedBuildings(purpose) {
  return new Set((purpose?.buildings ?? []).filter((b) => ["a", "c", "e"].includes(b.purpose)).map((b) => b.building));
}

// The board sign the village's kit set on the kerb. The board slot's building is often a house with no entrance in the dossier,
// so its point was the house centre: in Levie and Montignac the walker started inside a closed house and never got out.
function boardSign(place) {
  const f = join(ROOT, "addons", "LF_Everon1989", "Worlds", "MainWorld", "MainWorld_Layers", `Place_${place}_board.layer`);
  return existsSync(f) ? boardFrontPoint(readFileSync(f, "utf8")) : null;
}

// Pure: the waypoints a slot's walk goes through, from `reach.json` ({ "<slot>": { "via": [{ x, y, z }], "why": "..." } }): [] for none.
// Where the navmesh's straight route runs into solid walls a player cannot pass, the walk follows the road a player takes (#6971:
// Figari's turf walk stalled in a pocket between two houses' walls, 0.5 m from a wall on three sides at every height).
export function viaOf(reach, slot) {
  const v = reach?.[slot]?.via;
  return (Array.isArray(v) ? v : []).filter((p) => p && Number.isFinite(p.x) && Number.isFinite(p.y) && Number.isFinite(p.z)).map((p) => ({ x: p.x, y: p.y, z: p.z }));
}

// Pure: where a slot's walk starts when `reach.json` names a spot (`"<slot>": { "from": { x, y, z }, "why": "..." }`), or null for the
// arrival building's own point. A walker spawned at a hall's centre sits among its stairs, pillar and furniture and wedges there on
// some runs (Saint-Philippe: the town hall's centre is the staircase; 1 walk in 6 to the market closed 0.9 m of 68.5 in 69 s, #7125).
// A player walks out of the door, so that walk starts outside it. Only the slots that name a start move: a walk to a slot west of the
// hall started from the east door is round the whole building and runs out its time budget.
export function fromOf(reach, slot) {
  const p = reach?.[slot]?.from;
  return p && Number.isFinite(p.x) && Number.isFinite(p.y) && Number.isFinite(p.z) ? { x: p.x, y: p.y, z: p.z } : null;
}

function reachOf(place) {
  const f = join(ROOT, "docs", "everon", "places", place, "reach.json");
  return existsSync(f) ? JSON.parse(readFileSync(f, "utf8")) : {};
}

function lockedOf(place) {
  const f = join(ROOT, "docs", "everon", "places", place, "purpose.json");
  return existsSync(f) ? lockedBuildings(JSON.parse(readFileSync(f, "utf8"))) : new Set();
}

const DOOR_STEP_M = 2.5; // how far outside an entrance-less house's wall the walk aims

// Pure: the point on a footprint outline (corners [[x,z],...]) nearest `from`, then DOOR_STEP_M further toward `from`, or null for no
// outline. A house with no dossier entrance used to be aimed at by its centre, inside a 663 m2 two-floor Figari hall: the walker
// entered by a door and stalled 5 m short of the middle (#6970). Outside its wall is a spot a player stands at to use the door.
export function outsideWall(corners, from, y) {
  const c = Array.isArray(corners) ? corners.filter((p) => Array.isArray(p) && Number.isFinite(p[0]) && Number.isFinite(p[1])) : [];
  if (c.length < 3 || !from) return null;
  let best = null;
  for (let i = 0; i < c.length; i++) {
    const [ax, az] = c[i];
    const [bx, bz] = c[(i + 1) % c.length];
    const dx = bx - ax;
    const dz = bz - az;
    const len2 = dx * dx + dz * dz;
    const t = len2 ? Math.max(0, Math.min(1, ((from.x - ax) * dx + (from.z - az) * dz) / len2)) : 0;
    const px = ax + t * dx;
    const pz = az + t * dz;
    const d = Math.hypot(from.x - px, from.z - pz);
    if (!best || d < best.d) best = { x: px, z: pz, d };
  }
  // Away from the wall toward the start; a start on the outline itself (d 0) steps out along the centre-to-wall line.
  let ux = from.x - best.x;
  let uz = from.z - best.z;
  if (best.d < 0.01) {
    ux = best.x - c.reduce((s, p) => s + p[0], 0) / c.length;
    uz = best.z - c.reduce((s, p) => s + p[1], 0) / c.length;
  }
  const n = Math.hypot(ux, uz) || 1;
  return { x: r1(best.x + (ux / n) * DOOR_STEP_M), y, z: r1(best.z + (uz / n) * DOOR_STEP_M) };
}

// Pure: [{ slot, origin, from, to }] - the arrival slot's entrance to each other mapped slot's entrance (a plot slot uses the plot
// centre; a building with no entrance, the outline point nearest the start, 2.5 m outside it). `board`, when given, is where a
// village's board slot starts (its sign), in place of the board building's point.
export function slotTargets(dossier, mapping, board = null, locked = new Set()) {
  const byId = new Map((dossier.buildings ?? []).map((b) => [b.id, b]));
  // A scout dossier holds freePlots as { plots: [...] } (a count elsewhere); an older one held the bare array.
  const plotList = Array.isArray(dossier.freePlots) ? dossier.freePlots : (dossier.freePlots?.plots ?? []);
  const plots = new Map(plotList.map((p) => [p.id, p]));
  const pointOf = (entry) => {
    const b = entry.building ? byId.get(entry.building) : null;
    if (b) {
      const e = (b.entrances ?? []).find((x) => x.side === "front") ?? (b.entrances ?? [])[0];
      return e ? { x: e.x, y: e.y, z: e.z } : { x: b.x, y: b.y, z: b.z };
    }
    const p = entry.plot ? plots.get(entry.plot) : null;
    // A scout plot has no y but its ground range: aim at the ground's middle, not y 0 (the Chotain turf walker stalled 20 m into
    // an 85 m walk toward a point 118 m under it, and reached the same plot at y 118, 2026-12-04).
    const gy = p && p.ground && Number.isFinite(p.ground.min) && Number.isFinite(p.ground.max) ? Math.round(((p.ground.min + p.ground.max) / 2) * 10) / 10 : 0;
    return p ? { x: p.x, y: p.y ?? gy, z: p.z } : null;
  };
  const slots = Object.entries(mapping?.slots ?? {});
  // The walk starts at the arrival slot (Saint-Philippe); a village has none, so it starts at the town board on the green, then the first slot with a point.
  const origin = ["arrival", "board"].map((id) => slots.find(([sid]) => sid === id)).find((s) => s && pointOf(s[1])) ?? slots.find(([, e]) => pointOf(e));
  let from = origin ? pointOf(origin[1]) : null;
  // Only a board building with no entrance (whose point is its centre, inside the house) starts at the sign: in Meaux the walker
  // wedged between the sign, its bench and the kiosk and moved 1 m, where the kiosk's entrance walked every slot.
  const originBuilding = origin && origin[1].building ? byId.get(origin[1].building) : null;
  // A board house locked to players (Tyrone b01, a resident home) has a door the walker cannot use: from its entrance a 10 m hop to the
  // road walked 5.3 m and closed 0 m, while the same walks from the road arrived (2026-12-04). That door is no place a player stands.
  if (from && board && origin[0] === "board" && originBuilding && (!(originBuilding.entrances ?? []).length || locked.has(originBuilding.id))) from = { x: board.x, y: board.y, z: board.z };
  if (!from) throw new Error("the mapping has no arrival or board slot with an entrance");
  return slots.filter(([id]) => id !== origin[0]).map(([id, e]) => {
    let to = pointOf(e);
    const b = e.building ? byId.get(e.building) : null;
    if (to && b && !(b.entrances ?? []).length) to = outsideWall(b.footprint?.corners, from, b.y) ?? to;
    return { slot: id, origin: origin[0], from, to };
  }).filter((t) => t.to);
}

// Pure: the layer entity the player stands at before a village's walks, or null when the walk starts where the player arrives.
// The server runs no AI far from every player: with the player kilometres away in Saint-Philippe a village walker moved 0 m in
// 12 s toward every slot, and the same walks from the board moved once the player stood there (2026-12-03, village-navmesh).
export function observerStand(place, targets) {
  const origin = targets[0]?.origin;
  if (!origin || origin === "arrival") return null;
  // Layer entity names carry underscores where the place slug has dashes (`Fit_saint_philippe_districts_house_Place`), and the harness refuses a dash.
  const name = String(place).replace(/-/g, "_");
  if (origin === "board") return `Fit_${name}_board_sign_town_map`;
  return `Fit_${name}_${origin}_Place`;
}

async function run(args) {
  const h = await import("../harness.mjs");
  const dir = sessionDir();
  const on = (n, s, timeout) => {
    h.setBoxes([clientBox(dir, n)]);
    const r = h.sendCommand(s, timeout);
    console.log(`client ${n}: ${r.line.replace(/^\d+ /, "")} -> ${r.status} ${r.detail}`);
    return r;
  };
  const wait = (ms) => Atomics.wait(new Int32Array(new SharedArrayBuffer(4)), 0, 0, ms);
  const pi = args.indexOf("--place");
  const place = pi >= 0 ? args[pi + 1] : null;
  const asJson = args.includes("--json");
  // The walk's budget grows with the distance (LF_TownReachHarness: up to 120 s, plus up to 12 s of navmesh wait).
  const reach = (from, to) => on(1, { verb: "townreach", words: [spec(from), spec(to)] }, 150000);

  arrive(on, 1, wait);
  wait(8000);
  const fails = [];
  const results = [];
  if (place) {
    const { dossier, mapping } = readPlace(place);
    const targets = slotTargets(dossier, mapping, boardSign(place), lockedOf(place));
    if (!targets.length) fails.push(`${place}: no mapped slot besides arrival to walk to`);
    const stand = observerStand(place, targets);
    if (stand) {
      const st = on(1, { verb: "stand", entityName: stand }, 30000);
      if (st.status !== "ok") fails.push(`${place}: could not stand at ${stand} to watch the walks: ${st.detail}`);
      wait(10000);
    }
    const reachJson = reachOf(place);
    // `--only a,b` walks just those slots; `--repeat N` walks each N times (a flaky walk shows as one failure among N).
    const oi = args.indexOf("--only");
    const only = oi >= 0 ? String(args[oi + 1]).split(",") : null;
    const ri = args.indexOf("--repeat");
    const repeat = ri >= 0 ? Math.max(1, Number(args[ri + 1]) || 1) : 1;
    const picked = only ? targets.filter((t) => only.includes(t.slot)) : targets;
    if (only && !picked.length) fails.push(`${place}: no mapped slot named ${only.join(",")}`);
    const walks = [];
    for (const t of picked) for (let k = 0; k < repeat; k++) walks.push(t);
    for (const t of fails.length ? [] : walks) {
      // A slot with waypoints is walked leg by leg; the first failed leg is the slot's result.
      const pts = [fromOf(reachJson, t.slot) ?? t.from, ...viaOf(reachJson, t.slot), t.to];
      let r = null;
      for (let i = 0; i + 1 < pts.length; i++) {
        r = reach(pts[i], pts[i + 1]);
        if (r.status !== "ok") {
          if (pts.length > 2) r = { ...r, detail: `leg ${i + 1} of ${pts.length - 1}: ${r.detail}` };
          break;
        }
      }
      results.push({ slot: t.slot, ok: r.status === "ok", detail: r.detail });
      if (r.status !== "ok") fails.push(`${place}.${t.slot}: ${r.detail}`);
    }
  } else {
    const m = acceptanceMarkers(readPlace("saint-philippe").dossier);
    const ok = reach(m.from, m.reach);
    results.push({ slot: "reachable-marker", ok: ok.status === "ok", detail: ok.detail });
    if (ok.status !== "ok") fails.push(`a reachable marker ${r1(dist(m.from, m.reach))} m away did not pass: ${ok.status} ${ok.detail}`);
    const bad = reach(m.from, m.offmap);
    results.push({ slot: "offmap-marker", ok: bad.status !== "ok", detail: bad.detail });
    if (bad.status === "ok") fails.push(`a marker outside the map passed: ${bad.detail}`);
    else if (!/noreach|navmesh/.test(bad.detail)) fails.push(`the off-map marker failed for the wrong reason: ${bad.detail}`);
  }
  for (const f of fails) console.log(`FAIL  ${f}`);
  if (asJson) console.log(`TOWNREACH ${JSON.stringify({ place, pass: !fails.length, results })}`);
  console.log(fails.length ? "town-reach: FAIL" : `town-reach: PASS (${results.length} walk(s))`);
  return fails.length ? 1 : 0;
}

export default {
  name: "town-reach",
  usage: "town-reach [--place <slug> [--only <slot>[,<slot>]] [--repeat N]] [--json]   (run in a --mission island session)",
  run: (ctx) => run(ctx?.args ?? process.argv.slice(2)),
};
