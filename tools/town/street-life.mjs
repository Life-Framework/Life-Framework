// tools/town/street-life.mjs - `tools\cli town street-life <place> [--dry] [--no-audit]`: fit the `street-life` outposts slot (#3360):
// benches, street bins, flower boxes and washing lines on the residential houses the slot's mapping names.
//
// Reads  docs/everon/places/<place>/mapping.json (slot `street-life`: `drops: [{ place, building }]`) and each drop place's dossier.json.
// Writes addons/LF_Everon1989/Worlds/MainWorld/MainWorld_Layers/Place_<place>_street-life.layer, tools/town/claims/<place>-street-life.json.
//
// No coordinate is typed. A prop on a wall (bench, bin, flower box) is one kit row a metre outside the footprint on the entrance side,
// which the same offline seat `town drops` uses slides onto the host's real wall, back to it. A washing line stands free in the yard
// behind the house, along the back wall. A spot passes when it keeps clear of every door (1.4 m), of the carriageway of every road
// and of the props already placed on that house; the first sideways offset along the wall that passes wins.
import { spawnSync } from "node:child_process";
import { existsSync, mkdirSync, readFileSync, writeFileSync } from "node:fs";
import { dirname, join, relative, resolve } from "node:path";
import { fileURLToPath } from "node:url";
import { frameOf, gameVfsSync } from "../lib/height-frame.mjs";
import { CLAIMS_DIR,LAYER_DIR, claimNameOf, layerNameOf } from "./check.mjs";
import { dropKit, DROP_KITS } from "./drops.mjs";
import { planFitSeated } from "./fit.mjs";
import { checkMapping, loadTemplate } from "./map.mjs";
import { distToLine, ROAD_HALF } from "./parked-cars.mjs";
import { shellReader } from "./seat.mjs";
import { pinFileOf, pinKey, readPins, writePins } from "./terrain.mjs";

export const help = "street-life <place> [--dry] [--no-audit] [--terrain]   (--terrain probes the ground under the benches and keeps it in tools/town/terrain/<place>-street-life.json) the street-life outposts slot: benches, bins, flower boxes and washing lines on the residential houses the mapping names; writes the layer and the claim";

const ROOT = resolve(dirname(fileURLToPath(import.meta.url)), "..", "..");
const SLUG_RX = /^[a-z0-9][a-z0-9-]*$/;
export const SLOT = "street-life";
const r3 = (n) => Math.round(n * 1000) / 1000;

// The props: a vanilla street prop (or the bench's `LF_Seat_*` wrapper that makes it sittable). `wall`: stands against the house wall;
// `gap`: the least distance to anything else already on the house; `lift`: metres over the dossier's floor height.
// A kit names a source file in the repo, and a vanilla prop must appear in it or its `also` list: the clinic furniture prefab holds the bin and the flower box, the village dressing layer the clothesline.
const VANILLA_SOURCE = "addons/LF_Everon1989/Prefabs/Buildings/Clinic/Furniture/Clinic_furniture_01.et";
const VANILLA_ALSO = ["addons/LF_Everon1989/Worlds/Everon1989Town/Everon1989Town_Layers/Village_Dressing.layer"];
export const PROPS = {
  bench: { prefab: "{BE839ACB6CB2726A}Prefabs/Props/Seats/LF_Seat_BenchStreet_01_green.et", source: "addons/LifeFramework/Prefabs/Props/Seats/LF_Seat_BenchStreet_01_green.et", wall: true, gap: 1.6, ground: true, optional: true },
  "bench-red": { prefab: "{24388E37E11BA18F}Prefabs/Props/Seats/LF_Seat_BenchStreet_01_red.et", source: "addons/LifeFramework/Prefabs/Props/Seats/LF_Seat_BenchStreet_01_red.et", wall: true, gap: 1.6, ground: true, optional: true },
  bin: { prefab: "{32CDE9FE3FB35D51}Prefabs/Props/Garbage/Bins/BinStreet_01.et", source: VANILLA_SOURCE, wall: true, gap: 0.9, cls: "SCR_DestructibleEntity" },
  flowers: { prefab: "{06ABA7878E8CC278}Prefabs/Props/Decorations/Flowerpots/FlowerpotStreet_01/FlowerpotStreet_01_rect_long_begonia_red.et", source: VANILLA_SOURCE, wall: true, gap: 1.2, cls: "SCR_DestructibleEntity", ground: true, optional: true, half: 0.5, out: 0.15 },
  line: { prefab: "{801E1CA69F368C44}Prefabs/Structures/Civilian/ClotheslineFrame_01.et", source: VANILLA_SOURCE, wall: false, gap: 2.5, rear: 3.2, doors: true, half: 1.2, optional: true },
  // The vanilla street lamp of the village dressing layer: free-standing in the front yard, on probed level ground, clear of doors and of the next house.
  lamp: { prefab: "{0E3533EE196F01EC}Prefabs/Structures/Infrastructure/Lamps/LampStreet_E_01/LampStreet_E_01_6m.et", source: VANILLA_SOURCE, wall: false, gap: 3, rear: 2.5, doors: true, ground: true, rotate: false, half: 0.3, near: 6, optional: true },
};

