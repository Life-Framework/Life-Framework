// Reads layer files for hideout stashes and base doors (#5528, validate-stash-bound).
import { readdirSync, readFileSync } from "node:fs";
import { join, relative } from "node:path";

export const DOOR_REACH_M = 30;
const STASH_PREFAB = "Prefabs/Props/Hideouts/LF_HideoutStash.et";

function walk(dir, out) {
  let entries;
  try {
    entries = readdirSync(dir, { withFileTypes: true });
  } catch {
    return out;
  }
  for (const e of entries) {
    const p = join(dir, e.name);
    if (e.isDirectory()) walk(p, out);
    // A debug-grid slice cell (Grid_slice_*) is a look showcase nobody leases.
    else if (e.name.endsWith(".layer") && !e.name.startsWith("Grid_slice_")) out.push(p);
  }
  return out;
}

// Top-level entities of a layer: a header line at column 0, its body up to the next header.
export function parseLayer(text) {
  const entities = [];
  let current = null;
  for (const line of text.split("\n")) {
    const header = line.match(/^(\w+)(?: (\w+))?(?: : "([^"]*)")? \{/);
    if (header) {
      current = { name: header[2] || "(unnamed)", prefab: header[3] || "", body: [] };
      entities.push(current);
      continue;
    }
    if (current) current.body.push(line);
  }
  for (const e of entities) {
    const body = e.body.join("\n");
    const coords = body.match(/^ coords (-?[\d.]+) (-?[\d.]+) (-?[\d.]+)/m);
    e.coords = coords ? [Number(coords[1]), Number(coords[2]), Number(coords[3])] : null;
    e.isStash = e.prefab.endsWith(STASH_PREFAB);
    e.hasHideoutId = /^\s*m_sHideoutId "[^"]+"/m.test(body);
    e.isBaseDoor = /LF_HideoutDoorComponent/.test(body) && /^\s*m_bOrganizationHideout 1/m.test(body);
  }
  return entities;
}

function distance(a, b) {
  return Math.hypot(a[0] - b[0], a[1] - b[1], a[2] - b[2]);
}

// Stashes with no m_sHideoutId and no base door within DOOR_REACH_M in the same layer.
export function findUnboundStashes(addonsDir) {
  const bad = [];
  let stashes = 0;
  for (const file of walk(addonsDir, [])) {
    const text = readFileSync(file, "utf8").replace(/\r/g, "");
    const entities = parseLayer(text);
    const where = relative(addonsDir, file).replace(/\\/g, "/");
    // A stash the parser did not read as a top-level row ($grp child, quoted id header) fails rather than pass unseen.
    const mentioned = text.split("\n").filter((l) => l.includes(STASH_PREFAB)).length;
    if (mentioned > entities.filter((e) => e.isStash).length) {
      bad.push({ file: where, name: "(unparsed)", nearest: "unread by this checker (make it a top-level row)" });
    }
    const doors = entities.filter((e) => e.isBaseDoor && e.coords);
    for (const s of entities.filter((e) => e.isStash)) {
      stashes++;
      if (s.hasHideoutId) continue;
      let nearest = Infinity;
      if (s.coords) for (const d of doors) nearest = Math.min(nearest, distance(s.coords, d.coords));
      if (nearest <= DOOR_REACH_M) continue;
      const shown = Number.isFinite(nearest) ? `${nearest.toFixed(1)} m` : "far";
      bad.push({ file: relative(addonsDir, file).replace(/\\/g, "/"), name: s.name, nearest: shown });
    }
  }
  return { bad, stashes };
}
