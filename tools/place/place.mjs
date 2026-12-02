#!/usr/bin/env node
// tools\cli place: put a world prop where it belongs without typing coordinates (docs/placement-tool.md).
//
//   place on <surface> <prefab> --layer L.layer [--name N] [--at center|north|south-east|u,v] [--near x,z] [--yaw deg] [--facing north|deg]
//   place against <target> <prefab> --layer L.layer (--near x,z | --face north [--along 0.5]) [--hang 1.4] [--front +z|-z|+x|-x]
//   place ground <x,z> <prefab> --layer L.layer [--yaw deg | --facing north|deg | --face-to x,z]
//   place arrange on <surface> <prefab>... --layer L.layer [--count n] [--spacing 0.05] [--at north]
//   place arrange row <x1,z1> <x2,z2> <prefab>... --layer L.layer [--yaw deg]
//   place bounds <prefab|entity>      size, base, scale, rigid body
//   place measure [<prefab>...]      merge into tools/place/prefab-bounds.json: mesh bounds of every vanilla prefab the layers use (or only the named ones); other rows stay
//   place probe <surface>             trace a surface's real top into tools/place/surface-cache.json
//   place verify <entity>...          the placement audit, on those entities only
//
// `--move <Entity>[,<Entity>...]` in place of <prefab> re-places entities a layer already has.
// `--in <Prefabs/X.et>` works on a prefab's own children (surface `root`), offline only.
// Common: --dry (print, write nothing), --no-verify (skip the audit boot), --keep (leave a failed
// placement in the file), --force (write despite an offline finding), --scale s, --front <axis>.
//
// How it knows: mesh bounds come from the .xob header (offline, tools/actions/place-action-contexts.mjs);
// a surface's real top, a wall's real face and the ground height come from probe rays traced on the
// dedicated test server (LF_PlacementAudit.RayLine, about 11 s); every write is then measured by the
// placement audit (agent-box/place-audit.mjs) and rolled back when the audit flags it.

import { existsSync, mkdirSync, readFileSync, readdirSync, writeFileSync } from "node:fs";
import { dirname, join, resolve } from "node:path";
import { fileURLToPath } from "node:url";
import { spawnSync } from "node:child_process";
import { layerFile as townLayerFile, worldLayerDirs } from "../lib/addons.mjs";
import { GRID_LAYERS, PACK_GRID_LAYERS } from "../lib/world-zones.mjs";
import { layerEntityPrefabs } from "../lib/layer-prefabs.mjs";
import { frameOf, gameVfsSync } from "../lib/height-frame.mjs";
import { boundsOf, braceBlock, matchBlock, parentOf, readResource, resolveChain } from "../actions/place-action-contexts.mjs";
import { meshOf, ownMesh, parseTree, prefabOf } from "../actions/prop-on-surface.mjs";
import { LIMITS, analyse, auditRecords, doorZone, gridBar, insideFraction, isKind, measureTown, obbAabb, obbPenetration, parseDoor, parseKv, parseRoads, parseRow, polylineDistance, readJson } from "../../agent-box/place-audit.mjs";

export const ROOT = resolve(dirname(fileURLToPath(import.meta.url)), "../..");
const ADDON = join(ROOT, "addons", "LifeFramework");

// A Grid_*.layer lives in GridWorld_Layers (the debug grid, docs/architecture/world-zones.md); every
// other layer is the playtest world's (DebugWorld, then the pack town).
const isGridLayer = (name) => /^Grid_.*.layer$/.test(String(name));
// Which world one command works in: true when every layer file named is a Grid_*.layer (GridWorld), false
// when none is (the playtest world). The audit boots and reads that world only, so a command that spans both
// is refused rather than half-audited.
export function gridWorldOf(files) {
  const kinds = new Set(files.filter(Boolean).map((f) => isGridLayer(String(f).split(/[\/]/).pop())));
  if (kinds.size > 1) throw new PlaceError("this command places in GridWorld (Grid_*.layer) and in the town at once: the audit measures one world per run, so place them with separate commands");
  return kinds.has(true);
}
const itemsGrid = (items) => gridWorldOf(items.map((it) => (it.mode === "move" ? it.ent?.file : it.layer)));
export function layerPath(root, name) {
  if (!isGridLayer(name)) return townLayerFile(root, name);
  // A pack cell's layer is in the pack's grid world (Everon1989Grid); every other Grid_ layer is GridWorld's.
  const pack = join(root, PACK_GRID_LAYERS, name);
  return existsSync(pack) ? pack : join(root, GRID_LAYERS, name);
}
const layerFile = layerPath;
// Every layer file the model and the prefab scan read: the playtest world's, plus GridWorld's own Grid_*
// layers (its annex copy repeats names the playtest world still holds, so only the new layers are added).
function modelLayerPaths(root) {
  const dirs = worldLayerDirs(root);
  const out = dirs.flatMap((d) => readdirSync(d).filter((f) => f.endsWith(".layer")).map((f) => ({ file: f, path: join(d, f) })));
  for (const grid of [join(root, GRID_LAYERS), join(root, PACK_GRID_LAYERS)]) {
    if (existsSync(grid)) {
      for (const f of readdirSync(grid)) if (isGridLayer(f)) out.push({ file: f, path: join(grid, f) });
    }
  }
  return out;
}
export const CACHE_FILE = join(ROOT, "tools", "place", "surface-cache.json");
const TMP = join(ROOT, "tmp", "place");

// Tolerances (metres). FLAT: how far heights under one footprint may differ and still be one surface.
// REST: how far the audit may measure a placed prop's bottom from its support. INSET: kept clear of an edge.
export const TOL = { flat: 0.03, rest: 0.05, inset: 0.03, wallGap: 0.02, wallFlat: 0.05, groundFlat: 0.25, overlap: LIMITS.overlap };

// A placement the tool refuses, with the reason an agent can act on.
export class PlaceError extends Error {}

// ------------------------------------------------------------------------------ maths

const D2R = Math.PI / 180;
const r3 = (n) => Math.round(n * 1000) / 1000;
const r2 = (n) => Math.round(n * 100) / 100;

// Enfusion yaw (angleY, degrees): 0 faces +z (north), 90 faces +x (east). Local (lx, lz) -> world offset.
export function rot(yaw, lx, lz) {
  const c = Math.cos(yaw * D2R);
  const s = Math.sin(yaw * D2R);
  return [lx * c + lz * s, -lx * s + lz * c];
}

// World offset -> local (the inverse of rot).
export function unrot(yaw, dx, dz) {
  const c = Math.cos(yaw * D2R);
  const s = Math.sin(yaw * D2R);
  return [dx * c - dz * s, dx * s + dz * c];
}

export function normYaw(a) {
  let v = ((a % 360) + 360) % 360;
  if (v > 180) v -= 360;
  return r3(v) === -180 ? 180 : r3(v);
}

export const headingOf = (dx, dz) => Math.atan2(dx, dz) / D2R;

const COMPASS = { north: 0, n: 0, east: 90, e: 90, south: 180, s: 180, west: 270, w: 270, "north-east": 45, ne: 45, "south-east": 135, se: 135, "south-west": 225, sw: 225, "north-west": 315, nw: 315 };
const FRONT = { "+z": 0, "+x": 90, "-z": 180, "-x": 270 };

// "north", "sw" or a number of degrees -> a world heading.
export function parseHeading(text) {
  const key = String(text).toLowerCase();
  if (key in COMPASS) return COMPASS[key];
  const n = Number(text);
  if (!Number.isFinite(n)) throw new PlaceError(`'${text}' is not a heading (north, south-east, ... or degrees: 0 = +z, 90 = +x)`);
  return n;
}

// The entity yaw that points the prop's front (a local axis) at a world heading.
export function yawForFacing(heading, front = "+z") {
  if (!(front in FRONT)) throw new PlaceError(`--front must be one of ${Object.keys(FRONT).join(", ")}`);
  return normYaw(heading - FRONT[front]);
}

// Footprint corners (x, z) relative to the pivot, for mesh bounds at a scale and yaw.
export function footprintCorners(bounds, scale, yaw) {
  const out = [];
  for (const lx of [bounds.min[0], bounds.max[0]]) for (const lz of [bounds.min[2], bounds.max[2]]) out.push(rot(yaw, lx * scale, lz * scale));
  return out;
}

// Axis-aligned rectangle of those corners: { min: [x, z], max: [x, z] }.
export function footprintRect(bounds, scale, yaw) {
  const pts = footprintCorners(bounds, scale, yaw);
  return { min: [Math.min(...pts.map((p) => p[0])), Math.min(...pts.map((p) => p[1]))], max: [Math.max(...pts.map((p) => p[0])), Math.max(...pts.map((p) => p[1]))] };
}

// The oriented box the audit uses, from a pose and mesh bounds.
export function boxOf({ x, y, z, yaw = 0, scale = 1, bounds }) {
  const mid = bounds.min.map((v, i) => ((v + bounds.max[i]) / 2) * scale);
  const h = bounds.min.map((v, i) => ((bounds.max[i] - v) / 2) * scale);
  const [dx, dz] = rot(yaw, mid[0], mid[2]);
  const [ax, az] = rot(yaw, 1, 0);
  const [bx, bz] = rot(yaw, 0, 1);
  return { c: [x + dx, y + mid[1], z + dz], h, a: [[ax, 0, az], [0, 1, 0], [bx, 0, bz]] };
}

const boxVolume = (b) => 8 * b.h[0] * b.h[1] * b.h[2];

// ------------------------------------------------------------------- prefabs and layers

const baseOf = (path) => String(path || "").split("/").pop().replace(/\.et$/, "");

// What a prefab resolves to through its parents: entity class, mesh, mesh bounds, root scale, and whether
// its rigid body is simulated (a pickup with `Active Active` rolls and tips; a `Static 1` prop stays).
const infoCache = new Map();
// The measured list of the vanilla prefabs the layers use (`place measure`), read instead of re-measuring.
export const BOUNDS_FILE = join(ROOT, "tools", "place", "prefab-bounds.json");
let boundsList = null;
export function measuredBounds() {
  if (!boundsList) {
    try {
      boundsList = JSON.parse(readFileSync(BOUNDS_FILE, "utf8")).prefabs ?? {};
    } catch {
      boundsList = {};
    }
  }
  return boundsList;
}