// One house, its props in order, per place. A bench and a bin sit at the door, flower boxes under the front windows, a washing line behind.
// A home the mapping names that is not listed here gets DEFAULT_PLAN (a refit of a listed house never changes).
export const PLANS = {
  "saint-philippe": {
    // Each house also gets the yard lamp (#6080): the six houses had none, so the benches and bins stood in the dark at 22:00.
    // A lamp with no clear spot is skipped like any optional prop.
    b10: ["bench", "bin", "lamp"],
    b09: ["bench-red", "bin", "flowers", "lamp"],
    b16: ["bench", "flowers", "lamp"],
    b17: ["bench", "bin", "lamp"],
    b50: ["flowers", "line", "lamp"],
    b47: ["bin", "flowers", "line", "lamp"],
  },
  // The default plan minus the props the island placement audit refused on the real ground (#6152): a bin sunk 0.23 m into the
  // slope at b04 and floating 0.15 m at b43, a flower box on the sack pile at b04, a bench through the fence at b43, and the
  // b03 lamp on the asphalt apron (a RELATIVE_Y lamp reads y over the bare terrain, the asphalt prop sits above it).
  montignac: {
    b03: ["bench", "bin", "flowers"],
    b04: ["bench", "lamp"],
    b14: ["bench", "flowers", "lamp"],
    b26: ["bench", "bin", "flowers", "lamp"],
    b43: ["flowers", "lamp"],
  },
  // Meaux (#6170): the default plan minus the b21 and b23 flower boxes, which the strict island audit found standing through the
  // house wall (b21) and the brick wall beside it (b23); b29's box already finds no clear spot on its steps.
  meaux: {
    b10: ["bench", "bin", "flowers", "lamp"],
    b21: ["bench", "bin", "lamp"],
    b22: ["bench", "bin", "flowers", "lamp"],
    b23: ["bench", "bin", "lamp"],
    b29: ["bench", "bin", "lamp"],
  },
  // Levie (#6188): the default plan minus what the strict island audit refused on the real ground: the b24 flower box stood through
  // the wooden wall beside the house, its bin floated 0.48 m over the slope, and the b25 yard lamp stood 0.35 m in a fence gate's swing.
  levie: {
    b25: ["bench", "bin", "flowers"],
    b24: ["bench", "lamp"],
    b32: ["bench", "bin", "flowers", "lamp"],
    b34: ["bench", "bin", "flowers", "lamp"],
    b51: ["bench", "bin", "flowers", "lamp"],
  },
  // The default plan minus the b19 bench and flower box, which the island audit found standing through the house wall and the
  // brick fence beside it (#6205): b19 keeps its bin and yard lamp.
  chotain: {
    b06: ["bench", "bin", "flowers", "lamp"],
    b07: ["bench", "bin", "flowers", "lamp"],
    b14: ["bench", "bin", "flowers", "lamp"],
    b17: ["bench", "bin", "flowers", "lamp"],
    b19: ["bin", "lamp"],
  },
  // Gravette (#6805): the default plan minus the b03 bench and flower box, which the strict island audit found standing through the
  // brick gate of the house beside it and in its door swing (0.25 m and 0.2 m): b03 keeps its bin and yard lamp.
  gravette: {
    b03: ["bin", "lamp"],
    b07: ["bench", "bin", "flowers", "lamp"],
    b14: ["bench", "bin", "flowers", "lamp"],
  },
  // Villeneuf (#6878): the default plan minus what the strict island audit warned on: the b15 bench stood through a wooden wall and
  // its flower box through the house wall, and the b10 bin sat 0.17 m sunk into the slope, and the b08 bin has no wall to stand against. b15 keeps its bin and yard lamp, b10 its
  // bench, flower box and lamp.
  villeneuf: {
    b02: ["bench", "bin", "flowers", "lamp"],
    b08: ["bench", "flowers", "lamp"],
    b10: ["bench", "flowers", "lamp"],
    b15: ["bin", "lamp"],
  },
  // Figari (#6865): the default plan minus the b03 bench, which the strict island audit found standing through the brick wall
  // beside the house, and the b03 yard lamp, which stood 0.18 m in the asphalt apron: b03 keeps its bin and flower box. The b13 bench
  // had no reachable spot in an island session (island-actions: no line of sight to its Sit row), so b13 keeps bin, flowers and lamp.
  figari: {
    b03: ["bin", "flowers"],
    b04: ["bench", "bin", "flowers", "lamp"],
    b05: ["bench", "bin", "flowers", "lamp"],
    b13: ["bin", "flowers", "lamp"],
  },
  // Tyrone (#6803): the default plan minus what the strict island audit warned on: the b02 flower box overlapped its bench by 9 cm
  // (both lay inside the shop-lane box of the house) and the b08 yard lamp stood 0.27 m in an entry platform block. The b02 bench
  // also stood behind the island's elder bushes at 22:00 (the look showed only leaves), so b02 keeps its bin and lamp.
  tyrone: {
    b02: ["bin", "lamp"],
    b03: ["bench", "bin", "flowers"],
    b08: ["bench", "bin", "flowers"],
    b10: ["bench", "flowers", "lamp"],
  },
  // Morton (#6920): the default plan minus what the strict island audit warned on: the b19 bench stood through the house beside it
  // (21 cm, and its flower box then took the same spot), and at b02 the flower box clipped a TrashBin_02 and the bin sat 0.2 m sunk
  // into the slope. b19 keeps its bin and yard lamp, b02 its bench and lamp.
  morton: {
    b02: ["bench", "lamp"],
    b09: ["bench", "bin", "flowers", "lamp"],
    b10: ["bench", "bin", "flowers", "lamp"],
    b19: ["bin", "lamp"],
  },
  // Entre-Deux (#7036): the default plan minus what the strict island audit warned on or found no spot for: the b24 bench and flower
  // box stood through the town hall b23's wall (the two houses share a lane), so b24 keeps its bin (its lamp finds no clear spot); the b11 bin
  // sat 0.8 m sunk into the slope and its bench has no level ground by the steps; b08 has no level ground for a bench or box.
  "entre-deux": {
    b08: ["bin", "lamp"],
    b11: ["lamp"],
    b18: ["bench", "bin", "flowers", "lamp"],
    b24: ["bin"],
  },
  // Le Moule (#6934): the default plan minus what the island placement gate refused on the real ground: the b01 flower box overlapped
  // its bench by 9 cm, the b04 bin sat 0.39 m sunk into the slope and its flower box clipped a TrashBin_02, and at b06 the bench stood
  // through a fence and the house wall, its bin floated 0.43 m and its flower box sank 4.4 cm, so b06 goes without. Each bench keeps a
  // yard lamp within 6 m (the lamp's `near`), so it stands in the lamp's pool at 22:00.
  lemoule: {
    b01: ["bench", "bin", "lamp"],
    b04: ["bench", "lamp"],
    b06: [],
  },
  // Étoupe (#7086): the default plan minus what the strict island audit refused on the real ground: the b10 bench stood 0.35 m in the
  // swing of a metal gate, the b17 bin sat 0.24 m sunk into the slope, and the b44 flower box overlapped the bench by 10 cm. The b10 and
  // b44 yard lamps and the b17 flower box find no clear spot (steps, no wall), so b10 and b44 benches/bins read dark at 22:00 (night-fronts follow-up).
  etoupe: {
    b10: ["bin", "flowers", "lamp"],
    b17: ["bench", "flowers", "lamp"],
    b44: ["bench", "bin", "lamp"],
  },
  // Lamentin (#6955): the default plan minus what the strict island audit warned on at b06: the bench stood through the house wall and
  // clipped a TrashBin_02, the bin sat 0.2 m sunk into the slope. the b06 flower box then clipped the same bin and wall. b06 goes without (a lone yard lamp would stand 9 m off the house with nothing to light, its 25 m wall leaves no clear spot). b01 has no wall for a bin.
  lamentin: {
    b01: ["bench", "flowers", "lamp"],
    b04: ["bench", "bin", "flowers", "lamp"],
    b06: [],
  },
  // Durras (#7135): the default plan minus what the strict island audit warned on: the b05 bench stood 0.59 m in the swing of a door
  // (its yard lamp then stood 0.18 m in the asphalt apron, so b05 keeps its bin and flower box), and the b04 yard lamp finds no clear spot (steps, the carriageway of r18), so the
  // b04 bench has no lamp within 6 m and is dropped with it; b04 keeps its bin and flower box. The b12 bench sat 3 cm in the slope (LIFTS).
  durras: {
    b04: ["bin", "flowers"],
    b05: ["bin", "flowers"],
    b12: ["bench", "bin", "flowers", "lamp"],
  },
  // Laruns (#7034): the default plan minus what the strict island audit warned on at b06: the bench and flower box stood through
  // the hall b04's wall (the two houses share a lane), so b06 keeps its bin. b11's yard lamp finds no clear spot (both lanes are
  // carriageway), so its bench reads dark at 22:00 (follow-up).
  laruns: {
    b05: ["bench", "bin", "flowers", "lamp"],
    b06: ["bin"],
    b11: ["bench", "bin", "flowers"],
  },
};

// A bench lifted over its probed ground (metres), keyed `<place>:<building>:<kind>`, where the island gate's contact check found it
// sunk into a slope: the probe takes the highest of five points, the audit judges a 3x3 footprint.
export const LIFTS = {
  "durras:b12:bench": 0.029,
};

// A village home with no plan of its own: a bench and a bin at the door, flower boxes under the front wall and a lamp in the yard.
// Every prop of it is optional (a house with no clear wall for one just goes without), and the same door, carriageway and
// neighbour rules as a listed house apply. A building that is no home gets no plan.
export const DEFAULT_PLAN = ["bench", "bin", "flowers", "lamp"];

// Pure: { kinds, dflt } for one building of a place; { why } when the building cannot hold street life.
export function planFor(place, building, plans = PLANS) {
  const own = plans[place]?.[building.id];
  if (own) return { kinds: own, dflt: false };
  if (!building.home || building.ruin) return { why: `${building.id} is no home (type ${building.type ?? "unknown"}); street life goes on a lived-in house` };
  return { kinds: DEFAULT_PLAN, dflt: true };
}

const SIDEWAYS = [null, 0.5, -0.5, 0.75, -0.75, 0.3, -0.3, 0.9, -0.9, 0.15, -0.15];
const LINE_SIDEWAYS = [0, 0.5, -0.5, 1, -1, 1.5, -1.5, 2, -2]; // a washing line also slides along the back wall to clear a door's swing (b50 stood 0.12 m in one, #3888)
const DOOR_CLEAR = 1.4;
// A bench stands on the ground the server probed (one vertical ray from just above its seat height at five points of its
// footprint: the middle, each end of the seat, front and back), not on the dossier's floor height of the house. It is refused
// where the ground under it spans more than SLOPE_MAX (a slope or a step under one leg), or where it lies STEP_MAX from the
// house floor (the stairs of the entrance), and the next sideways offset along the wall is tried.
const BENCH_HALF = 0.8; // metres from the middle to each end of the seat
const BENCH_DEPTH = 0.12; // metres from the middle to the front and back edge
// What a prop must not stand on: the probe's ray lands on a pile, a log stack or a crate beside the house, not on the ground (#3880:
// the b17 bench stood on WoodPile_02_B). The hit name of each probed point is kept in the pin file beside its height.
export const HIT_BAD = /pile|log|stack|crate|pallet|barrel|firewood|timber|plank|cart|truck|car_|vehicle/i;
export const hitBlocks = (hits) => hits.map((h) => String(h ?? "")).find((h) => HIT_BAD.test(h)) ?? null;
const SLOPE_MAX = 0.13;
const STEP_MAX = 0.2;
const RAY_UP = 0.8;
const RAY_DOWN = 2.5;
const DOOR_NEAR = 6; // metres: the doors kept in the pin file around a probed point
const DOOR_SWING = 1.8; // metres from a door leaf's middle: a bench point nearer than this stands in its arc