export function prefabInfo(root, path, { fresh = false } = {}) {
  const key = `${root}|${path}`;
  if (infoCache.has(key)) return infoCache.get(key);
  const hit = fresh ? null : measuredBounds()[path];
  if (hit) {
    const info = { path, cls: hit.cls, mesh: hit.mesh, bounds: hit.bounds, scale: hit.scale, dynamic: hit.dynamic, found: true, listed: true };
    infoCache.set(key, info);
    return info;
  }
  const info = { path, cls: "GenericEntity", mesh: null, bounds: null, scale: 1, dynamic: false, found: false };
  try {
    let text = readResource(root, path);
    info.found = Boolean(text);
    if (text) {
      info.cls = (text.match(/^\s*(\w+)/) || [])[1] || "GenericEntity";
      info.mesh = meshOf(root, { header: `X : "{0000000000000000}${path}"`, props: {}, kids: [] }, null);
      let scale = null;
      let body = null;
      const seen = new Set();
      for (let p = path; text && !seen.has(p); ) {
        seen.add(p);
        if (scale == null) scale = (text.match(/^ scale\s+(-?\d+(?:\.\d+)?)/m) || [])[1] ?? null;
        if (body == null) {
          const rb = matchBlock(text, /RigidBody\s*"\{[0-9A-Fa-f]{16}\}"\s*\{/);
          if (rb && /\b(?:Active|Static)\b/.test(rb.body)) body = rb.body;
        }
        p = parentOf(text);
        text = p ? readResource(root, p) : null;
      }
      if (scale != null) info.scale = Number(scale);
      info.dynamic = Boolean(body) && /\bActive\s+Active\b/.test(body) && !/\bStatic\s+1\b/.test(body);
    } else {
      info.mesh = meshOf(root, { header: `X : "{0000000000000000}${path}"`, props: {}, kids: [] }, null);
    }
    info.bounds = info.mesh ? boundsOf(root, info.mesh) : null;
  } catch (e) {
    info.error = e.message;
  }
  infoCache.set(key, info);
  return info;
}

function walkFiles(dir, exts, out = []) {
  for (const entry of readdirSync(dir, { withFileTypes: true })) {
    const path = join(dir, entry.name);
    if (entry.isDirectory()) walkFiles(path, exts, out);
    else if (exts.some((x) => entry.name.endsWith(x))) out.push(path);
  }
  return out;
}

// "{GUID}Prefabs/X.et" from a full reference, a path, or a file name: a GUID is never invented, it is
// read from the prefab's .meta or from a reference the addon already holds.
let refIndex = null;
export function resolveRef(root, arg) {
  const full = String(arg).match(/^\{([0-9A-Fa-f]{16})\}(.+\.et)$/);
  if (full) return { guid: full[1].toUpperCase(), path: full[2] };
  const want = String(arg).replace(/\\/g, "/");
  const addon = join(root, "addons", "LifeFramework");
  // A pack prefab (addons/LF_Everon1989/<path>) has its GUID in its own .meta, as a core one does.
  for (const dir of [addon, join(root, "addons", "LF_Everon1989")]) {
    if (want.includes("/") && existsSync(join(dir, `${want}.meta`))) {
      const m = readFileSync(join(dir, `${want}.meta`), "utf8").match(/Name\s+"\{([0-9A-Fa-f]{16})\}/);
      if (m) return { guid: m[1].toUpperCase(), path: want };
    }
  }
  if (!refIndex) {
    refIndex = new Map();
    for (const file of walkFiles(addon, [".layer", ".et", ".conf", ".c", ".meta"])) {
      for (const m of readFileSync(file, "utf8").matchAll(/\{([0-9A-Fa-f]{16})\}([A-Za-z0-9_\-./ ]+\.et)/g)) {
        if (!refIndex.has(m[2])) refIndex.set(m[2], m[1].toUpperCase());
      }
    }
  }
  const name = want.endsWith(".et") ? want : `${want}.et`;
  const hits = [...refIndex.keys()].filter((p) => p === name || p.endsWith(`/${name}`));
  if (hits.length === 1) return { guid: refIndex.get(hits[0]), path: hits[0] };
  if (hits.length > 1) throw new PlaceError(`'${arg}' matches ${hits.length} prefabs (${hits.slice(0, 4).join(", ")}); give the path`);
  throw new PlaceError(`no GUID known for '${arg}': the addon does not reference it yet. Pass the full "{GUID}Prefabs/....et" (asset_search gives the path; the GUID is in Workbench's resource name or any base-game prefab that uses it)`);
}

function headerInfo(header, inGroup) {
  const h = header.replace(/^\$grp\s+/, "").trim();
  const ref = h.match(/:\s*"\{([0-9A-Fa-f]{16})\}([^"]+)"\s*$/);
  const words = h.replace(/:\s*".*$/, "").trim().split(/\s+/).filter(Boolean);
  const out = { cls: "", name: "", prefab: ref ? ref[2] : "" };
  if (words.length >= 2) [out.cls, out.name] = words;
  else if (words.length === 1) {
    if (ref || !inGroup) out.cls = words[0];
    else out.name = words[0];
  }
  return out;
}

// Every entity a text places (a .layer, or a prefab's own children with `prefabRoot`), with world pose,
// mesh bounds and scale. A child's coords are relative to its parent entity.
export function modelOf(root, text, file, { prefabRoot = null } = {}) {
  const ents = [];
  const add = (block, par, group, head) => {
    const c = block.props.coords.split(/\s+/).map(Number);
    const yawLocal = block.props.angleY ? Number(block.props.angleY) : 0;
    const [dx, dz] = par ? rot(par.yaw, c[0], c[2]) : [c[0], c[2]];
    const prefab = head.prefab || group?.prefab || "";
    const info = prefab ? prefabInfo(root, prefab) : null;
    const mesh = ownMesh(block) || info?.mesh || null;
    const ent = {
      file,
      name: head.name,
      cls: head.cls || group?.cls || info?.cls || "GenericEntity",
      prefab,
      x: (par ? par.x : 0) + dx,
      y: (par ? par.y : 0) + c[1],
      z: (par ? par.z : 0) + dz,
      yaw: (par ? par.yaw : 0) + yawLocal,
      scale: block.props.scale ? Number(block.props.scale) : info?.scale ?? 1,
      tilted: Boolean(Number(block.props.angleX || 0) || Number(block.props.angleZ || 0)),
      mesh,
      bounds: mesh ? safeBounds(root, mesh) : null,
      dynamic: Boolean(info?.dynamic),
      parent: par,
      coordsText: block.props.coords.trim(),
    };
    ents.push(ent);
    return ent;
  };
  const visit = (block, par, group) => {
    for (const k of block.kids) {
      if (k.header === "components") continue;
      if (k.header.startsWith("$grp")) {
        const g = headerInfo(k.header, false);
        visit(k, par, { cls: g.cls, prefab: g.prefab });
        continue;
      }
      if (!k.props.coords) {
        visit(k, par, group);
        continue;
      }
      visit(k, add(k, par, group, headerInfo(k.header, Boolean(group))), null);
    }
  };
  const tree = parseTree(text);
  if (prefabRoot) {
    for (const k of tree.kids) {
      const head = headerInfo(k.header, false);
      const info = prefabInfo(root, prefabRoot);
      const mesh = ownMesh(k) || info.mesh;
      const ent = { file, name: "root", cls: head.cls, prefab: prefabRoot, x: 0, y: 0, z: 0, yaw: 0, scale: 1, tilted: false, mesh, bounds: mesh ? safeBounds(root, mesh) : null, dynamic: false, parent: null, isPrefabRoot: true };
      ents.push(ent);
      visit(k, ent, null);
    }
  } else visit(tree, null, null);
  return ents;
}

function safeBounds(root, mesh) {
  try {
    return boundsOf(root, mesh);
  } catch {
    return null;
  }
}

export function loadModel(root = ROOT) {
  const ents = [];
  for (const { file, path } of modelLayerPaths(root)) ents.push(...modelOf(root, readFileSync(path, "utf8"), file));
  return ents;
}

const labelOf = (e) => e.name || baseOf(e.prefab) || e.cls;
// What LF_PlacementAudit.Label can call this entity in a ray or measurement line.
const labelsOf = (e) => new Set([e.name, baseOf(e.prefab), e.mesh ? e.mesh.split("/").pop().replace(/\.xob$/, "") : ""].filter(Boolean));

// An entity by name, or an unnamed one by its prefab file name: "Villa_E_2I01_Police", or the one of
// several nearest a point: "LampStreet_E_01_6m@196,255.4".
export function findEntity(ents, spec) {
  const [key, at] = String(spec).split("@");
  const named = ents.filter((e) => e.name === key);
  if (named.length === 1) return named[0];
  if (named.length > 1) throw new PlaceError(`${named.length} entities are named ${key} (${named.map((e) => e.file).join(", ")})`);
  const byPrefab = ents.filter((e) => !e.name && baseOf(e.prefab) === key);
  if (!byPrefab.length) throw new PlaceError(`no entity named ${key}, and no unnamed entity of a prefab ${key}.et, in the DebugWorld layers`);
  if (byPrefab.length === 1 && !at) return byPrefab[0];
  if (!at) throw new PlaceError(`${byPrefab.length} unnamed entities use ${key}.et; say which with ${key}@x,z (the nearest one is taken)`);
  const p = at.split(",").map(Number);
  if (p.length !== 2 || p.some((v) => !Number.isFinite(v))) throw new PlaceError(`'${spec}': the point after @ must be x,z`);
  const best = byPrefab.reduce((a, b) => (Math.hypot(b.x - p[0], b.z - p[1]) < Math.hypot(a.x - p[0], a.z - p[1]) ? b : a));
  if (Math.hypot(best.x - p[0], best.z - p[1]) > 3) throw new PlaceError(`no ${key} within 3 m of ${at} (the nearest is at ${r2(best.x)}, ${r2(best.z)})`);
  return best;
}

// --------------------------------------------------------------------- layer text edits

const num = (v) => String(r3(v) === 0 ? 0 : r3(v));

// The text span of one entity: by name, or (unnamed) by its prefab reference and the coords line it has now.
function entityBlockOf(text, target) {
  const named = typeof target === "string";
  const what = named ? target : `${baseOf(target.prefab)} at ${target.coordsText}`;
  const spans = [];
  let offset = 0;
  for (const line of text.split("\n")) {
    const start = offset;
    offset += line.length + 1;
    const head = line.trim();
    if (!head.endsWith("{")) continue;
    const words = head.replace(/^\$grp\s+/, "").replace(/:\s*".*$/, "").replace(/\{$/, "").trim().split(/\s+/);
    const ref = (head.match(/:\s*"\{[0-9A-Fa-f]{16}\}([^"]+)"\s*\{$/) || [])[1] ?? "";
    // A named entity's header ends in its name (`Class Name : "ref" {`, or `Name {` inside a $grp).
    if (named ? words[words.length - 1] !== target || (words.length === 1 && ref) : ref !== target.prefab || words.length !== 1) continue;
    const open = start + line.lastIndexOf("{");
    const block = braceBlock(text, open);
    if (!block) throw new PlaceError(`unbalanced braces after ${what}`);
    if (!named && !text.slice(open, block.end).split("\n").some((l) => l.trim() === `coords ${target.coordsText}`)) continue;
    spans.push({ start, open, end: block.end });
  }
  if (spans.length !== 1) throw new PlaceError(`${spans.length} entity blocks match ${what}; expected one${named ? "" : " (name the entity in the layer to address it)"}`);
  return spans[0];
}

// Rewrite one entity's `coords` and `angleY` lines (in its parent's frame); every other byte stays.
export function setTransform(text, target, { coords, yaw, scale = null }) {
  const name = typeof target === "string" ? target : baseOf(target.prefab);
  const span = entityBlockOf(text, target);
  const body = text.slice(span.open, span.end);
  const lines = body.split("\n");
  let depth = 0;
  let coordsAt = -1;
  let yawAt = -1;
  for (let i = 0; i < lines.length; i++) {
    const line = lines[i];
    if (depth === 1 && /^\s*coords\s/.test(line)) coordsAt = i;
    if (depth === 1 && /^\s*angleY\s/.test(line)) yawAt = i;
    depth += (line.match(/\{/g) || []).length - (line.match(/\}/g) || []).length;
  }
  if (coordsAt < 0) throw new PlaceError(`${name} has no coords line`);
  const indent = lines[coordsAt].match(/^\s*/)[0];
  lines[coordsAt] = `${indent}coords ${coords.map(num).join(" ")}`;
  const yawText = num(normYaw(yaw));
  if (yawAt >= 0) lines[yawAt] = `${indent}angleY ${yawText}`;
  else if (yawText !== "0") lines.splice(coordsAt + 1, 0, `${indent}angleY ${yawText}`);
  // --scale on a move: rewrite the scale line, or add one after coords/angleY.
  if (scale != null) {
    let d = 0;
    let scaleLine = -1;
    let after = coordsAt;
    for (let i = 0; i < lines.length; i++) {
      if (d === 1 && /^\s*scale\s/.test(lines[i])) scaleLine = i;
      if (d === 1 && /^\s*(coords|angleY)\s/.test(lines[i])) after = i;
      d += (lines[i].match(/\{/g) || []).length - (lines[i].match(/\}/g) || []).length;
    }
    if (scaleLine >= 0) lines[scaleLine] = `${indent}scale ${num(scale)}`;
    else lines.splice(after + 1, 0, `${indent}scale ${num(scale)}`);
  }
  return text.slice(0, span.open) + lines.join("\n") + text.slice(span.end);
}

// Rewrite only the height of one entity's `coords` line (x and z keep their text; angleY, scale and every other byte stay).
export function setCoordsY(text, target, y) {
  const name = typeof target === "string" ? target : baseOf(target.prefab);
  const span = entityBlockOf(text, target);
  const lines = text.slice(span.open, span.end).split("\n");
  let depth = 0;
  let coordsAt = -1;
  for (let i = 0; i < lines.length; i++) {
    if (depth === 1 && /^\s*coords\s/.test(lines[i])) coordsAt = i;
    depth += (lines[i].match(/\{/g) || []).length - (lines[i].match(/\}/g) || []).length;
  }
  if (coordsAt < 0) throw new PlaceError(`${name} has no coords line`);
  const m = lines[coordsAt].match(/^(\s*coords\s+)(\S+)\s+(\S+)\s+(\S+)\s*$/);
  if (!m) throw new PlaceError(`${name}: cannot read its coords line "${lines[coordsAt].trim()}"`);
  lines[coordsAt] = `${m[1]}${m[2]} ${num(y)} ${m[4]}`;
  return text.slice(0, span.open) + lines.join("\n") + text.slice(span.end);
}

// Append one top-level entity in the form Workbench writes: class, name, prefab reference, coords, angleY, scale.
export function appendEntity(text, { cls, name, guid, path, coords, yaw, scale }) {
  const head = `${cls}${name ? ` ${name}` : ""} : "{${guid}}${path}" {`;
  const lines = [head, ` coords ${coords.map(num).join(" ")}`];
  if (num(normYaw(yaw)) !== "0") lines.push(` angleY ${num(normYaw(yaw))}`);
  if (scale != null) lines.push(` scale ${num(scale)}`);
  lines.push("}");
  return `${text}${text.endsWith("\n") || text === "" ? "" : "\n"}${lines.join("\n")}\n`;
}

// --------------------------------------------------------------------- surface tops

// Probe grid over a surface mesh's plan, in unscaled local coordinates.
export function surfaceGrid(bounds) {
  const sx = bounds.max[0] - bounds.min[0];
  const sz = bounds.max[2] - bounds.min[2];
  const nx = Math.max(3, Math.min(16, Math.round(sx / 0.08)));
  const nz = Math.max(3, Math.min(16, Math.round(sz / 0.08)));
  const cells = [];
  for (let j = 0; j < nz; j++) for (let i = 0; i < nx; i++) cells.push({ i, j, lx: bounds.min[0] + ((i + 0.5) * sx) / nx, lz: bounds.min[2] + ((j + 0.5) * sz) / nz });
  return { nx, nz, cells };
}

// Where a surface really is, from its probed cells (a number: the surface's own top there, local metres;
// "o": something stands there; null: no surface, the ray went past) or, with no probe, from mesh bounds.
// The working top is the most common height; the usable rectangle is the extent of the cells at it, so a
// workbench's raised back or a counter's lip is outside it.
export function surfaceTop(bounds, cache) {
  const full = { y: bounds.max[1], rect: { minX: bounds.min[0], maxX: bounds.max[0], minZ: bounds.min[2], maxZ: bounds.max[2] }, source: "mesh bounds", cells: [] };
  if (!cache?.h) return full;
  const { nx, nz, cells } = surfaceGrid(bounds);
  if (cache.nx !== nx || cache.nz !== nz) return full;
  const heights = cache.h.filter((v) => typeof v === "number");
  if (!heights.length) return { ...full, source: "mesh bounds (the probe found no collision on its top)" };
  const votes = new Map();
  for (const v of heights) votes.set(Math.round(v * 100), (votes.get(Math.round(v * 100)) ?? 0) + 1);
  const best = [...votes.entries()].sort((a, b) => b[1] - a[1] || b[0] - a[0])[0][0] / 100;
  const level = heights.filter((v) => Math.abs(v - best) <= TOL.flat);
  const y = level.reduce((a, b) => a + b, 0) / level.length;
  const cw = (bounds.max[0] - bounds.min[0]) / nx / 2;
  const cd = (bounds.max[2] - bounds.min[2]) / nz / 2;
  const rect = { minX: Infinity, maxX: -Infinity, minZ: Infinity, maxZ: -Infinity };
  const out = [];
  cells.forEach((c, k) => {
    const v = cache.h[k];
    out.push({ ...c, h: v });
    if (typeof v === "number" && Math.abs(v - y) <= TOL.flat) {
      rect.minX = Math.min(rect.minX, c.lx - cw);
      rect.maxX = Math.max(rect.maxX, c.lx + cw);
      rect.minZ = Math.min(rect.minZ, c.lz - cd);
      rect.maxZ = Math.max(rect.maxZ, c.lz + cd);
    }
  });
  // A cell with a prop on it is surface too when it lies between working cells or at the mesh edge; the
  // probe cannot see under it, so the rectangle grows over occupied cells that touch it.
  let grew = true;
  while (grew) {
    grew = false;
    for (const c of out) {
      if (c.h !== "o") continue;
      const touches = c.lx + cw >= rect.minX - 1e-6 && c.lx - cw <= rect.maxX + 1e-6 && c.lz + cd >= rect.minZ - 1e-6 && c.lz - cd <= rect.maxZ + 1e-6;
      const inside = c.lx - cw >= rect.minX - 1e-6 && c.lx + cw <= rect.maxX + 1e-6 && c.lz - cd >= rect.minZ - 1e-6 && c.lz + cd <= rect.maxZ + 1e-6;
      if (touches && !inside) {
        rect.minX = Math.min(rect.minX, c.lx - cw);
        rect.maxX = Math.max(rect.maxX, c.lx + cw);
        rect.minZ = Math.min(rect.minZ, c.lz - cd);
        rect.maxZ = Math.max(rect.maxZ, c.lz + cd);
        grew = true;
      }
    }
  }
  return { y, rect, source: "probe", cells: out };
}

// Turn probe rays over a surface's grid into the cache entry.
export function cacheFromRays(surface, hits) {
  const { nx, nz, cells } = surfaceGrid(surface.bounds);
  const names = labelsOf(surface);
  const height = (surface.bounds.max[1] - surface.bounds.min[1]) * surface.scale;
  const h = cells.map((c, k) => {
    const ray = hits[k];
    if (!ray || ray.d >= ray.len - 0.001) return null;
    const local = (ray.p[1] - surface.y) / surface.scale;
    if (names.has(ray.hit) || names.has(ray.root)) return r3(local);
    return ray.p[1] > surface.y + surface.bounds.min[1] * surface.scale + height * 0.3 ? "o" : null;
  });
  return { nx, nz, h };
}

// ------------------------------------------------------------------------- primitives

// Rest a prop on a surface: its mesh base on the surface's real top, its whole footprint inside the edges.
//   surface { x, y, z, yaw, scale, bounds }   prop { bounds, scale }
//   opts.at: "center" | compass word | [u, v] in -1..1 of the surface's own x and z; opts.near: [x, z] world;
//   opts.center: [lx, lz] local metres (exact, for arrange); opts.yaw: relative to the surface.
export function restOn(surface, prop, opts = {}) {
  const top = opts.top ?? surfaceTop(surface.bounds, null);
  const s = surface.scale ?? 1;
  const relYaw = opts.yaw ?? 0;
  const inset = opts.inset ?? TOL.inset;
  const fp = footprintRect(prop.bounds, prop.scale, relYaw);
  const size = [fp.max[0] - fp.min[0], fp.max[1] - fp.min[1]];
  const rect = { minX: top.rect.minX * s + inset, maxX: top.rect.maxX * s - inset, minZ: top.rect.minZ * s + inset, maxZ: top.rect.maxZ * s - inset };
  const room = [rect.maxX - rect.minX, rect.maxZ - rect.minZ];
  if (!opts.allowOverhang && (size[0] > room[0] + 1e-6 || size[1] > room[1] + 1e-6)) {
    throw new PlaceError(`does not fit: the footprint is ${r2(size[0])} x ${r2(size[1])} m and the top has ${r2(room[0])} x ${r2(room[1])} m (${top.source}). Turn it (--yaw 90), scale it, or pick a larger surface`);
  }
  const lo = [rect.minX + size[0] / 2, rect.minZ + size[1] / 2];
  const hi = [rect.maxX - size[0] / 2, rect.maxZ - size[1] / 2];
  const clamp = (v, i) => (lo[i] > hi[i] ? (lo[i] + hi[i]) / 2 : Math.max(lo[i], Math.min(hi[i], v)));
  let centre;
  if (opts.center) {
    centre = opts.center;
    if (!opts.allowOverhang && (centre[0] < lo[0] - 1e-6 || centre[0] > hi[0] + 1e-6 || centre[1] < lo[1] - 1e-6 || centre[1] > hi[1] + 1e-6)) throw new PlaceError("that spot puts the footprint over the edge");
  } else if (opts.near) {
    const [lx, lz] = unrot(surface.yaw, opts.near[0] - surface.x, opts.near[1] - surface.z);
    centre = [clamp(lx, 0), clamp(lz, 1)];
  } else {
    let uv = [0, 0];
    const at = opts.at ?? "center";
    if (Array.isArray(at)) uv = at;
    else if (at !== "center" && at !== "centre") {
      const head = parseHeading(at);
      const [lx, lz] = unrot(surface.yaw, Math.sin(head * D2R), Math.cos(head * D2R));
      uv = [Math.abs(lx) > 0.38 ? Math.sign(lx) : 0, Math.abs(lz) > 0.38 ? Math.sign(lz) : 0];
    }
    centre = [clamp((lo[0] + hi[0]) / 2 + (uv[0] * (hi[0] - lo[0])) / 2, 0), clamp((lo[1] + hi[1]) / 2 + (uv[1] * (hi[1] - lo[1])) / 2, 1)];
  }
  // Heights the probe saw under the footprint must be one level.
  const under = top.cells.filter((c) => typeof c.h === "number" && c.lx * s >= centre[0] - size[0] / 2 && c.lx * s <= centre[0] + size[0] / 2 && c.lz * s >= centre[1] - size[1] / 2 && c.lz * s <= centre[1] + size[1] / 2);
  const off = under.filter((c) => Math.abs(c.h - top.y) > TOL.flat);
  if (off.length && !opts.allowOverhang) throw new PlaceError(`the top is not level under that footprint (${r2(Math.min(...under.map((c) => c.h)))} to ${r2(Math.max(...under.map((c) => c.h)))} m): a raised back, a lip or a hole. Pick another --at`);
  const pivot = [centre[0] - (fp.min[0] + fp.max[0]) / 2, centre[1] - (fp.min[1] + fp.max[1]) / 2];
  const [dx, dz] = rot(surface.yaw, pivot[0], pivot[1]);
  return {
    x: surface.x + dx,
    y: surface.y + top.y * s - prop.bounds.min[1] * prop.scale,
    z: surface.z + dz,
    yaw: normYaw(surface.yaw + relYaw),
    local: { centre, size, rect },
    notes: [`top ${r3(surface.y + top.y * s)} m from ${top.source}; footprint ${r2(size[0])} x ${r2(size[1])} m in ${r2(room[0])} x ${r2(room[1])} m`],
  };
}

// The outward normal of the side of `target` that faces a world point or a compass heading: one of its
// own four horizontal axes, so a turned building still gets a square face.
export function faceNormal(target, { near, face }) {
  const box = boxOf(target);
  let local;
  if (face != null) {
    const head = parseHeading(face);
    local = unrot(target.yaw, Math.sin(head * D2R), Math.cos(head * D2R));
  } else {
    const [lx, lz] = unrot(target.yaw, near[0] - box.c[0], near[1] - box.c[2]);
    local = [lx / Math.max(box.h[0], 0.01), lz / Math.max(box.h[2], 0.01)];
  }
  const nl = Math.abs(local[0]) >= Math.abs(local[1]) ? [Math.sign(local[0]) || 1, 0] : [0, Math.sign(local[1]) || 1];
  const n = rot(target.yaw, nl[0], nl[1]);
  return { n, t: [n[1], -n[0]], half: nl[0] ? [box.h[0], box.h[2]] : [box.h[2], box.h[0]], centre: [box.c[0], box.c[2]] };
}

// Stand or hang a prop flush against a face, from probe rays.
//   rays: [{ lat, h, d }]   horizontal rays from the start line toward the face: lateral offset (m), absolute
//                           height, distance to the first surface (Infinity when clear)
//   floors: [{ dist, y }]   floor heights along the centre line, by distance from the start toward the face
// Returns the pivot as (along: metres from the start toward the face, lat: metres sideways, y).
const WALL_EDGE = 0.08; // floor samples this close to the face are the wall's own ledge
const WALL_CLUSTER = 0.1; // consecutive probe hits this close belong to one surface
export function againstWall({ rays, floors, prop, yaw, n, hang = null, gap = TOL.wallGap, allowUneven = false }) {
  const t = [n[1], -n[0]];
  const corners = footprintCorners(prop.bounds, prop.scale, yaw);
  const pn = corners.map((c) => c[0] * n[0] + c[1] * n[1]);
  const pt = corners.map((c) => c[0] * t[0] + c[1] * t[1]);
  const back = Math.min(...pn);
  const depth = Math.max(...pn) - back;
  const latMid = (Math.min(...pt) + Math.max(...pt)) / 2;
  const height = (prop.bounds.max[1] - prop.bounds.min[1]) * prop.scale;
  // A floor sample within WALL_EDGE of the face lands on the wall's own plinth or ledge (the east wall of
  // House_Town_E_2I01 has one 0.66 m high at its plane), not on the floor in front of it: leave those out.
  const floorAt = (dist, face = Infinity) => {
    const ok = floors.filter((f) => Number.isFinite(f.y));
    if (!ok.length) throw new PlaceError("no floor found in front of that face");
    const clear = ok.filter((f) => f.dist <= face - WALL_EDGE);
    const pool = clear.length ? clear : ok;
    return pool.reduce((a, b) => (Math.abs(b.dist - dist) < Math.abs(a.dist - dist) ? b : a));
  };
  if (!rays.some((r) => Number.isFinite(r.d))) throw new PlaceError("no surface within reach on that side: the rays hit nothing. Start nearer (--near) or pick another face");
  // The face is the farthest surface the rays reach. A hit nearer than the prop's own front is something
  // standing in front of where the prop goes; a hit inside the prop's depth is a part of the face that
  // sticks out (a plinth, a post, a frame), and a ray that reaches nothing is an opening.
  // `own` marks a ray that hit the target itself. When any did, the face is the largest cluster of those
  // hits: a door or window set back from the wall, or a ray through it to the room, no longer pulls the face
  // behind the wall and turns the wall into "something in front" (House_Town_E_2I01, a door 0.22 m back).
  // The recess is then refused as uneven below. Rays without the flag keep the farthest-hit rule.
  const faceOf = (set) => {
    const hit = set.filter((r) => Number.isFinite(r.d));
    const own = hit.filter((r) => r.own);
    if (!own.length) return Math.max(...hit.map((r) => r.d));
    const ds = own.map((r) => r.d).sort((a, b) => a - b);
    const groups = [[ds[0]]];
    for (const v of ds.slice(1)) {
      const g = groups[groups.length - 1];
      if (v - g[g.length - 1] <= WALL_CLUSTER) g.push(v);
      else groups.push([v]);
    }
    const best = groups.reduce((a, b) => (b.length >= a.length ? b : a));
    return best[best.length - 1];
  };
  const split = (set) => {
    const far = faceOf(set);
    const front = far - gap - depth - 0.05;
    return { far, inFront: set.filter((r) => r.d < front), behind: set.filter((r) => r.d >= front) };
  };
  const mid = (Math.min(...rays.map((r) => r.h)) + Math.max(...rays.map((r) => r.h))) / 2;
  let d = split(rays.filter((r) => r.h >= mid && Number.isFinite(r.d)).length ? rays.filter((r) => r.h >= mid) : rays).far;
  let floor = null;
  let parts = null;
  for (let pass = 0; pass < 3; pass++) {
    floor = floorAt(d - gap - depth / 2, d);
    const bottom = floor.y + (hang ?? 0);
    const level = rays.filter((r) => r.h >= bottom + 0.05 && r.h <= bottom + height - 0.05);
    if (!level.length) throw new PlaceError(`the floor there is at ${r2(floor.y)} m, outside the probed heights; pass --floor ${r2(floor.y)}`);
    if (!level.some((r) => Number.isFinite(r.d))) throw new PlaceError("nothing behind the prop at that height: the rays went through (an opening, or the face ends). Move along the face");
    parts = split(level);
    d = parts.far;
  }
  const notes = [`face ${r3(d)} m from the start, floor ${r3(floor.y)} m`];
  const describe = (set) => {
    const by = new Map();
    for (const r of set) {
      const k = Number.isFinite(r.d) ? r.label || "a surface" : "nothing";
      by.set(k, [Math.min(by.get(k)?.[0] ?? Infinity, r.d), Math.max(by.get(k)?.[1] ?? -Infinity, r.d)]);
    }
    return [...by.entries()].map(([k, v]) => (k === "nothing" ? "open in places" : `${k} at ${r2(v[0])}${v[1] - v[0] > 0.005 ? ` to ${r2(v[1])}` : ""} m`)).join(", ");
  };
  if (parts.inFront.length > (parts.inFront.length + parts.behind.length) * 0.4) throw new PlaceError(`most rays stop before the face (${describe(parts.inFront)}): something stands between the start and the face. Start nearer the face (--near)`);
  if (parts.inFront.length) notes.push(`in front of it: ${describe(parts.inFront)} from the start`);
  const near = Math.min(...parts.behind.map((r) => r.d));
  const open = parts.behind.some((r) => !Number.isFinite(r.d));
  const deepest = Math.max(...parts.behind.filter((r) => Number.isFinite(r.d)).map((r) => r.d));
  if (d - near > TOL.wallFlat || deepest - d > TOL.wallFlat || open) {
    const what = describe(parts.behind);
    if (!allowUneven) throw new PlaceError(`the face is not flat behind the prop (${what}): a window, a door, a plinth or a post. Move along the face (--near / --along), raise it (--hang), or pass --allow-uneven to stand off the nearest part`);
    notes.push(`uneven face (${what}): standing off the nearest part`);
    d = near;
  }
  if (hang == null) {
    const span = floors.filter((f) => Number.isFinite(f.y) && f.dist >= d - gap - depth - 0.05 && f.dist <= d - WALL_EDGE);
    const ys = span.map((f) => f.y);
    if (ys.length && Math.max(...ys) - Math.min(...ys) > TOL.wallFlat && !allowUneven) throw new PlaceError(`the floor under the prop is not level (${r2(Math.min(...ys))} to ${r2(Math.max(...ys))} m): a step, a kerb or something standing there`);
  }
  return { along: d - gap + back, lat: -latMid, y: floor.y + (hang ?? 0) - prop.bounds.min[1] * prop.scale, depth, notes };
}

// A building whose mesh starts under its pivot (a foundation) stands on its pivot, like a tree.
export function pivotOnGround(prop) {
  return isKind(prop, "building") && prop.bounds.min[1] * (prop.scale ?? 1) < -0.05;
}

// Stand a prop on the ground from height samples under its centre (first) and footprint corners.
export function onGround({ samples, prop }) {
  const ys = samples.map((s) => s.y).filter(Number.isFinite);
  if (!ys.length) throw new PlaceError("no ground found there");
  const spread = Math.max(...ys) - Math.min(...ys);
  if (spread > TOL.groundFlat) throw new PlaceError(`the ground under the footprint is not level (${r2(Math.min(...ys))} to ${r2(Math.max(...ys))} m): a slope, a kerb or something standing there`);
  // A tree or bush is authored with its pivot at ground level and its roots below it (a rowan's mesh starts
  // 0.39 m under the pivot): standing its mesh base on the ground floats the trunk (#924).
  if (isKind(prop, "vegetation")) return { y: samples[0].y, notes: [`ground ${r3(samples[0].y)} m (${r2(spread)} m across the footprint); vegetation: the pivot stands on it, the roots go below`] };
  // A building is authored the same way: its floor at the pivot, a foundation under it for slopes (the
  // newspaper booth's goes 1.06 m down). Standing that foundation on the ground puts the building on stilts.
  if (pivotOnGround(prop)) return { y: samples[0].y, notes: [`ground ${r3(samples[0].y)} m (${r2(spread)} m across the footprint); building: the pivot stands on it, the foundation goes below`] };
  return { y: samples[0].y - prop.bounds.min[1] * prop.scale, notes: [`ground ${r3(samples[0].y)} m (${r2(spread)} m across the footprint)`] };
}

// Lay props side by side along a surface's longer usable side, centred, `spacing` apart, none over an edge.
// Returns one restOn result per prop. `row` (-1..1) shifts the row across the other side.
export function arrangeOn(surface, props, opts = {}) {
  const top = opts.top ?? surfaceTop(surface.bounds, null);
  const s = surface.scale ?? 1;
  const inset = opts.inset ?? TOL.inset;
  const spacing = opts.spacing ?? 0.05;
  const room = [(top.rect.maxX - top.rect.minX) * s - inset * 2, (top.rect.maxZ - top.rect.minZ) * s - inset * 2];
  const axis = room[0] >= room[1] ? 0 : 1;
  const sizes = props.map((p) => {
    let yaw = opts.yaw ?? 0;
    let fp = footprintRect(p.bounds, p.scale, yaw);
    let size = [fp.max[0] - fp.min[0], fp.max[1] - fp.min[1]];
    // Too deep for the top but not when turned: turn it.
    if (opts.yaw == null && size[1 - axis] > room[1 - axis] && size[axis] <= room[1 - axis]) {
      yaw = 90;
      fp = footprintRect(p.bounds, p.scale, yaw);
      size = [fp.max[0] - fp.min[0], fp.max[1] - fp.min[1]];
    }
    return { yaw, size };
  });
  const total = sizes.reduce((a, b) => a + b.size[axis], 0) + spacing * (props.length - 1);
  const deepest = Math.max(...sizes.map((x) => x.size[1 - axis]));
  if (total > room[axis] + 1e-6 || deepest > room[1 - axis] + 1e-6) {
    throw new PlaceError(`they do not fit: ${props.length} side by side need ${r2(total)} x ${r2(deepest)} m and the top has ${r2(room[axis])} x ${r2(room[1 - axis])} m (${top.source}). Place fewer, scale them, or use a larger surface`);
  }
  const mid = [((top.rect.minX + top.rect.maxX) / 2) * s, ((top.rect.minZ + top.rect.maxZ) / 2) * s];
  let cursor = mid[axis] - total / 2;
  return props.map((p, i) => {
    const centre = [0, 0];
    centre[axis] = cursor + sizes[i].size[axis] / 2;
    centre[1 - axis] = mid[1 - axis] + ((opts.row ?? 0) * (room[1 - axis] - sizes[i].size[1 - axis])) / 2;
    cursor += sizes[i].size[axis] + spacing;
    return restOn(surface, p, { top, inset, yaw: sizes[i].yaw, center: centre });
  });
}

// Evenly spaced centres from a to b for footprints of the given widths along the row; throws when neighbours would touch.
export function rowCentres(a, b, widths, spacing = 0.05) {
  const len = Math.hypot(b[0] - a[0], b[1] - a[1]);
  const n = widths.length;
  if (n === 1) return [[(a[0] + b[0]) / 2, (a[1] + b[1]) / 2]];
  const step = len / (n - 1);
  for (let i = 0; i + 1 < n; i++) {
    const need = (widths[i] + widths[i + 1]) / 2 + spacing;
    if (step < need - 1e-6) throw new PlaceError(`the row is too short: ${n} props need ${r2(need)} m between centres and get ${r2(step)} m. Lengthen the row or place fewer`);
  }
  return widths.map((_, i) => [a[0] + ((b[0] - a[0]) * i) / (n - 1), a[1] + ((b[1] - a[1]) * i) / (n - 1)]);
}

// --------------------------------------------------------------------- offline checks

const related = (a, b) => {
  for (let p = a; p; p = p.parent) if (p === b) return true;
  for (let p = b; p; p = p.parent) if (p === a) return true;
  return false;
};

const isUnder = (e, top) => {
  for (let p = e; p; p = p.parent) if (p === top) return true;
  return false;
};

// What is wrong with a candidate before anything is written: prop overlaps (mesh bounds as oriented boxes),
// carriageways, door swings and walk-ups, scale, and a simulated body that will not stay put.
//   cand { name, prefab, x, y, z, yaw, scale, bounds, dynamic, self?, support?, hung? }
export function offlineProblems(cand, { ents = [], roads = [], doors = [], allowRoad = false } = {}) {
  const out = [];
  const kind = { name: cand.name || "", prefab: cand.prefab || "" };
  const box = boxOf(cand);
  if (cand.scale < LIMITS.scaleMin || cand.scale > LIMITS.scaleMax) out.push(`scale ${r2(cand.scale)} is outside ${LIMITS.scaleMin} to ${LIMITS.scaleMax}: use a prefab of the right size`);
  if (cand.dynamic && cand.support) {
    const size = [box.h[0] * 2, box.h[1] * 2, box.h[2] * 2];
    if (size[1] > Math.min(size[0], size[2]) * 2) out.push(`${labelOf(cand)} is a simulated rigid body ${r2(size[1])} m tall on a ${r2(Math.min(size[0], size[2]))} m base: it tips over on a raised surface when a client simulates it. Lay it on the ground (place ground)`);
  }
  if (!isKind(kind, "vegetation") && !isKind(kind, "building") && boxVolume(box) <= 40) {
    for (const e of ents) {
      if (!e.bounds || e === cand.self || e === cand.support || (cand.self && related(e, cand.self))) continue;
      if (Math.abs(e.x - cand.x) > 12 || Math.abs(e.z - cand.z) > 12) continue;
      if (isKind(e, "vegetation") || isKind(e, "building") || isKind(e, "surface") || e.tilted) continue;
      if (isKind(kind, "chain") && isKind(e, "chain")) continue;
      const other = boxOf(e);
      if (boxVolume(other) > 40 || boxVolume(other) < 1e-4) continue;
      const depth = obbPenetration(box, other);
      if (depth <= TOL.overlap) continue;
      const [small, big, bigEnt] = boxVolume(box) <= boxVolume(other) ? [box, other, e] : [other, box, kind];
      if (isKind(bigEnt, "holder") && boxVolume(small) < boxVolume(big) * 0.5 && insideFraction(small, big) > 0.6) continue;
      if (obbAabb(small).min[1] >= obbAabb(big).max[1] - TOL.overlap * 1.5) continue;
      out.push(`overlaps ${labelOf(e)} [${e.file}] by ${r2(depth)} m`);
    }
  }
  if (!allowRoad && !isKind(kind, "vehicle") && !isKind(kind, "roadFurniture") && !isKind(kind, "building") && box.h[1] >= 0.05) {
    const pts = [[box.c[0], box.c[2]], ...footprintCorners(cand.bounds, cand.scale, cand.yaw).map((p) => [cand.x + p[0], cand.z + p[1]])];
    for (const r of roads) {
      if (r.width >= LIMITS.roadMaxWidth || /Market|Square|Apron|Plaza|Yard/i.test(r.name)) continue;
      const d = Math.min(...pts.map((p) => polylineDistance(p[0], p[1], r.pts)));
      if (d < r.width / 2 - LIMITS.roadMargin) {
        out.push(`stands on the carriageway of ${r.name} (${r2(d)} m from its centre line, ${r.width} m wide). Move it to the verge, ${r2(r.width / 2 - d)} m or more further out`);
        break;
      }
    }
  }
  if (!isKind(kind, "chain") && boxVolume(box) <= 40 && box.h[1] >= 0.25 && !cand.hung) {
    for (const d of doors) {
      if (Math.abs(d.box.c[0] - box.c[0]) > 15 || Math.abs(d.box.c[2] - box.c[2]) > 15) continue;
      const swing = doorZone(d.box);
      if (!swing) continue;
      if (obbPenetration(swing, box) > LIMITS.door) {
        out.push(`stands in the swing of a door of ${d.root} (door at ${r2(d.box.c[0])}, ${r2(d.box.c[2])})`);
        break;
      }
      const ground = d.box.c[1] - d.box.h[1] < 1.2;
      const home = ents.find((e) => e.bounds && labelsOf(e).has(d.root) && Math.hypot(e.x - d.rp[0], e.z - d.rp[2]) < 1.5);
      const hb = home ? obbAabb(boxOf(home)) : null;
      const indoors = hb && box.c[0] > hb.min[0] && box.c[0] < hb.max[0] && box.c[2] > hb.min[2] && box.c[2] < hb.max[2];
      if (ground && !indoors && obbPenetration(doorZone(d.box, LIMITS.doorWalk), box) > LIMITS.door) {
        out.push(`stands in the walk-up to a door of ${d.root} (within ${LIMITS.doorWalk} m in front of the door at ${r2(d.box.c[0])}, ${r2(d.box.c[2])})`);
        break;
      }
    }
  }
  return out;
}

// ---------------------------------------------------------------------------- server

function loadRoads(root) {
  try {
    return parseRoads(readFileSync(layerFile(root, "Village_Roads.layer"), "utf8"));
  } catch {
    return [];
  }
}

function loadDoors() {
  return readJson(join(TMP, "doors.json"), { doors: [] }).doors ?? [];
}

export function parseRays(outText) {
  const rays = new Map();
  const doors = [];
  for (const raw of outText.split(/\r?\n/)) {
    const line = raw.trim();
    if (line.startsWith("door ")) doors.push(parseDoor(line.slice(5)));
    if (!line.startsWith("ray ")) continue;
    const sp = line.indexOf(" ", 4);
    const kv = parseKv(line.slice(sp + 1));
    rays.set(line.slice(4, sp), { d: Number(kv.d), len: Number(kv.len), hit: kv.hit, root: kv.root, p: String(kv.p).split(",").map(Number), sy: Number(kv.sy) });
  }
  return { rays, doors };
}

// One boot of the test server: the whole town measured (so the audit's pair checks see everything) plus the probe rays.
// `grid`: the command targets a Grid_*.layer, so the list is GridWorld's own layers and the server boots GridWorld
// (what `audit placement --grid` measures); a town run lists the playtest world's layers and boots that.
// `measure` is the server boot, replaceable so the selftest can see what the tool would send.
// `settle`: `settle <id> <token>` lines (settleLine): the server rests each entity by its measured mesh bottom
// (LF_PlaceSnap, LF_PlacementAudit.SettleLine) after the rays and BEFORE the entity rows, so the audit rows of the
// same boot measure the props already settled. The answers come back as `settles` (parseSettles).
// `records`: the entity list to measure when the caller already has it (a selftest that runs several boots over the same
// world reads the layers once); by default the layers are read here.
export function serverRun(rayLines = [], { grid = false, measure = measureTown, settle = [], records: given } = {}) {
  mkdirSync(TMP, { recursive: true });
  const records = given ?? (grid ? auditRecords({ grid: true }) : auditRecords({ annex: true }));
  // The probe goes through the pool like `test` (RAM admission, FIFO queue, a run budget). This PC goes first
  // while it has room (a probe is seconds; another machine adds a sync); under the RAM floor the pool sends it
  // to the machine with headroom, carrying in.txt up and out.txt back. Never pinned (`local: true` timed out
  // under the RAM floor, 2026-11-16).
  const run = measure(records, { outDir: TMP, extra: [...rayLines, ...settle], preferLocal: true, grid });
  if (run.outText == null) throw new PlaceError("the test server wrote no measurements (lines above). Run it from a worktree; `tools\\cli test --no-build --only LF_Test_PlacementAuditTown` shows why");
  const { rays, doors } = parseRays(run.outText);
  // doors.json is the town's door cache (loadDoors); GridWorld's doors must not replace it.
  if (doors.length && !grid) writeFileSync(join(TMP, "doors.json"), JSON.stringify({ at: new Date().toISOString(), doors }));
  const missingRays = rayLines.length - rays.size;
  if (missingRays > 0) throw new PlaceError(`the test server answered ${rays.size} of ${rayLines.length} probe rays: its scripts are older than this tool (run from a worktree at this commit)`);
  const settles = parseSettles(run.outText);
  const missingSettles = settle.length - settles.size;
  if (missingSettles > 0) throw new PlaceError(`the test server answered ${settles.size} of ${settle.length} settle lines: its scripts are older than this tool (run from a worktree at this commit)`);
  return { records, outText: run.outText, rays, doors, settles };
}

// `settle <id> y0=.. y1=.. gap=.. before=.. spread=.. on=.. found=..` (LF_PlacementAudit.SettleLine). y0/y1 are the
// entity's origin height before and after (the value of its `coords` line); gap is the contact gap re-measured after
// the move, before the gap it started with. `missing` (not found) and `nothing` (no support under its footprint) have no y1.
export function parseSettles(outText) {
  const out = new Map();
  for (const raw of String(outText).split(/\r?\n/)) {
    const line = raw.trim();
    if (!line.startsWith("settle ")) continue;
    const sp = line.indexOf(" ", 7);
    if (sp < 0) continue;
    const kv = parseKv(line.slice(sp + 1));
    const n = (v) => (v === undefined || !Number.isFinite(Number(v)) ? null : Number(v));
    out.set(line.slice(7, sp), { y0: n(kv.y0), y1: n(kv.y1), gap: n(kv.gap), before: n(kv.before), spread: n(kv.spread), on: kv.on ?? "", found: kv.found ?? "", missing: kv.missing === "1", nothing: kv.nothing === "1" });
  }
  return out;
}

// What LF_PlacementAudit.FindExcluded resolves to one entity: its name, or `@<prefab file>:x,y,z` for an unnamed one.
export const settleToken = (t) => (t.name ? t.name : `@${baseOf(t.prefab)}:${r3(t.x)},${r3(t.y)},${r3(t.z)}`);
export const settleLine = (id, t) => `settle ${id} ${settleToken(t)}`;

// The audit never judges these by their mesh bottom (agent-box/place-audit.mjs contactJudged): a tree stands by its pivot
// (the roots go below), a vehicle by its wheels, a building by its foundation, a ground plate or rock chain by its edge, a
// hung sign by its wall. Resting their mesh bottom would float the trunk or drop the sign, so a command leaves them where
// the geometry put them (`place settle` takes them only with --force). The reason, or "" when the prop is settled.
const SETTLE_EXEMPT = ["vehicle", "vegetation", "building", "surface", "chain"];
export const settleExempt = (t) => (t.hung ? "hung" : t.tilted ? "tilted" : SETTLE_EXEMPT.find((k) => isKind(t, k)) || "");

// `exclude`: what the ray passes through, the entity being re-placed: its name, or for an unnamed one
// `@<prefab>:x,y,z` (excludeOf), which LF_PlacementAudit.FindExcluded resolves to the entity at that spot.
export const excludeOf = (item) => {
  if (item.mode !== "move") return "";
  if (item.name) return item.name;
  const e = item.ent;
  return `@${baseOf(item.prefab)}:${r3(e.x)},${r3(e.y)},${r3(e.z)}`;
};
const rayLine = (id, from, to, exclude = "") => `ray ${id} ${from.map(r3).join(" ")} ${to.map(r3).join(" ")}${exclude ? ` ${exclude}` : ""}`;

// The placement audit on the entities just written. Fails on any problem the audit ranks for one of them or
// that names one of them, on a bottom more than TOL.rest from its support, and on a yaw the engine read differently.
// `grid`: the records are GridWorld's, judged at the grid bar like `audit placement --grid` (floating, sunk, unreachable).
export function judge(targets, records, outText, { allow = [], areas = [], roads = [], grid = false } = {}) {
  const res = analyse(records, outText, { allow, areas, roads });
  if (grid) res.ranked = gridBar(res.ranked);
  const rows = new Map();
  for (const raw of outText.split(/\r?\n/)) {
    const sp = raw.indexOf(" ");
    if (sp > 0 && /^\d+$/.test(raw.slice(0, sp))) rows.set(Number(raw.slice(0, sp)), parseRow(raw.slice(sp + 1)));
  }
  const out = [];
  for (const t of targets) {
    const problems = [];
    const idx = records.findIndex((e) => (t.name ? e.name === t.name : !e.name && e.prefab === t.prefab) && Math.hypot(e.x - t.x, e.z - t.z) < 0.02);
    const m = rows.get(idx);
    const label = t.name || baseOf(t.prefab);
    if (idx < 0 || !m) problems.push("the audit did not list it (is its layer skipped?)");
    else if (m.missing) problems.push("not in the world at that position: the prefab reference did not load (wrong GUID or path?)");
    else {
      for (const r of res.ranked) {
        const mine = r.name === label && Math.hypot(r.x - t.x, r.z - t.z) < 0.02;
        for (const p of r.problems) {
          if (mine) problems.push(p.text);
          else if (new RegExp(`\\b${label}\\b`).test(p.text)) problems.push(`${r.name}: ${p.text}`);
        }
      }
      // A tree's roots go below its pivot (onGround): judge it by its pivot, which the audit's own sunk rule covers.
      // In GridWorld a prop is judged the audit's way too (`audit placement --grid`, singleProblems): floating by its bounds
      // bottom, sunk only when its bounds bottom AND its pivot are under the support. A label sign's pole is meant to go
      // into the gravel mound beside its cell.
      const pivot = Number.isFinite(m.pgap) ? m.pgap : m.gap;
      let rest;
      if (grid) rest = m.gap > 0 ? m.gap : Math.min(0, Math.max(m.gap, pivot));
      else rest = isKind(t, "vegetation") || isKind(t, "building") ? Math.max(m.gap, pivot) : m.gap;
      if (!t.hung && !m.point && Math.abs(rest) > TOL.rest && !problems.some((p) => /floating|sunk/.test(p))) problems.push(`its base is ${r2(rest)} m ${rest > 0 ? "above" : "below"} ${m.on}`);
      if (t.hung && !m.backed) problems.push("nothing is behind it within 0.3 m: it hangs in the air");
      if (!m.point && !m.character) {
        const want = rot(t.yaw, 0, 1);
        const got = m.box.a[2];
        if (Math.hypot(got[0] - want[0], got[2] - want[1]) > 0.05) problems.push(`the engine reads its facing as ${r2(headingOf(got[0], got[2]))} deg, not ${t.yaw}`);
      }
    }
    out.push({ target: t, problems, measure: m });
  }
  return out;
}

// --------------------------------------------------------------------------------- cli

const VALUED = new Set(["layer", "name", "at", "near", "yaw", "facing", "face-to", "face", "along", "hang", "front", "gap", "floor", "reach", "count", "spacing", "move", "in", "scale", "row", "y-hint", "inset", "settle"]);

function parseArgs(argv) {
  const out = { _: [], flags: {} };
  for (let i = 0; i < argv.length; i++) {
    const a = argv[i];
    if (a.startsWith("--")) {
      const k = a.slice(2);
      out.flags[k] = VALUED.has(k) ? argv[++i] : true;
    } else out._.push(a);
  }
  return out;
}

const pair = (text, what) => {
  const p = String(text ?? "").split(",").map(Number);
  if (p.length !== 2 || p.some((v) => !Number.isFinite(v))) throw new PlaceError(`${what} must be x,z (two numbers, comma, no space)`);
  return p;
};

// The working set of one command: where the entities live (the layers, or one prefab with --in).
function openWorld(flags) {
  if (flags.in) {
    const rel = String(flags.in).replace(/\\/g, "/").replace(/^addons\/LifeFramework\//, "");
    const abs = join(ADDON, ...rel.split("/"));
    if (!existsSync(abs)) throw new PlaceError(`no prefab ${rel} in the addon`);
    return { prefabFile: abs, rel, ents: modelOf(ROOT, readFileSync(abs, "utf8"), rel, { prefabRoot: rel }), world: loadModel(ROOT) };
  }
  const ents = loadModel(ROOT);
  return { ents, world: ents };
}

// The props a command places: new ones from prefab references, or existing entities with --move.
function itemsOf(ctx, prefabArgs, flags) {
  const items = [];
  if (flags.move) {
    for (const name of String(flags.move).split(/,(?=[^\d.-])/)) {
      const ent = findEntity(ctx.ents, name);
      if (!ent.bounds) throw new PlaceError(`${name} has no mesh bounds (${ent.prefab || "no prefab"}): nothing to rest on a surface`);
      if (ent.tilted) throw new PlaceError(`${name} is tilted (angleX/angleZ): the tool places upright props only`);
      items.push({ mode: "move", ent, name: ent.name, prefab: ent.prefab, bounds: ent.bounds, scale: flags.scale ? Number(flags.scale) : ent.scale, setScale: flags.scale ? Number(flags.scale) : null, dynamic: ent.dynamic });
    }
    return items;
  }
  if (!prefabArgs.length) throw new PlaceError("give a prefab to place, or --move <Entity>");
  if (ctx.prefabFile) throw new PlaceError("--in re-places a prefab's existing children: use --move <Child>");
  if (!flags.layer) throw new PlaceError("--layer <File.layer> says which layer gets the new entity");
  if (!existsSync(layerFile(ROOT, String(flags.layer)))) throw new PlaceError(`no layer ${flags.layer} in DebugWorld_Layers, the pack world's layers or GridWorld_Layers (Grid_*)`);
  const count = Number(flags.count ?? 1);
  const list = prefabArgs.length === 1 && count > 1 ? Array(count).fill(prefabArgs[0]) : prefabArgs;
  const names = flags.name ? String(flags.name).split(",") : [];
  list.forEach((arg, i) => {
    const ref = resolveRef(ROOT, arg);
    const info = prefabInfo(ROOT, ref.path);
    if (!info.bounds) throw new PlaceError(`${ref.path} has no mesh the tool can measure (${info.error || "no MeshObject in its chain"})`);
    const name = names.length === 1 && list.length > 1 ? `${names[0]}_${i + 1}` : names[i] ?? "";
    if (name && ctx.world.some((e) => e.name === name)) throw new PlaceError(`an entity named ${name} exists already; --move ${name} re-places it`);
    items.push({ mode: "new", ref, info, name, prefab: ref.path, layer: String(flags.layer), bounds: info.bounds, scale: flags.scale ? Number(flags.scale) : info.scale, setScale: flags.scale ? Number(flags.scale) : null, dynamic: info.dynamic });
  });
  return items;
}

function loadCache() {
  return readJson(CACHE_FILE, {});
}

// The surface's real top: from the cache, else by probing a world entity with that mesh (one server boot).
function topOf(ctx, surface, flags, { force = false } = {}) {
  if (!surface.bounds) throw new PlaceError(`${labelOf(surface)} has no mesh bounds: it is not a surface`);
  const cache = loadCache();
  if (cache[surface.mesh] && !force) return surfaceTop(surface.bounds, cache[surface.mesh]);
  const host = surface.isPrefabRoot || surface.tilted ? ctx.world.find((e) => e.mesh === surface.mesh && !e.tilted && (e.name || e.prefab)) : surface;
  if (flags["no-verify"] && !force) return surfaceTop(surface.bounds, null);
  if (!host) {
    console.log(`  no world entity uses ${surface.mesh}: its top comes from mesh bounds`);
    return surfaceTop(surface.bounds, null);
  }
  const { cells } = surfaceGrid(host.bounds);
  const topY = host.y + host.bounds.max[1] * host.scale + 0.4;
  const lowY = host.y + host.bounds.min[1] * host.scale - 0.1;
  const lines = cells.map((c, k) => {
    const [dx, dz] = rot(host.yaw, c.lx * host.scale, c.lz * host.scale);
    return rayLine(`s${k}`, [host.x + dx, topY, host.z + dz], [host.x + dx, lowY, host.z + dz]);
  });
  console.log(`  probing the top of ${labelOf(host)} (${cells.length} rays, one test-server boot)`);
  const run = serverRun(lines, { grid: gridWorldOf([host.file]) });
  const entry = cacheFromRays(host, cells.map((_, k) => run.rays.get(`s${k}`)));
  const next = loadCache();
  next[surface.mesh] = { ...entry, from: labelOf(host), at: new Date().toISOString().slice(0, 10) };
  const sorted = Object.fromEntries(Object.keys(next).sort().map((k) => [k, next[k]]));
  // One line per mesh: two branches that each probed a surface merge as two added lines.
  writeFileSync(CACHE_FILE, `{\n${Object.entries(sorted).map(([k, v]) => `${JSON.stringify(k)}: ${JSON.stringify(v)}`).join(",\n")}\n}\n`);
  return surfaceTop(surface.bounds, entry);
}

// The offline checks on every plan of one command. Prints each plan (unless `quiet`) and its problems; true when any has one.
function review(ctx, plans, flags, { quiet = false } = {}) {
  // GridWorld has no roads and its own doors (the town's would only mark grid props "on the carriageway").
  const grid = !ctx.prefabFile && itemsGrid(plans.map((p) => p.item));
  const roads = grid ? [] : loadRoads(ROOT);
  const doors = ctx.doors ?? (grid ? [] : loadDoors());
  const staged = [];
  // Entities this command moves leave their old spots: they are not obstacles for each other.
  const moving = plans.map((p) => p.item.ent).filter(Boolean);
  let blocked = false;
  for (const p of plans) {
    const it = p.item;
    const cand = { name: it.name, prefab: it.prefab, x: p.x, y: p.y, z: p.z, yaw: p.yaw, scale: it.scale, bounds: it.bounds, dynamic: it.dynamic, self: it.ent ?? null, support: p.support ?? null, hung: Boolean(p.hung) };
    const others = (ctx.prefabFile ? ctx.ents : [...ctx.world, ...staged]).filter((e) => !moving.some((m) => m !== it.ent && isUnder(e, m)));
    const found = offlineProblems(cand, { ents: others, roads: ctx.prefabFile ? [] : roads, doors: ctx.prefabFile ? [] : doors, allowRoad: Boolean(flags["allow-road"]) });
    const label = it.name || baseOf(it.prefab);
    if (!quiet || found.length) console.log(`${it.mode === "move" ? "move" : "new "} ${label} -> coords ${num(p.x)} ${num(p.y)} ${num(p.z)} angleY ${num(p.yaw)}${it.scale !== 1 ? ` scale ${num(it.scale)}` : ""}`);
    if (!quiet) {
      for (const n of p.notes ?? []) console.log(`     ${n}`);
      if (it.dynamic) console.log("     simulated rigid body: clients may move it; confirm in a shot");
    }
    for (const f of found) console.log(`     PROBLEM ${f}`);
    if (found.length) blocked = true;
    staged.push({ ...cand, file: it.layer ?? it.ent?.file, self: undefined, parent: null, tilted: false, mesh: null });
  }
  return blocked;
}

// The offline checks, the write, the audit, and the rollback: shared by every placing command.
function commit(ctx, plans, flags) {
  const mode = settleModeOf(flags);
  const snap = mode === "snap";
  if (mode === "physics") physicsTargets(plans, { grid: !ctx.prefabFile && itemsGrid(plans.map((p) => p.item)) });
  const blocked = review(ctx, plans, flags);
  if (blocked && !flags.force) {
    console.log("place: not written (problems above). Fix the request, or --force to write anyway.");
    return 1;
  }
  if (flags.dry) {
    console.log(`place: dry run, nothing written${snap ? " (the contact settle runs on the write, in the audit boot)" : ""}${mode === "physics" ? " (the physics settle runs on the write, in a Workbench play session)" : ""}.`);
    return 0;
  }
  if (mode === "physics") nameForPhysics(ctx, plans);
  // Write, keeping each file's original text for the rollback.
  const originals = new Map();
  const edit = (file, fn) => {
    if (!originals.has(file)) originals.set(file, readFileSync(file, "utf8"));
    writeFileSync(file, fn(readFileSync(file, "utf8")));
  };
  for (const p of plans) {
    const it = p.item;
    // Where the entity's block is after this write, for the settle step: its name, or its prefab and coords line.
    const at = (file, coords) => ({ file, target: it.name || { prefab: it.prefab, coordsText: coords.map(num).join(" ") }, coords });
    if (it.mode === "move") {
      const par = it.ent.parent;
      let coords = [p.x, p.y, p.z];
      let yaw = p.yaw;
      if (par) {
        const [lx, lz] = unrot(par.yaw, p.x - par.x, p.z - par.z);
        coords = [lx, p.y - par.y, lz];
        yaw = p.yaw - par.yaw;
      } else if (Number.isFinite(p.ty) && frameOf(ROOT, gameVfsSync(), it.prefab ?? it.ent?.prefab) === "terrain") coords = [p.x, r3(p.y - p.ty), p.z];
      edit(ctx.prefabFile ?? layerFile(ROOT, it.ent.file), (t) => setTransform(t, it.ent.name || it.ent, { coords, yaw, scale: it.setScale ?? null }));
      p.at = at(ctx.prefabFile ?? layerFile(ROOT, it.ent.file), coords);
    } else {
      // The layer holds y in the prefab's own frame (tools/lib/height-frame.mjs): a RELATIVE_Y prefab counts from the terrain.
      // The town and the grid stand on flat terrain at 0, where both frames agree; a probed ground height is used when there is one.
      const ly = frameOf(ROOT, gameVfsSync(), it.prefab) === "terrain" && Number.isFinite(p.ty) ? r3(p.y - p.ty) : p.y;
      edit(layerFile(ROOT, it.layer), (t) => appendEntity(t, { cls: it.info.cls, name: it.name, guid: it.ref.guid, path: it.ref.path, coords: [p.x, ly, p.z], yaw: p.yaw, scale: it.setScale }));
      p.at = at(layerFile(ROOT, it.layer), [p.x, ly, p.z]);
    }
  }
  const files = [...originals.keys()].map((f) => f.slice(ROOT.length + 1).replace(/\\/g, "/"));
  if (flags["no-verify"] || ctx.prefabFile) {
    if (snap) console.log("settle: skipped (no audit boot to run it in); the height is the probed one. Run tools\\cli place settle <names> before shipping.");
    console.log(`place: wrote ${files.join(", ")} (not audited${ctx.prefabFile ? ": a prefab's children are checked offline; validate-prop-on-surface covers them" : "; run tools\\cli place verify <names> before shipping"}).`);
    return 0;
  }
  if (mode === "physics") {
    if (!runPhysicsSettle(plans, originals)) return 1;
    // The audit judges a static prop at the spot it was probed; a body at rest after the simulation (a log on its end
    // 2.9 m up) is exactly what the simulation decided, so there is no audit boot after it: look at it (\`look contact\`).
    console.log(`place: placed ${files.join(", ")}; physics-rested, not audited (tools\\cli look contact grid:<slug> --entities <names> shows it).`);
    return 0;
  }
  const targets = plans.map((p) => ({ name: p.item.name, prefab: p.item.prefab, x: r3(p.x), y: r3(p.y), z: r3(p.z), yaw: p.yaw, hung: Boolean(p.hung) }));
  // The contact settle (#2954): the same boot rests each prop by its measured mesh bottom (LF_PlaceSnap) before the audit
  // rows measure it, and its height is what the layer keeps. Hung, tilted and pivot-stood props (settleExempt) keep the probed height.
  const settleIdx = [];
  const lines = [];
  plans.forEach((p, i) => {
    if (!snap) return;
    const why = settleExempt({ name: p.item.name, prefab: p.item.prefab, hung: p.hung });
    if (why) console.log(`settle ${p.item.name || baseOf(p.item.prefab)}: left at the probed height (${why}: the audit judges it another way)`);
    else {
      settleIdx.push(i);
      lines.push(settleLine(`s${i}`, targets[i]));
    }
  });
  let verdict;
  try {
    const judged = runJudge(targets, { grid: itemsGrid(plans.map((p) => p.item)), settle: lines });
    verdict = judged.verdict;
    for (const i of settleIdx) {
      const s = judged.run.settles.get(`s${i}`);
      const label = targets[i].name || baseOf(targets[i].prefab);
      const res = settleResult(s, plans[i].at.coords[1]);
      if (!res.ok) {
        console.log(`settle ${label}: ${res.why}; kept the probed height`);
        continue;
      }
      edit(plans[i].at.file, (t) => setCoordsY(t, plans[i].at.target, res.y));
      console.log(`settle ${label}: y ${num(plans[i].at.coords[1])} -> ${num(res.y)} (contact ${cmOf(s.before)} before, ${cmOf(s.gap)} after, on ${s.on})`);
    }
  } catch (e) {
    for (const [file, text] of originals) writeFileSync(file, text);
    throw e;
  }
  const bad = verdict.filter((v) => v.problems.length);
  for (const v of verdict) {
    const m = v.measure;
    const label = v.target.name || baseOf(v.target.prefab);
    if (!v.problems.length) console.log(`audit ${label}: clean (on ${m.on}, gap ${r3(m.gap)} m${m.backed ? ", backed" : ""})`);
    else for (const p of v.problems) console.log(`audit ${label}: ${p}`);
  }
  if (bad.length && !flags.keep) {
    for (const [file, text] of originals) writeFileSync(file, text);
    console.log(`place: the audit flagged ${bad.length} placement(s); ${files.join(", ")} restored. --keep leaves a flagged placement in the file.`);
    return 1;
  }
  console.log(`place: ${bad.length ? "kept (flagged)" : "placed and audited"} in ${files.join(", ")}.`);
  return bad.length ? 1 : 0;
}

// --settle physics (#3065): each placed prop is a dynamic body; a hidden Workbench plays the grid world, simulates it to
// rest and writes its coords and `angles` into the layer (tools/visual/place-settle.mjs). Grid layers of the core
// GridWorld only (never a town layer), and a body that is not simulated has no physics rest (use the default snap).
export function physicsTargets(plans, { grid = true } = {}) {
  if (!grid) throw new PlaceError("--settle physics works in GridWorld (Grid_*.layer) only, never a town layer");
  const pack = plans.some((p) => layerFile(ROOT, p.item.mode === "move" ? p.item.ent?.file : p.item.layer).startsWith(join(ROOT, PACK_GRID_LAYERS)));
  if (pack) throw new PlaceError("--settle physics runs in the core GridWorld; a pack cell's layer is not simulated yet");
  const bad = plans.filter((p) => !p.item.dynamic).map((p) => p.item.name || baseOf(p.item.prefab));
  if (bad.length) throw new PlaceError(`--settle physics is for simulated rigid bodies (a log, a bag); ${bad.join(", ")} is static: place it with the default --settle snap in a separate command`);
  return plans;
}

// Gives each new body a layer name (the plugin finds its entity by name): <layer>_<Prefab>_<n>, unique in the world.
function nameForPhysics(ctx, plans) {
  const taken = new Set((ctx.world ?? []).map((e) => e.name).filter(Boolean));
  for (const p of plans) {
    const it = p.item;
    if (it.name || (it.mode === "move" && it.ent?.name)) continue;
    const layerName = String(it.layer || it.ent?.file || "Grid").replace(/\.layer$/, "");
    let n = 1;
    while (taken.has(`${layerName}_${baseOf(it.prefab)}_${n}`)) n++;
    it.name = `${layerName}_${baseOf(it.prefab)}_${n}`;
    taken.add(it.name);
  }
}

// The physics run: after the write, before the audit. A failed run restores every file (the editor save can rewrite
// a layer); the runner itself puts back the layers it was not asked to change.
function runPhysicsSettle(plans, originals) {
  const names = plans.map((p) => p.item.name || p.item.ent?.name);
  const run = spawnSync(process.execPath, [join(ROOT, "tools", "visual", "place-settle.mjs"), "settle", ...names], { cwd: ROOT, stdio: "inherit", windowsHide: true });
  if (run.status === 0) return true;
  for (const [file, text] of originals) writeFileSync(file, text);
  console.log("place: the physics settle failed; the files are restored (nothing written).");
  return false;
}

// `settle`: settle lines for the same boot (serverRun). Returns the verdicts and the run (its `settles`).
function runJudge(targets, { grid = false, settle = [] } = {}) {
  const run = serverRun([], { grid, settle });
  const allow = readJson(join(ROOT, "agent-box", "place-audit-allow.json"), { allow: [] }).allow ?? [];
  const areas = readJson(join(ROOT, "agent-box", "areas.json"), { areas: [] }).areas ?? [];
  return { run, verdict: judge(targets, run.records, run.outText, { allow, areas, roads: grid ? [] : loadRoads(ROOT), grid }) };
}

// --settle snap (the default): the height is the one LF_PlaceSnap rests the prop at. --settle off keeps the probed height.
const CONTACT_MAX = LIMITS.contact;
// Settle is for centimetres (the spike's worst hover was 8.7 cm).
const MAX_MOVE = 0.25;
const cmOf = (v) => `${r2(v * 100)} cm`;

// What one settle answer means for the layer: the new `coords` height (the old one plus the move the server made, so the
// parent's frame and a group's offset do not matter), or why not. A gap over 1 cm after the move is a failed verify.
export function settleResult(s, coordsY, { force = false } = {}) {
  if (!s || s.missing) return { ok: false, why: "not in the world at its layer position (did the prefab reference load?)" };
  if (s.nothing || s.y0 === null || s.y1 === null) return { ok: false, why: "nothing under its footprint within 0.6 m; left where it is" };
  if (!Number.isFinite(s.gap) || Math.abs(s.gap) > CONTACT_MAX) return { ok: false, why: `still ${cmOf(s.gap)} off its support (${s.on}) after the move; not written. Support varies ${cmOf(s.spread ?? 0)} under it: a lip, an edge or a slope` };
  if (Math.abs(s.y1 - s.y0) > MAX_MOVE && !force) return { ok: false, why: `would move it ${cmOf(s.y1 - s.y0)} (over ${MAX_MOVE * 100} cm): a hung prop or the wrong support (${s.on})? Not written; --force writes it anyway` };
  return { ok: true, y: coordsY + (s.y1 - s.y0) };
}
export function settleModeOf(flags) {
  const mode = String(flags.settle ?? "snap");
  if (mode !== "snap" && mode !== "off" && mode !== "physics") throw new PlaceError(`--settle is snap (default), off or physics, not ${mode}`);
  return mode;
}

function relYawOf(flags, surface) {
  if (flags.facing != null) return normYaw(yawForFacing(parseHeading(flags.facing), flags.front ?? "+z") - surface.yaw);
  return flags.yaw != null ? Number(flags.yaw) : 0;
}

function cmdOn(args, flags) {
  const [surfaceName, ...prefabs] = args;
  if (!surfaceName) throw new PlaceError("usage: place on <surface> <prefab> --layer L.layer | place on <surface> --move <Entity>");
  const ctx = openWorld(flags);
  const surface = findEntity(ctx.ents, surfaceName);
  const items = itemsOf(ctx, prefabs, flags);
  if (items.length !== 1) throw new PlaceError("place on takes one prop; use place arrange on for several");
  const top = topOf(ctx, surface, flags);
  const at = flags.at && /^-?[\d.]+,-?[\d.]+$/.test(flags.at) ? pair(flags.at, "--at") : flags.at;
  const res = restOn(surface, items[0], { top, at, near: flags.near ? pair(flags.near, "--near") : null, yaw: relYawOf(flags, surface), inset: flags.inset ? Number(flags.inset) : undefined, allowOverhang: Boolean(flags["allow-overhang"]) });
  return commit(ctx, [{ ...res, item: items[0], support: surface }], flags);
}

function cmdArrange(args, flags) {
  const [mode, ...rest] = args;
  const ctx = openWorld(flags);
  if (mode === "on") {
    const [surfaceName, ...prefabs] = rest;
    if (!surfaceName) throw new PlaceError("usage: place arrange on <surface> <prefab>... --layer L.layer");
    const surface = findEntity(ctx.ents, surfaceName);
    const items = itemsOf(ctx, prefabs, flags);
    const top = topOf(ctx, surface, flags);
    let row = 0;
    if (flags.at && flags.at !== "center") {
      const head = parseHeading(flags.at);
      const [lx, lz] = unrot(surface.yaw, Math.sin(head * D2R), Math.cos(head * D2R));
      const longX = (top.rect.maxX - top.rect.minX) >= (top.rect.maxZ - top.rect.minZ);
      row = Math.sign(Math.round(longX ? lz : lx));
    }
    const placed = arrangeOn(surface, items, { top, spacing: flags.spacing ? Number(flags.spacing) : undefined, yaw: flags.yaw != null ? Number(flags.yaw) : undefined, row });
    return commit(ctx, placed.map((res, i) => ({ ...res, item: items[i], support: surface })), flags);
  }
  if (mode === "row") {
    const [aText, bText, ...prefabs] = rest;
    const a = pair(aText, "the row start");
    const b = pair(bText, "the row end");
    const items = itemsOf(ctx, prefabs, flags);
    const yaw = groundYaw(flags, null);
    const along = [b[0] - a[0], b[1] - a[1]].map((v) => v / (Math.hypot(b[0] - a[0], b[1] - a[1]) || 1));
    const widths = items.map((it) => {
      const pts = footprintCorners(it.bounds, it.scale, yaw).map((p) => p[0] * along[0] + p[1] * along[1]);
      return Math.max(...pts) - Math.min(...pts);
    });
    const centres = rowCentres(a, b, widths, flags.spacing ? Number(flags.spacing) : undefined);
    return groundPlans(ctx, items.map((item, i) => ({ item, at: centres[i], yaw })), flags);
  }
  throw new PlaceError("usage: place arrange on <surface> <prefab>... | place arrange row <x1,z1> <x2,z2> <prefab>...");
}

function groundYaw(flags, at) {
  if (flags["face-to"] != null && at) {
    const to = pair(flags["face-to"], "--face-to");
    return yawForFacing(headingOf(to[0] - at[0], to[1] - at[1]), flags.front ?? "+z");
  }
  if (flags.facing != null) return yawForFacing(parseHeading(flags.facing), flags.front ?? "+z");
  return flags.yaw != null ? normYaw(Number(flags.yaw)) : 0;
}

// Where a footprint is probed for ground: its centre first (a mesh is not always centred on its pivot), then its corners
// pulled 10% in. `at` is where the footprint centre goes; the pivot follows from the mesh. Shared with the island slot
// writer of `mapper import` (tools/mapper/island.mjs), which probes the island's terrain through the same points.
export function groundProbePoints(item, at, yaw) {
  const fp = footprintRect(item.bounds, item.scale, yaw);
  const mid = [(fp.min[0] + fp.max[0]) / 2, (fp.min[1] + fp.max[1]) / 2];
  const pivot = [at[0] - mid[0], at[1] - mid[1]];
  const pts = [at, ...footprintCorners(item.bounds, item.scale, yaw).map((p) => [pivot[0] + mid[0] + (p[0] - mid[0]) * 0.9, pivot[1] + mid[1] + (p[1] - mid[1]) * 0.9])];
  return { pivot, pts };
}

// Ground placements: one probe boot for every footprint's heights, then the shared commit.
function groundPlans(ctx, wants, flags) {
  if (ctx.prefabFile) throw new PlaceError("--in works on a prefab's children: use place on root");
  const hintOf = (at) => {
    if (flags["y-hint"] != null) return Number(flags["y-hint"]);
    const near = ctx.world.filter((e) => !e.parent && Math.hypot(e.x - at[0], e.z - at[1]) < 25).sort((p, q) => Math.hypot(p.x - at[0], p.z - at[1]) - Math.hypot(q.x - at[0], q.z - at[1]))[0];
    return near ? near.y : 0;
  };
  const lines = [];
  const early = [];
  wants.forEach((w, i) => {
    // The centre of the footprint first (a mesh is not always centred on its pivot), then its corners pulled 10% in.
    const gp = groundProbePoints(w.item, w.at, w.yaw);
    w.pivot = gp.pivot;
    const pts = gp.pts;
    const y0 = hintOf(w.at);
    early.push({ x: w.pivot[0], y: isKind(w.item, "vegetation") ? y0 : y0 - w.item.bounds.min[1] * w.item.scale, z: w.pivot[1], yaw: w.yaw, item: w.item });
    pts.forEach((p, k) => lines.push(rayLine(`g${i}_${k}`, [p[0], y0 + 3, p[1]], [p[0], y0 - 8, p[1]], excludeOf(w.item))));
  });
  // Roads, doors and neighbours do not depend on the exact height: refuse those before booting the server.
  if (review(ctx, early, flags, { quiet: true }) && !flags.force) {
    console.log("place: not written (problems above). Pick another spot, or --force to write anyway.");
    return 1;
  }
  console.log(`  probing the ground (${lines.length} rays, one test-server boot)`);
  const run = serverRun(lines, { grid: itemsGrid(wants.map((w) => w.item)) });
  ctx.doors = run.doors;
  const plans = wants.map((w, i) => {
    const samples = [0, 1, 2, 3, 4].map((k) => {
      const ray = run.rays.get(`g${i}_${k}`);
      const hitY = ray.d < ray.len - 0.001 ? ray.p[1] : -Infinity;
      return { y: Math.max(hitY, ray.sy), hit: ray.d < ray.len - 0.001 && hitY >= ray.sy - 0.02 ? ray.root : "terrain" };
    });
    const res = onGround({ samples, prop: w.item });
    const under = samples[0].hit;
    const notes = [...res.notes];
    if (under !== "terrain" && under !== "none") notes.push(`standing on ${under}`);
    // The terrain under the footprint centre: what a RELATIVE_Y prefab's layer y counts from (tools/lib/height-frame.mjs).
    return { x: w.pivot[0], y: res.y, z: w.pivot[1], yaw: w.yaw, notes, item: w.item, ty: run.rays.get(`g${i}_0`)?.sy };
  });
  return commit(ctx, plans, flags);
}

function cmdGround(args, flags) {
  const [atText, ...prefabs] = args;
  const at = pair(atText, "the spot");
  const ctx = openWorld(flags);
  const items = itemsOf(ctx, prefabs, flags);
  if (items.length !== 1) throw new PlaceError("place ground takes one prop; use place arrange row for several");
  return groundPlans(ctx, [{ item: items[0], at, yaw: groundYaw(flags, at) }], flags);
}

// `place ground-many <plan.json> --layer L.layer [--y-hint 0] [--no-verify]`: every prop of a plan in ONE command, so one probe
// boot, one offline review and one write for the lot (the per-prop `ground` boots a test server each: 4 props took 3.5 min,
// #3851). The plan is a JSON array of { "at": [x, z], "prefab": "{GUID}path.et", "yaw": deg, "name": "Entity_Name" }. All or
// nothing: one prop the checks refuse (or ground that is not level) stops the batch with nothing written, and the caller
// can fall back to `ground` per prop to name it.
function cmdGroundMany(args, flags) {
  const [file] = args;
  if (!file) throw new PlaceError("usage: place ground-many <plan.json> --layer L.layer   (plan: [{ at: [x, z], prefab, yaw, name }])");
  if (!existsSync(resolve(file))) throw new PlaceError(`no plan file ${file}`);
  let rows;
  try {
    rows = JSON.parse(readFileSync(resolve(file), "utf8"));
  } catch (e) {
    throw new PlaceError(`${file} is not JSON (${e.message})`);
  }
  if (!Array.isArray(rows) || !rows.length) throw new PlaceError(`${file} holds no rows: expected a JSON array of { at, prefab, yaw, name }`);
  const names = new Set();
  for (const r of rows) {
    if (!r || !Array.isArray(r.at) || r.at.length !== 2 || r.at.some((v) => !Number.isFinite(v)) || typeof r.prefab !== "string") throw new PlaceError("every plan row needs at: [x, z] (numbers) and a prefab string");
    if (r.name) {
      if (names.has(r.name)) throw new PlaceError(`the plan names ${r.name} twice`);
      names.add(r.name);
    }
  }
  const ctx = openWorld(flags);
  const wants = rows.map((r) => ({ item: itemsOf(ctx, [r.prefab], { ...flags, name: r.name ?? "" })[0], at: r.at, yaw: normYaw(Number(r.yaw ?? 0)) }));
  return groundPlans(ctx, wants, flags);
}

function cmdAgainst(args, flags) {
  const [targetName, ...prefabs] = args;
  if (!targetName || (!flags.near && !flags.face)) throw new PlaceError("usage: place against <target> <prefab> --layer L.layer (--near x,z | --face north [--along 0.5]) [--hang h]");
  const ctx = openWorld(flags);
  if (ctx.prefabFile) throw new PlaceError("--in works on a prefab's children: use place on root");
  const target = findEntity(ctx.ents, targetName);
  if (!target.bounds) throw new PlaceError(`${targetName} has no mesh bounds`);
  const items = itemsOf(ctx, prefabs, flags);
  if (items.length !== 1) throw new PlaceError("place against takes one prop");
  const item = items[0];
  const near = flags.near ? pair(flags.near, "--near") : null;
  const face = faceNormal(target, { near, face: flags.face ?? null });
  const { n, t } = face;
  const yaw = yawForFacing(headingOf(n[0], n[1]), flags.front ?? "+z");
  const reach = flags.reach ? Number(flags.reach) : 6;
  let start = near;
  if (!start) {
    const along = flags.along != null ? Number(flags.along) : 0.5;
    const out = face.half[0] + 1;
    const side = -face.half[1] + along * 2 * face.half[1];
    start = [face.centre[0] + n[0] * out + t[0] * side, face.centre[1] + n[1] * out + t[1] * side];
  }
  const hang = flags.hang != null ? Number(flags.hang) : null;
  const corners = footprintCorners(item.bounds, item.scale, yaw).map((c) => c[0] * t[0] + c[1] * t[1]);
  const width = Math.max(...corners) - Math.min(...corners);
  const height = (item.bounds.max[1] - item.bounds.min[1]) * item.scale;
  const y0 = flags.floor != null ? Number(flags.floor) : target.y;
  const lats = [];
  const nLat = Math.max(3, Math.ceil(width / 0.3) + 1);
  for (let i = 0; i < nLat; i++) lats.push(-width / 2 + 0.03 + ((width - 0.06) * i) / (nLat - 1));
  const hs = [];
  for (let h = y0 - 0.5; h <= y0 + (hang ?? 0) + height + 1.0; h += 0.15) hs.push(h);
  const lines = [];
  const meta = [];
  const exclude = excludeOf(item);
  lats.forEach((lat, i) => hs.forEach((h, j) => {
    const from = [start[0] + t[0] * lat, h, start[1] + t[1] * lat];
    lines.push(rayLine(`w${i}_${j}`, from, [from[0] - n[0] * reach, h, from[2] - n[1] * reach], exclude));
    meta.push({ id: `w${i}_${j}`, lat, h });
  }));
  const steps = Math.floor(reach / 0.2);
  for (let k = 0; k <= steps; k++) {
    const p = [start[0] - n[0] * k * 0.2, start[1] - n[1] * k * 0.2];
    lines.push(rayLine(`f${k}`, [p[0], y0 + 1.3, p[1]], [p[0], y0 - 2, p[1]], exclude));
  }
  console.log(`  probing the ${r2(headingOf(n[0], n[1]))} deg face of ${targetName} from ${r2(start[0])}, ${r2(start[1])} (${lines.length} rays, one test-server boot)`);
  const run = serverRun(lines, { grid: itemsGrid([item]) });
  ctx.doors = run.doors;
  const seen = (ray) => ray.d < ray.len - 0.001;
  const nameOfHit = (ray) => (ray.root && ray.root !== "GenericEntity" && ray.root !== "none" ? ray.root : ray.hit);
  const own = new Set([target.name, target.prefab ? baseOf(target.prefab) : null].filter(Boolean));
  const rays = meta.map((m) => ({ lat: m.lat, h: m.h, d: seen(run.rays.get(m.id)) ? run.rays.get(m.id).d : Infinity, label: nameOfHit(run.rays.get(m.id)), own: own.has(run.rays.get(m.id).root) }));
  const floors = [];
  for (let k = 0; k <= steps; k++) {
    const ray = run.rays.get(`f${k}`);
    floors.push({ dist: k * 0.2, y: Math.max(seen(ray) ? ray.p[1] : -Infinity, ray.sy) });
  }
  const res = againstWall({ rays, floors, prop: item, yaw, n, hang, gap: flags.gap != null ? Number(flags.gap) : undefined, allowUneven: Boolean(flags["allow-uneven"]) });
  const plan = {
    x: start[0] - n[0] * res.along + t[0] * res.lat,
    y: res.y,
    z: start[1] - n[1] * res.along + t[1] * res.lat,
    yaw,
    notes: [...res.notes, `facing ${r2(headingOf(n[0], n[1]))} deg (front taken as ${flags.front ?? "+z"}; confirm the front in a shot)`],
    item,
    hung: hang != null,
  };
  return commit(ctx, [plan], flags);
}

// `place settle <entity>... [--layer L.layer] [--dry] [--force]`: re-settle props a layer already has (#2954). One test-server
// boot for the batch: each entity is measured with LF_PlaceSnap, moved so its mesh bottom rests on the support under its
// footprint, and measured again. A prop whose re-measured gap is over 1 cm, or that has nothing under it, is not written;
// for the rest only the height on the `coords` line changes (x, z, angleY, scale and every other byte stay).
// A move over MAX_MOVE is refused without --force: settle is for centimetres, and a long move means a hung prop (a board on a wall),
// a prop standing on another settled prop, or the wrong support.
function cmdSettle(args, flags) {
  if (!args.length) throw new PlaceError("usage: place settle <entity>... [--layer L.layer] [--dry] [--force]   (--layer picks the layer when a name is in several)");
  const layer = flags.layer ? String(flags.layer).split(/[\/]/).pop() : null;
  const world = loadModel(ROOT);
  const pool = layer ? world.filter((e) => e.file === layer) : world;
  if (layer && !pool.length) throw new PlaceError(`no entities in layer ${layer} (DebugWorld_Layers, the pack town's layers or a Grid_*.layer)`);
  const items = [];
  for (const e of args.map((spec) => findEntity(pool, spec))) {
    const why = e.bounds ? settleExempt(e) : "no mesh bounds";
    if (why && !(flags.force && e.bounds)) {
      console.log(`settle ${labelOf(e)}: skipped (${why}${why === "no mesh bounds" ? "" : ": the audit judges it another way; --force settles it anyway"})`);
      continue;
    }
    items.push(e);
  }
  if (!items.length) {
    console.log("settle: nothing to settle");
    return 1;
  }
  const grid = gridWorldOf(items.map((e) => e.file));
  console.log(`  settling ${items.length} prop(s) (one test-server boot)`);
  const run = serverRun([], { grid, settle: items.map((e, i) => settleLine(`e${i}`, e)) });
  const originals = new Map();
  let bad = 0;
  let moved = 0;
  items.forEach((e, i) => {
    const label = labelOf(e);
    const s = run.settles.get(`e${i}`);
    const file = layerFile(ROOT, e.file);
    const coords = e.coordsText.split(/\s+/).map(Number);
    const res = settleResult(s, coords[1], { force: Boolean(flags.force) });
    if (!res.ok) {
      bad++;
      console.log(`settle ${label}: ${res.why}`);
      return;
    }
    const y = res.y;
    console.log(`settle ${label}: y ${num(coords[1])} -> ${num(y)} (${cmOf(s.before)} off before, ${cmOf(s.gap)} after, on ${s.on})${flags.dry ? " [dry]" : ""}`);
    if (flags.dry || Math.abs(y - coords[1]) < 0.0005) return;
    if (!originals.has(file)) originals.set(file, readFileSync(file, "utf8"));
    writeFileSync(file, setCoordsY(readFileSync(file, "utf8"), e.name || e, y));
    moved++;
  });
  console.log(`place settle: ${flags.dry ? "dry run, nothing written" : `${moved} moved`}${bad ? `, ${bad} not settled` : ""}.`);
  return bad ? 1 : 0;
}

// Every vanilla prefab (one the addon does not hold) an entity in the layers is placed from, measured once from the
// .xob headers. A loadout-slot or inventory prefab is not a placed prop (tools/lib/layer-prefabs.mjs).
export function vanillaPrefabs(root = ROOT) {
  const set = new Set();
  for (const { path } of modelLayerPaths(root)) {
    for (const p of layerEntityPrefabs(readFileSync(path, "utf8"))) {
      if (!existsSync(join(ADDON, p)) && !existsSync(join(root, "addons", "LF_Everon1989", p))) set.add(p);
    }
  }
  return [...set].sort();
}

// `place measure` MERGES into prefab-bounds.json (#4506): it replaces only the rows of the prefabs it measured. Rows other
// branches added for prefabs no layer places (a payphone, medicine, a backpack a script spawns) used to vanish on a full
// re-measure and agents hand-inserted them again. `doc` is the file as read, `measured` the new rows by prefab path,
// `noMesh` the measured paths with no mesh. A path measured now is first removed from both lists, then goes where it belongs.
const BOUNDS_NOTE = "Mesh bounds of the vanilla prefabs the layers use, written by `tools/cli place measure` and read by prefabInfo so place does not re-measure. Re-run after a layer starts using a new vanilla prefab. unmeasured: no mesh (managers, road generators).";

export function readBoundsDoc(file = BOUNDS_FILE) {
  if (!existsSync(file)) return { unmeasured: [], prefabs: {} };
  let doc;
  try {
    doc = JSON.parse(readFileSync(file, "utf8"));
  } catch (e) {
    throw new PlaceError(`${file} is not valid JSON (${e.message}); fix or restore it before measuring: place measure never overwrites rows it cannot read`);
  }
  return { unmeasured: Array.isArray(doc.unmeasured) ? doc.unmeasured : [], prefabs: doc.prefabs && typeof doc.prefabs === "object" ? doc.prefabs : {} };
}

export function mergeBoundsDoc(doc, measured, noMesh) {
  const prefabs = { ...doc.prefabs };
  const gone = new Set([...Object.keys(measured), ...noMesh]);
  for (const p of gone) delete prefabs[p];
  Object.assign(prefabs, measured);
  const unmeasured = new Set((doc.unmeasured ?? []).filter((p) => !gone.has(p)));
  for (const p of noMesh) unmeasured.add(p);
  const sorted = Object.fromEntries(Object.entries(prefabs).sort(([a], [b]) => (a < b ? -1 : a > b ? 1 : 0)));
  return { unmeasured: [...unmeasured].sort(), prefabs: sorted };
}

export function renderBoundsDoc(doc) {
  const rows = Object.entries(doc.prefabs).map(([k, v]) => `  ${JSON.stringify(k)}: ${JSON.stringify(v)}`);
  return ["{", ` "_note": ${JSON.stringify(BOUNDS_NOTE)},`, ` "unmeasured": ${JSON.stringify(doc.unmeasured)},`, ' "prefabs": {', rows.join(",\n"), " }", "}", ""].join("\n");
}

// `file` and `measure` are replaceable so the selftest runs the whole command on a scratch file with fixed answers.
export function cmdMeasure(args = [], { file = BOUNDS_FILE, measure = (p) => prefabInfo(ROOT, p, { fresh: true }), vanilla = vanillaPrefabs } = {}) {
  const doc = readBoundsDoc(file);
  const paths = args.length ? args : vanilla();
  const measured = {};
  const noMesh = [];
  const missing = [];
  for (const path of paths) {
    const info = measure(path);
    if (args.length && !info.found) missing.push(path);
    if (!info.bounds) {
      noMesh.push(path);
      continue;
    }
    measured[path] = { cls: info.cls, mesh: info.mesh, bounds: { min: info.bounds.min.map(r3), max: info.bounds.max.map(r3) }, scale: info.scale, dynamic: info.dynamic };
  }
  if (missing.length) throw new PlaceError(`no such prefab: ${missing.join(", ")} (a path like Prefabs/Props/X.et with the real folder casing); nothing written`);
  const next = mergeBoundsDoc(doc, measured, noMesh);
  const kept = Object.keys(next.prefabs).filter((p) => !(p in measured)).length;
  writeFileSync(file, renderBoundsDoc(next));
  console.log(`place measure: ${Object.keys(measured).length} vanilla prefabs measured, ${kept} other rows kept -> ${file}`);
  if (noMesh.length) console.log(`  no mesh bounds (kept out, measured on demand): ${noMesh.join(", ")}`);
  return 0;
}

function cmdBounds(args) {
  const [arg] = args;
  if (!arg) throw new PlaceError("usage: place bounds <prefab|entity>");
  let subject;
  const ents = loadModel(ROOT);
  const ent = ents.filter((e) => e.name === arg);
  if (ent.length === 1) subject = { label: `${arg} [${ent[0].file}] at ${num(ent[0].x)} ${num(ent[0].y)} ${num(ent[0].z)} yaw ${num(ent[0].yaw)}`, prefab: ent[0].prefab, mesh: ent[0].mesh, bounds: ent[0].bounds, scale: ent[0].scale, dynamic: ent[0].dynamic };
  else {
    const ref = resolveRef(ROOT, arg);
    const info = prefabInfo(ROOT, ref.path);
    subject = { label: `{${ref.guid}}${ref.path} (${info.cls})`, prefab: ref.path, mesh: info.mesh, bounds: info.bounds, scale: info.scale, dynamic: info.dynamic };
  }
  console.log(subject.label);
  if (!subject.bounds) {
    console.log("  no mesh bounds");
    return 1;
  }
  const b = subject.bounds;
  const s = subject.scale;
  console.log(`  mesh ${subject.mesh}`);
  console.log(`  size ${r3((b.max[0] - b.min[0]) * s)} x ${r3((b.max[1] - b.min[1]) * s)} x ${r3((b.max[2] - b.min[2]) * s)} m (x, y, z) at scale ${s}`);
  console.log(`  bounds min ${b.min.map((v) => r3(v * s)).join(" ")} max ${b.max.map((v) => r3(v * s)).join(" ")} (pivot at 0 0 0; base ${r3(b.min[1] * s)} m from the pivot)`);
  console.log(`  rigid body: ${subject.dynamic ? "simulated (clients can move it; it can tip or roll)" : "static or none"}`);
  const cached = loadCache()[subject.mesh];
  if (cached) {
    const top = surfaceTop(b, cached);
    console.log(`  as a surface: top ${r3(top.y * s)} m, usable ${r2((top.rect.maxX - top.rect.minX) * s)} x ${r2((top.rect.maxZ - top.rect.minZ) * s)} m (${top.source}, ${cached.at})`);
  }
  return 0;
}

function cmdProbe(args, flags) {
  const [name] = args;
  if (!name) throw new PlaceError("usage: place probe <surface entity>");
  const ctx = openWorld(flags);
  const surface = findEntity(ctx.ents, name);
  const top = topOf(ctx, surface, flags, { force: true });
  const s = surface.scale;
  console.log(`${name}: top ${r3(top.y * s)} m above its pivot (mesh bounds top ${r3(surface.bounds.max[1] * s)} m), usable ${r2((top.rect.maxX - top.rect.minX) * s)} x ${r2((top.rect.maxZ - top.rect.minZ) * s)} m of ${r2((surface.bounds.max[0] - surface.bounds.min[0]) * s)} x ${r2((surface.bounds.max[2] - surface.bounds.min[2]) * s)} m (${top.source}); cached for ${surface.mesh}`);
  return 0;
}

function cmdVerify(args) {
  if (!args.length) throw new PlaceError("usage: place verify <entity>...");
  const ents = loadModel(ROOT);
  const found = args.map((name) => findEntity(ents, name));
  const targets = args.map((name, i) => {
    const e = found[i];
    return { name, prefab: e.prefab, x: r3(e.x), y: r3(e.y), z: r3(e.z), yaw: e.yaw, hung: false, tilted: e.tilted };
  });
  const { verdict } = runJudge(targets, { grid: gridWorldOf(found.map((e) => e.file)) });
  let bad = 0;
  for (const v of verdict) {
    // A hung thing is judged by the audit's own mounted rule, not by the tool's rest tolerance.
    const problems = v.problems.filter((p) => !(v.measure?.backed && /^its base is/.test(p)) && !(v.target.tilted && /facing/.test(p)));
    if (!problems.length) console.log(`audit ${v.target.name}: clean (on ${v.measure.on}, gap ${r3(v.measure.gap)} m${v.measure.backed ? ", backed" : ""})`);
    else {
      bad++;
      for (const p of problems) console.log(`audit ${v.target.name}: ${p}`);
    }
  }
  return bad ? 1 : 0;
}

const USAGE = `usage: tools\\cli place <command>   (docs/placement-tool.md)
  on <surface> <prefab> --layer L.layer [--name N] [--at center|north|south-east|u,v] [--near x,z] [--yaw deg | --facing north|deg]
  against <target> <prefab> --layer L.layer (--near x,z | --face north [--along 0..1]) [--hang m] [--front +z|-z|+x|-x] [--allow-uneven]
  ground <x,z> <prefab> --layer L.layer [--yaw deg | --facing north|deg | --face-to x,z] [--allow-road]
  ground-many <plan.json> --layer L.layer   every prop of a JSON plan ([{ at, prefab, yaw, name }]) in one probe boot and one write
  arrange on <surface> <prefab>... --layer L.layer [--count n] [--spacing m] [--at north]
  arrange row <x1,z1> <x2,z2> <prefab>... --layer L.layer [--yaw deg]
  bounds <prefab|entity> | probe <surface> | verify <entity>...
  measure [<prefab>...]   merge mesh bounds into tools/place/prefab-bounds.json: every vanilla prefab the layers use, or only the named ones; rows it did not measure stay
  settle <entity>... [--layer L.layer] [--dry] [--force]   rest props by their measured mesh bottom; only the coords height changes
  --settle snap|off|physics (on|ground|arrange|against: height from the contact settle, the default; the probed height; or a rigid body simulated to rest in Workbench play, GridWorld only)
  --move <Entity>[,...] re-places existing entities; --in <Prefabs/X.et> works on a prefab's children (surface: root)
  --dry  --no-verify  --keep  --force  --scale s`;

export async function main(argv) {
  const [cmd, ...rest] = argv;
  const { _: args, flags } = parseArgs(rest);
  try {
    if (cmd === "on") return cmdOn(args, flags);
    if (cmd === "against") return cmdAgainst(args, flags);
    if (cmd === "ground") return cmdGround(args, flags);
    if (cmd === "ground-many") return cmdGroundMany(args, flags);
    if (cmd === "arrange") return cmdArrange(args, flags);
    if (cmd === "bounds") return cmdBounds(args, flags);
    if (cmd === "measure") return cmdMeasure(args);
    if (cmd === "probe") return cmdProbe(args, flags);
    if (cmd === "verify") return cmdVerify(args, flags);
    if (cmd === "settle") return cmdSettle(args, flags);
  } catch (e) {
    if (!(e instanceof PlaceError)) throw e;
    console.log(`place: ${e.message}`);
    return 1;
  }
  console.log(USAGE);
  return 1;
}

if (process.argv[1] && resolve(process.argv[1]) === fileURLToPath(import.meta.url)) {
  main(process.argv.slice(2)).then((c) => process.exit(c ?? 0));
}