// The five points of a bench's footprint, rounded as the pin file keys them. yaw: the row's angleY in degrees.
export function benchPoints(x, z, yaw, half = BENCH_HALF) {
  const a = (yaw * Math.PI) / 180;
  const f = [Math.sin(a), Math.cos(a)];
  const s = [Math.cos(a), -Math.sin(a)];
  const at = (u, v) => [r3(x + s[0] * u + f[0] * v), r3(z + s[1] * u + f[1] * v)];
  return [at(0, 0), at(half, 0), at(-half, 0), at(0, BENCH_DEPTH), at(0, -BENCH_DEPTH)];
}

// Pure: the ground heights under a bench. { y } when it can stand there, { why } when not.
export function benchGround(heights, seatY) {
  const top = Math.max(...heights);
  const low = Math.min(...heights);
  if (top - low > SLOPE_MAX) return { why: `the ground under it spans ${r3(top - low)} m` };
  if (Math.abs(top - seatY) > STEP_MAX) return { why: `the ground is ${r3(top - seatY)} m from the house floor (steps)` };
  return { y: r3(top) };
}
const ROAD_CLEAR = ROAD_HALF + 0.4;
// The game's own prefab text, for the vanilla props' sources and inherited component GUIDs; null when no game install is readable.
async function gameReader() {
  try {
    const vfs = await (await import("../lib/game-prefab.mjs")).gameVfs();
    return (rel) => (vfs.exists(rel) ? vfs.readTextFile(rel) : null);
  } catch {
    return null;
  }
}
const readJson = (f, what) => {
  if (!existsSync(f)) throw new Error(`no ${what}: ${f} does not exist`);
  return JSON.parse(readFileSync(f, "utf8"));
};

// Pure: why a placed spot is refused, or null. `others`: [{ x, z, gap }] already on this house.
export function refuse(x, z, gap, building, roads, others) {
  for (const e of building.entrances ?? []) if (Math.hypot(e.x - x, e.z - z) < DOOR_CLEAR) return "in a doorway";
  for (const r of roads) if ((r.points ?? []).length > 1 && distToLine(x, z, r.points) < ROAD_CLEAR) return `on the carriageway of ${r.id}`;
  for (const o of others) if (Math.hypot(o.x - x, o.z - z) < Math.max(gap, o.gap)) return "too close to another prop";
  return null;
}

// Pure: true when (x, z) is inside a building's footprint polygon or within `margin` of its edge. The first washing line of b50 stood inside
// the neighbouring house b44: the yard behind a house can belong to another one (#3888).
export function nearFootprint(x, z, corners, margin) {
  if (!Array.isArray(corners) || corners.length < 3) return false;
  let inside = false;
  for (let i = 0, j = corners.length - 1; i < corners.length; j = i++) {
    const [xi, zi] = corners[i];
    const [xj, zj] = corners[j];
    if (zi > z !== zj > z && x < ((xj - xi) * (z - zi)) / (zj - zi) + xi) inside = !inside;
  }
  return inside || distToLine(x, z, [...corners, corners[0]]) < margin;
}

// One prop's plan on one house: the first sideways offset that seats on the wall and passes `refuse`.
// `pins`: { points: { "x,z": ground y } } for the ground props; a point it lacks goes into `need` ([x, z, rayFromY]) and the prop is
// reported pending, so one probe boot answers every candidate of every bench.
// `provisional` (a dry run with no probe): a spot whose ground is not probed yet is returned as planned, `unprobed`, instead of pending.
async function planProp({ kind, building, dossier, root, shell, readGame, others, pins = null, need = null, provisional = false }) {
  const prop = PROPS[kind];
  DROP_KITS[`street-${kind}`] = { prefab: prop.prefab, source: prop.source };
  const template = { schema: 1, kind: "drops", slots: [{ id: SLOT, required: false, kit: `street-${kind}`, host: "building", needs: { interior: "optional" }, places: [] }] };
  const mapping = { schema: 1, template: template.kind, place: dossier.place.slug, slots: { [SLOT]: { building: building.id } } };
  // A bench tries the entrance wall first, then the two side walls and the back one, when the ground at the door is a slope or stairs.
  const turns = prop.ground ? [0, 1, 3, 2] : [prop.wall ? 0 : 2];
  const cands = turns.flatMap((t) => (prop.wall ? SIDEWAYS : prop.doors ? LINE_SIDEWAYS : [0, 0.5, -0.5]).map((s) => [t, s]));
  const refusals = {};
  for (const [turn, sideways] of cands) {
    const { id, kit } = dropKit(building, SLOT, sideways, 0, turn, `street-${kind}`);
    kit.source.also = VANILLA_ALSO;
    const row = kit.rows[0];
    if (!prop.wall) {
      // A washing line: further out into the yard, on the ground, its length along the back wall.
      const [ox, oy, oz] = row.offset;
      const k = (Math.hypot(ox, oz) + prop.rear) / Math.hypot(ox, oz);
      row.offset = [r3(ox * k), oy, r3(oz * k)];
      row.verb = "on floor";
      row.tags = [];
      delete row.wall;
    }
    kit.anchoring.footprint = { source: "rows", min: [row.offset[0], row.offset[2]], max: [row.offset[0], row.offset[2]] };
    const opts = { place: dossier.place.slug, slot: SLOT, dossier, mapping, template, kits: { [kit.kit]: kit }, skipClaims: true, fetch: false };
    const plan = await planFitSeated(opts, { root, readGame, shell });
    if (!plan.ok) {
      refusals[plan.errors?.[0] ?? "refused"] = 1;
      continue;
    }
    const e = plan.ents.rowEnts[0];
    if (!e) {
      refusals["left out"] = 1;
      continue;
    }
    if (prop.wall && !plan.seat?.rows?.[0]?.wall) {
      refusals["no wall to sit on"] = 1;
      continue;
    }
    const why = refuse(e.coords[0], e.coords[2], prop.gap, building, dossier.roads ?? [], others);
    if (why) {
      refusals[why] = 1;
      continue;
    }
    // A yard lamp lights its house's bench: one that lands on another wall of a long house leaves the bench dark at 22:00 (Morton's
    // stood 18 m away, #7008). Only a spot within `near` metres of the bench passes; none means the lamp is left out like any optional prop.
    if (prop.near) {
      const bench = others.find((o) => o.kind === "bench" || o.kind === "bench-red");
      if (bench && Math.hypot(bench.x - e.coords[0], bench.z - e.coords[2]) > prop.near) {
        refusals["far from the bench"] = 1;
        continue;
      }
    }
    if (prop.wall) {
      const a = (e.yaw * Math.PI) / 180;
      const out = prop.out ?? 0.05; // a long planter needs more than the bench's 5 cm: b16's stood through the house wall (#3888)
      e.coords = [r3(e.coords[0] + Math.sin(a) * out), e.coords[1], r3(e.coords[2] + Math.cos(a) * out)];
      if (prop.ground && need) {
        const pts = benchPoints(e.coords[0], e.coords[2], e.yaw, prop.half);
        const hs = pts.map((q) => pins?.points?.[pinKey(q[0], q[1])]);
        // A point with a height but no recorded hit is probed again: the hit name is what tells a pile from the ground.
        const unknown = pts.map((q, i) => !Number.isFinite(hs[i]) || pins?.hits?.[pinKey(q[0], q[1])] === undefined);
        if (unknown.some(Boolean)) {
          pts.forEach((q, i) => {
            if (unknown[i]) need.push([q[0], q[1], e.coords[1] + RAY_UP]);
          });
          if (provisional) return { ok: true, e, kind, building: building.id, gap: prop.gap, unprobed: true };
          continue;
        }
        const bad = hitBlocks(pts.map((q) => pins.hits[pinKey(q[0], q[1])]));
        if (bad) {
          refusals["it would stand on " + bad] = 1;
          continue;
        }
        const door = (pins?.doors ?? []).find((d) => pts.some((q) => Math.hypot(q[0] - d[0], q[1] - d[1]) < DOOR_SWING));
        if (door) {
          refusals["in a door's swing"] = 1;
          continue;
        }
        const g = benchGround(hs, e.coords[1]);
        if (g.why) {
          refusals[g.why] = 1;
          continue;
        }
        e.coords = [e.coords[0], r3(g.y + (LIFTS[`${dossier.place.slug}:${building.id}:${kind}`] ?? 0)), e.coords[2]];
      }
    } else {
      // Along the back wall: the row's facing is away from the house, the frame's long side is across it.
      if (prop.rotate !== false) e.yaw = r3(((e.yaw + 90 + 540) % 360) - 180);
      // The island's door leaves (the back and side doors the dossier lacks): the frame's two ends and its middle stay out of every swing.
      if (prop.doors && need) {
        const pts = benchPoints(e.coords[0], e.coords[2], e.yaw, prop.half);
        const unknown = pts.some((q) => !Number.isFinite(pins?.points?.[pinKey(q[0], q[1])]) || pins?.hits?.[pinKey(q[0], q[1])] === undefined);
        if (unknown) {
          for (const q of pts) need.push([q[0], q[1], e.coords[1] + RAY_UP]);
          if (provisional) return { ok: true, e, kind, building: building.id, gap: prop.gap, unprobed: true };
          continue;
        }
        if (prop.ground) {
          // A free-standing ground prop (the lamp) stands on the probed ground, not on a pile, and not on a slope or the stairs.
          const bad = hitBlocks(pts.map((q) => pins.hits[pinKey(q[0], q[1])]));
          if (bad) {
            refusals["it would stand on " + bad] = 1;
            continue;
          }
          const g = benchGround(pts.map((q) => pins.points[pinKey(q[0], q[1])]), e.coords[1]);
          if (g.why) {
            refusals[g.why] = 1;
            continue;
          }
          e.coords = [e.coords[0], g.y, e.coords[2]];
        }
        const other = (dossier.buildings ?? []).find((o) => pts.some((q) => nearFootprint(q[0], q[1], o.footprint?.corners, 0.5)));
        if (other) {
          refusals[`inside the footprint of ${other.id}`] = 1;
          continue;
        }
        if ((pins?.doors ?? []).some((d) => pts.some((q) => Math.hypot(q[0] - d[0], q[1] - d[1]) < DOOR_SWING))) {
          refusals["in a door's swing"] = 1;
          continue;
        }
      }
    }
    return { ok: true, e, kind, building: building.id, gap: prop.gap };
  }
  if (need?.length && (prop.ground || prop.doors)) return { ok: false, pending: true, kind, building: building.id, why: "ground heights not probed yet" };
  return { ok: false, kind, building: building.id, why: Object.keys(refusals).join("; ") };
}

// The layer text without its bench entities (each entity is one block that starts at a line with no leading space).
export function withoutBenches(text) {
  return text
    .split("\n")
    .reduce((blocks, line) => {
      if (!line.startsWith(" ") && !line.startsWith("}") && line.trim()) blocks.push([]);
      if (blocks.length) blocks[blocks.length - 1].push(line);
      else blocks.push([line]);
      return blocks;
    }, [])
    .filter((b) => !/^\w+ Fit_\w+_(bench|flowers|lamp)\w*_b\d+ /.test(b[0]))    .map((b) => b.join("\n"))
    .join("\n");
}

// The ground under every point in `need` ([x, z, rayFromY]): one boot of the island's test server, one vertical ray each. The
// answer is the higher of the hit point and the terrain under it (the terrain is not on every trace layer, as RayLine says). The
// bench rows of the slot's layer on disk are taken out for the probe and put back, so a ray never lands on the bench it replaces.
async function probeGround(root, place, need, layerName) {
  const audit = await import("../../agent-box/place-audit.mjs");
  const { parseRays } = await import("../place/place.mjs");
  const pts = [...new Map(need.map((n) => [pinKey(n[0], n[1]), n])).values()];
  const extra = pts.map((q, i) => `ray g${i} ${q[0]} ${r3(q[2])} ${q[1]} ${q[0]} ${r3(q[2] - RAY_UP - RAY_DOWN)} ${q[1]}`);
  const layerFile = join(root, LAYER_DIR, layerName);
  const before = existsSync(layerFile) ? readFileSync(layerFile, "utf8") : null;
  if (before != null) writeFileSync(layerFile, withoutBenches(before));
  let run;
  try {
    run = audit.measureTown(audit.auditRecords({ layers: [layerName], island: true }), { island: true, extra, preferLocal: true, log: console.log });
  } finally {
    if (before != null) writeFileSync(layerFile, before);
  }
  if (run.outText == null) throw new Error("the island's test server wrote no measurements (lines above)");
  const rays = parseRays(run.outText).rays;
  const points = {};
  const hits = {};
  const missing = [];
  pts.forEach((q, i) => {
    const r = rays.get(`g${i}`);
    const y = Math.max(Number.isFinite(r?.p?.[1]) ? r.p[1] : -1e9, Number.isFinite(r?.sy) ? r.sy : -1e9);
    if (y > -1e8) {
      points[pinKey(q[0], q[1])] = r3(y);
      // The ray's own hit counts as the ground only when it is the higher one: the terrain wins over a lower prop, so it has no name.
      hits[pinKey(q[0], q[1])] = Number.isFinite(r?.p?.[1]) && r.p[1] >= (Number.isFinite(r?.sy) ? r.sy : -1e9) ? String(r.hit ?? "") : "terrain";
    }
    else missing.push(pinKey(q[0], q[1]));
  });
  if (missing.length) throw new Error(`the server gave no ground height for ${missing.length} point(s): ${missing.slice(0, 3).join(" ")}`);
  // The leaves of the island's doors near a probed point: the audit's swing test counts a prop in a leaf's arc, and the dossier's
  // entrances miss the side and back doors a bench on a side wall can land in.
  const doors = [];
  for (const line of String(run.outText).split("\n")) {
    const m = /^door .*? c=(-?[\d.]+),(-?[\d.]+),(-?[\d.]+) /.exec(line.trim());
    if (!m) continue;
    const [x, y, z] = [Number(m[1]), Number(m[2]), Number(m[3])];
    if (pts.some((q) => Math.hypot(q[0] - x, q[1] - z) < DOOR_NEAR && Math.abs(q[2] - RAY_UP - y) < 3)) doors.push([r3(x), r3(z)]);
  }
  return { points, hits, doors };
}

const entityLine = (e, name, cls) => `${cls ?? e.cls ?? "GenericEntity"} ${name} : "${e.ref}" {
 coords ${e.coords.join(" ")}
 angleY ${e.yaw}
}
`;

function parseArgs(args) {
  const flags = {};
  const pos = [];
  const bad = [];
  for (const a of args) {
    if (["--dry", "--no-audit", "--terrain", "--help"].includes(a)) flags[a.slice(2)] = true;
    else if (a.startsWith("--")) bad.push(a);
    else pos.push(a);
  }
  return { flags, pos, bad };
}

const USAGE = "usage: tools\\cli town street-life <place> [--dry] [--no-audit] [--terrain]";

export async function main(args, { root = ROOT } = {}) {
  const { flags, pos, bad } = parseArgs(args);
  if (flags.help || bad.length || pos.length !== 1) {
    console.log(bad.length ? `unknown flag ${bad.join(", ")}\n${USAGE}` : USAGE);
    return flags.help ? 0 : 2;
  }
  const place = pos[0];
  if (!SLUG_RX.test(place)) {
    console.log(USAGE);
    return 2;
  }
  const branch = (() => {
    const r = spawnSync("git", ["rev-parse", "--abbrev-ref", "HEAD"], { cwd: root, encoding: "utf8", windowsHide: true });
    return r.status === 0 ? String(r.stdout).trim() : null;
  })();
  if (!flags.dry && !new RegExp(`^ws/town-draft-${place}-${SLOT}(-[a-z0-9-]+)?$`).test(branch ?? "")) {
    console.log(`REFUSE  town street-life writes an island layer only from the worktree ws/town-draft-${place}-${SLOT} (this is ${branch ?? "unknown"}); or pass --dry`);
    return 1;
  }
  let results;
  let mapping;
  try {
    const placeDir = join(root, "docs", "everon", "places", place);
    const dossier = readJson(join(placeDir, "dossier.json"), "dossier");
    mapping = readJson(join(placeDir, "mapping.json"), "mapping");
    const template = loadTemplate(mapping.template, root);
    const entry = mapping.slots?.[SLOT];
    if (!entry || entry.none) throw new Error(`slot ${SLOT} is not mapped (an entry with "drops": [{ place, building }])`);
    const outposts = { [place]: dossier };
    const problems = checkMapping(mapping, dossier, template, outposts).filter((p) => p.startsWith(`slot ${SLOT}:`));
    if (problems.length) throw new Error(problems.join("; "));
    const shell = shellReader(root);
    const readGame = await gameReader();
    // A dry run with no probe plans the wall seats and says the ground is still to probe; the real run needs the pin file.
    const provisional = Boolean(flags.dry && !flags.terrain);
    const planAll = async (pins, need) => {
      const out = [];
      for (const dr of entry.drops) {
        if (dr.place !== place) throw new Error(`drop ${dr.place}/${dr.building}: this step fits ${place}'s own buildings only`);
        const building = dossier.buildings.find((b) => b.id === dr.building);
        if (!building) throw new Error(`${dr.building} is not in the dossier`);
        const plan = planFor(place, building);
        if (plan.why) throw new Error(plan.why);
        const others = [];
        for (const kind of plan.kinds) {
          const res = await planProp({ kind, building, dossier, root, shell, readGame, others, pins, need, provisional });
          res.dflt = plan.dflt;
          out.push(res);
          if (res.ok) others.push({ x: res.e.coords[0], z: res.e.coords[2], gap: res.gap, kind });
        }
      }
      return out;
    };
    let pins = readPins(root, place, SLOT);
    let need = [];
    results = await planAll(pins, need);
    if (need.length && !provisional) {
      if (!flags.terrain) throw new Error(`the ground under ${new Set(need.map((n) => pinKey(n[0], n[1]))).size} bench point(s) is not in ${pinFileOf(place, SLOT)}: run again with --terrain`);
      const found = await probeGround(root, place, need, layerNameOf(place, SLOT));
      const doors = [...new Map([...(pins?.doors ?? []), ...found.doors].map((d) => [d.join(","), d])).values()];
      pins = { points: { ...(pins?.points ?? {}), ...found.points }, hits: { ...(pins?.hits ?? {}), ...found.hits }, doors };
      const pinFile = writePins(root, place, SLOT, pins.points, new Date().toISOString().slice(0, 10));
      const hitsSorted = Object.fromEntries(Object.entries(pins.hits).sort(([a], [b]) => a.localeCompare(b)));
      writeFileSync(pinFile, `${JSON.stringify({ ...JSON.parse(readFileSync(pinFile, "utf8")), hits: hitsSorted, doors }, null, 2)}\n`);
      console.log(`terrain ${Object.keys(found.points).length} point(s) probed -> ${relative(root, pinFile).replaceAll("\\", "/")}`);
      need = [];
      results = await planAll(pins, need);
      if (need.length) throw new Error("the ground probe did not cover every bench spot");
    }
  } catch (e) {
    console.log(`REFUSE  ${e.message}`);
    return 1;
  }
  let failed = 0;
  const layerParts = [];
  const counts = {};
  for (const r of results) {
    if (!r.ok && (PROPS[r.kind].optional || r.dflt)) {
      // A bench with no level ground along any wall of its house is left out: a bench on a slope or on the stairs hovers or sinks.
      console.log(`skip  ${r.building} ${r.kind}: no clear spot for it (${r.why.split("; ").slice(0, 3).join("; ")}...)`);
      continue;
    }
    if (!r.ok) {
      failed++;
      console.log(`REFUSE  ${r.building} ${r.kind}: ${r.why}`);
      continue;
    }
    counts[r.kind] = (counts[r.kind] ?? 0) + 1;
    const name = `Fit_${place.replaceAll("-", "_")}_street_life_${r.kind.replaceAll("-", "_")}_${r.building}`;
    console.log(`prop  ${r.building} ${r.kind}: ${r.e.coords.join(" ")} yaw ${r.e.yaw}${r.unprobed ? " (ground not probed: run with --terrain before the real fit)" : ""}`);
    // A prefab with RELATIVE_Y (the lamp) reads y over the terrain: a ground-seated one is written at height 0 (height-frame.mjs).
    let row = r.e;
    if (PROPS[r.kind].ground && !r.unprobed && frameOf(root, gameVfsSync(), row.ref) === "terrain") row = { ...row, coords: [row.coords[0], 0, row.coords[2]] };
    layerParts.push(entityLine(row, name, PROPS[r.kind].cls));
  }
  if (failed) {
    console.log(`SUMMARY town-street-life fail ${place}: ${failed} of ${results.length} prop(s) refused`);
    return 1;
  }
  const layerName = layerNameOf(place, SLOT);
  const claim = {
    schema: 1,
    place,
    slot: SLOT,
    drops: mapping.slots[SLOT].drops.map((d) => ({ place: d.place, building: d.building })),
    kit: SLOT,
    size: "small",
    layer: `${LAYER_DIR}/${layerName}`,
    kinds: [],
    rows: layerParts.length,
    date: new Date().toISOString().slice(0, 10),
  };
  const layerFile = join(root, LAYER_DIR, layerName);
  const claimFile = join(root, CLAIMS_DIR, claimNameOf(place, SLOT));
  const shown = (f) => relative(root, f).replaceAll("\\", "/");
  const summary = Object.entries(counts).map(([k, n]) => `${n} ${k}`).join(", ");
  if (flags.dry) {
    console.log(layerParts.join(""));
    console.log(`SUMMARY town-street-life dry ${place}: ${layerParts.length} prop(s) (${summary}); would write ${shown(layerFile)} and ${shown(claimFile)}`);
    return 0;
  }
  mkdirSync(dirname(layerFile), { recursive: true });
  mkdirSync(dirname(claimFile), { recursive: true });
  writeFileSync(layerFile, layerParts.join(""));
  writeFileSync(claimFile, `${JSON.stringify(claim, null, 2)}\n`);
  let ok = true;
  const steps = [];
  if (!flags["no-audit"]) {
    const cli = join(root, "tools", process.platform === "win32" ? "cli.cmd" : "cli");
    const r = spawnSync(cli, ["audit", "placement", "--strict", "--world", "MainWorld", "--layer", layerName, "--hard-layer", layerName], { cwd: root, encoding: "utf8", shell: process.platform === "win32", timeout: 600000 });
    steps.push(`audit ${r.status === 0 ? "ok" : "fail"}`);
    if (r.status !== 0) console.log(String(r.stdout ?? "").split("\n").slice(-25).join("\n"));
    ok = r.status === 0;
  }
  console.log(`SUMMARY town-street-life ${ok ? "ok" : "fail"} ${place}: ${layerParts.length} prop(s) (${summary}), ${shown(layerFile)}, ${shown(claimFile)}${steps.length ? `; ${steps.join(", ")}` : "; audit skipped"}`);
  return ok ? 0 : 1;
}

if (process.argv[1] && resolve(process.argv[1]) === fileURLToPath(import.meta.url)) process.exit(await main(process.argv.slice(2), { root: ROOT }));
