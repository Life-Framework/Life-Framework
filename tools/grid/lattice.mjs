// tools/grid/lattice.mjs: the lattice of grid cells and the frame drawn on it (#1810, epic #1802).
//
// The lattice (constants and cell maths) is a leaf module: tools/lib/world-zones.mjs imports and
// re-exports it. The frame is GridWorld_Layers/Grid_frame.layer, written from here:
//   - GridMarker_cXrY  a pole plate at each cell's west edge reading its id (c3r1); the inner cells of a multi-column claim on their east edge;
//   - GridPlate_cXrY   the plate above it: the slug of the cell's claim, FREE, or BLOCKED;
//   - GridPath_rR_N    gravel mounds in a line along the south edge of each row (not on or through a claim spanning several cells);
//   - GridMapBoard     at the gate spawn, listing cell to system.
// The frame is one claim, tools/grid/cells/frame.json, whose cell is "lattice": the checks accept its
// entities anywhere inside the lattice rectangle instead of inside one cell.
//
//   node tools/grid/lattice.mjs write   rewrite Grid_frame.layer from the claims and layers on disk
//   node tools/grid/lattice.mjs check   exit 1 when the file on disk is not what `write` would write
//   node tools/grid/lattice.mjs list    the map `grid list` prints, plus the marker names
//
// The plates are a snapshot of the claims: run `write` after claiming a cell to refresh them.

import { existsSync, mkdirSync, readFileSync, writeFileSync } from "node:fs";
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";
import { frameSpawnLines } from "./cell-spawn.mjs";

// Cells: an 11 x 7 lattice of 12 m squares from 22,22 (2 m inside the annex fence). Each cell holds a
// 10 m fenced yard (1 m in from its edges) with a 5 m gap on the side facing the annex centre.
// The lattice grew east from 7 to 11 columns (capacity, 2026-11-16): existing cells keep their ids and
// coordinates, so every old claim stands. Growing again: raise `cols`, move the Annex.layer east wall
// (GRID.x1 below follows), `node tools/grid/lattice.mjs write`. The terrain (GridTerrain, 257 x 257 points
// at 2 m = 512 m) is far larger than the grid; keep GRID inside 0..512 (tools/validation/grid-world-selftest.mjs).
// GRID_CENTRE stays where it was so no old cell's gap flips to another side.
// It grew east from 25 to 29 columns for the authoring bays (2026-11-21, see AUTHORING below): c0r0 to c24r6 keep their ids and coordinates.
// It grew east from 29 to 32 columns when the free cells ran out again (2026-11-23, #4541): c29r0 to c31r6 are ordinary cells, x 370..406; east wall x 412.
// It grew east from 32 to 38 columns when #5670 found no free 3 x 2 block (2026-12-01): c32r0 to c37r6 are 42 ordinary cells, x 406..478; east wall x 484. A 6 x 7 block is free, so several 3 x 2 buildings fit.
export const CELL = { size: 12, origin: 22, cols: 38, rows: 7, inset: 1, fence: 5 };
export const GRID_CENTRE = [66, 66];
// The outer fence (Annex.layer): 2 m outside the lattice on the west and south, 6 m on the east and north
// (the north gate and the track in through it live in that margin). x 20..160, z 20..112.
export const FENCE_MARGIN = { low: 2, high: 6 };
export const GRID_FENCE = {
  x0: CELL.origin - FENCE_MARGIN.low,
  z0: CELL.origin - FENCE_MARGIN.low,
  x1: CELL.origin + CELL.cols * CELL.size + FENCE_MARGIN.high,
  z1: CELL.origin + CELL.rows * CELL.size + FENCE_MARGIN.high,
};
export const TERRAIN_SIZE = 512;

// Authoring bays: the east end of the lattice, c25 to c28, rows r0 to r5, is cut into 2 x 2 bays (c25r0, c27r0, c25r2, c27r2, c25r4, c27r4).
// `town author` (and only it, with `grid place ... --bay`) claims a bay for the copy of a vanilla building a shop is made around; the claim
// carries "authoring": true. The kit is the source of truth: `town author extract` frees the bay, `town author --reopen <kit>` builds it again.
// `grid place` for any other claim never takes one (allocate in tools/lib/world-zones.mjs), so the bays cannot fill up with test cells.
export const AUTHORING = { col0: 25, cols: 4, row0: 0, rows: 6, bay: [2, 2] };
// The bays: [{ id (the claim's cell, its south-west corner), span, cells }].
export function authoringBays() {
  const [w, h] = AUTHORING.bay;
  const out = [];
  for (let r = AUTHORING.row0; r + h <= AUTHORING.row0 + AUTHORING.rows; r += h) {
    for (let c = AUTHORING.col0; c + w <= AUTHORING.col0 + AUTHORING.cols; c += w) {
      const cells = [];
      for (let dr = 0; dr < h; dr++) for (let dc = 0; dc < w; dc++) cells.push(cellId(c + dc, r + dr));
      out.push({ id: cellId(c, r), span: [w, h], cells });
    }
  }
  return out;
}
// A cell id inside the authoring region (any cell of any bay).
export const isAuthoringCell = (id) => authoringBays().some((b) => b.cells.includes(id));
// A claim is an authoring claim when it says so.
export const isAuthoringClaim = (c) => !!c && c.authoring === true;
// A claim that sits exactly on one bay (its corner and its 2 x 2 span).
export const isBayClaim = (c) => !!c && authoringBays().some((b) => b.id === c.cell && claimSpan(c)?.w === b.span[0] && claimSpan(c)?.h === b.span[1]);

export const FRAME_SLUG = "frame";
export const FRAME_CELL = "lattice";
export const FRAME_LAYER = "Grid_frame.layer";
export const isFrameClaim = (c) => !!c && c.slug === FRAME_SLUG;

export const cellId = (col, row) => `c${col}r${row}`;

// A claim may cover several cells for a big item (a 33 x 19 m hotel): "cell" is its low corner (west, south)
// and "span": [cols, rows] its size; no "span" is one cell. The claim's cells are a rectangle.
export function claimSpan(c) {
  const s = c && Array.isArray(c.span) ? c.span : [1, 1];
  const w = Number(s[0]);
  const h = Number(s[1]);
  return Number.isInteger(w) && Number.isInteger(h) && w >= 1 && h >= 1 ? { w, h } : null;
}

export function parseCellId(id) {
  const m = /^c(\d+)r(\d+)$/.exec(String(id));
  if (!m) return null;
  const col = Number(m[1]);
  const row = Number(m[2]);
  if (col >= CELL.cols || row >= CELL.rows) return null;
  return { col, row };
}

export function cellBounds(col, row) {
  const x0 = CELL.origin + col * CELL.size;
  const z0 = CELL.origin + row * CELL.size;
  return { x0, z0, x1: x0 + CELL.size, z1: z0 + CELL.size };
}

// The cell ids a claim covers (empty when the anchor or the span is bad or the block leaves the lattice).
export function claimCellIds(c) {
  const p = c && c.cell ? parseCellId(c.cell) : null;
  const s = claimSpan(c);
  if (!p || !s || p.col + s.w > CELL.cols || p.row + s.h > CELL.rows) return [];
  const out = [];
  for (let r = 0; r < s.h; r++) for (let k = 0; k < s.w; k++) out.push(cellId(p.col + k, p.row + r));
  return out;
}

// The claim's rectangle (the span's cells joined), or null.
export function claimRect(c) {
  const p = c && c.cell ? parseCellId(c.cell) : null;
  const s = claimSpan(c);
  if (!p || !s || !claimCellIds(c).length) return null;
  const a = cellBounds(p.col, p.row);
  const b = cellBounds(p.col + s.w - 1, p.row + s.h - 1);
  return { id: c.cell, col: p.col, row: p.row, w: s.w, h: s.h, x0: a.x0, z0: a.z0, x1: b.x1, z1: b.z1 };
}

export function allCells() {
  const out = [];
  for (let row = 0; row < CELL.rows; row++) for (let col = 0; col < CELL.cols; col++) out.push({ id: cellId(col, row), col, row, ...cellBounds(col, row) });
  return out;
}

// The whole lattice as one rectangle (x 22..154, z 22..106).
export const latticeRect = () => {
  const a = cellBounds(0, 0);
  const b = cellBounds(CELL.cols - 1, CELL.rows - 1);
  return { x0: a.x0, z0: a.z0, x1: b.x1, z1: b.z1 };
};

export const markerName = (col, row) => `GridMarker_${cellId(col, row)}`;
export const plateName = (col, row) => `GridPlate_${cellId(col, row)}`;
export const MAP_BOARD = "GridMapBoard";

// ------------------------------------------------------------------ the frame

const SIGN = { cls: "GenericEntity", ref: "{B7B489CA36A0E9F8}Prefabs/Props/Signs/LF_Sign_PolePlate.et", component: "{026619B31213409D}", baseY: 0.505 };
// GravelPile_01_base (a 8.3 x 5 m mound) scaled to a 2.5 x 1.5 m strip, laid end to end.
const GRAVEL = { cls: "StaticModelEntity", ref: "{D93A7286584E122C}Prefabs/Props/Construction/GravelPile_01/GravelPile_01_base.et", scale: 0.3, step: 2.4, y: 0.025, pivotX: 0.13 };
// Compass word -> the angleY a sign takes to face it (a sign's front is +z; north is +z, east +x).
export const YAW = { north: 0, east: 90, south: 180, west: 270 };
// Gate spawn (Gamemode.layer Spawn_Grid_Gate: 74,108 facing south): the board stands 3.5 m in front of it, facing it.
export const BOARD_AT = [74, 104.5];

const COLOURS = {
  marker: { rim: [0.1, 0.1, 0.1], paint: [0.25, 0.6, 0.95], text: [0.05, 0.05, 0.05] },
  claimed: { rim: [0.1, 0.1, 0.1], paint: [0.95, 0.78, 0.1], text: [0.1, 0.1, 0.1] },
  free: { rim: [0.1, 0.1, 0.1], paint: [0.4, 0.8, 0.4], text: [0.05, 0.05, 0.05] },
  bay: { rim: [0.1, 0.1, 0.1], paint: [0.7, 0.45, 0.9], text: [0.05, 0.05, 0.05] },
  blocked: { rim: [0.1, 0.1, 0.1], paint: [0.62, 0.62, 0.62], text: [0.1, 0.1, 0.1] },
  board: { rim: [0.1, 0.1, 0.1], paint: [0.95, 0.95, 0.9], text: [0.05, 0.05, 0.05] },
};

const num = (v) => {
  const r = Math.round(v * 1000) / 1000;
  return String(Object.is(r, -0) ? 0 : r);
};

// What a plate reads for each cell: the claim's slug, FREE, or BLOCKED (legacy stations or reserved ground).
// `claims` is readCells(); `blocked` a Set of cell ids that blockers() rejects.
export function cellStates(claims, blocked = new Set()) {
  const bySlug = new Map(claims.filter((c) => c.slug && !c.error && !isFrameClaim(c)).flatMap((c) => claimCellIds(c).map((id) => [id, c.slug])));
  return allCells().map((c) => {
    const slug = bySlug.get(c.id);
    const state = slug ? "claimed" : blocked.has(c.id) ? "blocked" : isAuthoringCell(c.id) ? "bay" : "free";
    return { ...c, state, label: slug ?? state };
  });
}

// The map board's title: cell to system, the claimed cells only (the plates carry the rest).
export function boardLabel(states) {
  const claimed = states.filter((s) => s.state === "claimed").map((s) => `${s.id} ${s.label}`);
  return `map ${claimed.length ? claimed.join(", ") : "no cells claimed"}`;
}

function signBlock(name, id, at, yaw, colour) {
  const lines = [
    `${SIGN.cls} ${name} : "${SIGN.ref}" {`,
    " components {",
    `  LF_SignComponent "${SIGN.component}" {`,
    `   m_sSignId "grid:${id}"`,
    `   m_vRimColor ${colour.rim.join(" ")}`,
    `   m_vPaintColor ${colour.paint.join(" ")}`,
    `   m_vTextColor ${colour.text.join(" ")}`,
    "  }",
    " }",
    ` coords ${num(at[0])} ${SIGN.baseY} ${num(at[1])}`,
  ];
  if (yaw) lines.push(` angleY ${yaw}`);
  lines.push("}");
  return lines;
}

// The rectangles of the claims that cover more than one cell (a building the size of a pub or a hostel): the joined cells of
// each slug. The gravel path is not laid on or inside one: it would stand in the building (the marker poles keep one per
// cell, the inner ones on the claim's east edge, because grid/frame-labels wants a marker and a plate in every cell).
export function spanRects(states) {
  const bySlug = new Map();
  for (const s of states) if (s.state === "claimed") bySlug.set(s.label, [...(bySlug.get(s.label) ?? []), s]);
  return [...bySlug.values()]
    .filter((cells) => cells.length > 1)
    .map((cells) => ({ x0: Math.min(...cells.map((c) => c.x0)), z0: Math.min(...cells.map((c) => c.z0)), x1: Math.max(...cells.map((c) => c.x1)), z1: Math.max(...cells.map((c) => c.z1)) }));
}

// The rectangle of every authoring bay, free or claimed (card #3961): a building copy stands centred in its bay, so a gravel path
// along the row line through the bay middle ran under it and the audit flagged the building as sunk.
export const bayRects = () => authoringBays().map((b) => claimRect({ cell: b.id, span: b.span }));

// Every entity of the frame: [{ name, x, z }] with `lines` of layer text. Pure.
export function framePlan(states) {
  const out = [];
  const spans = [...spanRects(states), ...bayRects()];
  // On or inside a span claim's rectangle: the edge counts, a path laid on it is half in the building.
  const inSpan = (x, z) => spans.some((r) => x >= r.x0 && x <= r.x1 && z >= r.z0 && z <= r.z1);
  const claimAt = new Map(states.filter((s) => s.state === "claimed").map((s) => [`${s.col}_${s.row}`, s.label]));
  for (const c of states) {
    // The west edge, in the 2 m corridor between columns: marker 1.5 m and plate 3.5 m north of the row's path. A claim
    // spanning columns has no corridor inside it: a cell whose west neighbour is the same claim is marked on its east
    // edge instead (for two columns, the claim's own east edge), so the signs stay out of a building that fills the
    // claim (the bank's 17 m office stood c12r1's marker and plate in its corridor, #2278).
    const inner = c.state === "claimed" && claimAt.get(`${c.col - 1}_${c.row}`) === c.label;
    const edgeX = inner ? c.x1 - 0.5 : c.x0 + 0.5;
    const mAt = [edgeX, c.z0 + 1.5];
    const pAt = [edgeX, c.z0 + 3.5];
    out.push({ name: markerName(c.col, c.row), x: mAt[0], z: mAt[1], lines: signBlock(markerName(c.col, c.row), c.id, mAt, YAW.south, COLOURS.marker) });
    out.push({ name: plateName(c.col, c.row), x: pAt[0], z: pAt[1], lines: signBlock(plateName(c.col, c.row), c.label, pAt, YAW.south, COLOURS[c.state]) });
  }
  const r = latticeRect();
  const slugAt = new Map(states.filter((s) => s.state === "claimed").map((s) => [`${s.col}_${s.row}`, s.label]));
  for (let row = 0; row < CELL.rows; row++) {
    const z = cellBounds(0, row).z0;
    const n = Math.floor((r.x1 - r.x0 - 2 * 1.2) / GRAVEL.step) + 1;
    for (let k = 0; k < n; k++) {
      const x = r.x0 + 1.2 + k * GRAVEL.step - GRAVEL.pivotX;
      // The path stops at a multi-cell claim: its props may stand on the line between two of its rows, and the building
      // fills the strip along its own edges.
      const col = Math.min(CELL.cols - 1, Math.max(0, Math.floor((x - CELL.origin) / CELL.size)));
      const above = slugAt.get(`${col}_${row - 1}`);
      if (above && above === slugAt.get(`${col}_${row}`)) continue;
      if (inSpan(x, z)) continue;
      const name = `GridPath_r${row}_${k + 1}`;
      out.push({ name, x, z, lines: [`${GRAVEL.cls} ${name} : "${GRAVEL.ref}" {`, ` coords ${num(x)} ${GRAVEL.y} ${num(z)}`, ` scale ${GRAVEL.scale}`, "}"] });
    }
  }
  out.push(frameSpawnLines());
  out.push({ name: MAP_BOARD, x: BOARD_AT[0], z: BOARD_AT[1], lines: signBlock(MAP_BOARD, boardLabel(states), BOARD_AT, YAW.north, COLOURS.board) });
  return out;
}

export function frameLayerText(states) {
  const head = "// The grid frame (#1810): cell markers and plates, a gravel path along each row and the map board at the gate spawn.";
  const how = "// Written by `node tools/grid/lattice.mjs write` (tools/grid/lattice.mjs); the plates are a snapshot of the claims, so write again after claiming a cell. Debug zone: low look bar.";
  return `${[head, how, ...framePlan(states).flatMap((e) => e.lines)].join("\n")}\n`;
}

export const frameClaimText = (created) => `${JSON.stringify({ slug: FRAME_SLUG, cell: FRAME_CELL, layer: FRAME_LAYER, rows: 0, created }, null, 2)}\n`;

// ------------------------------------------------------------------ the tool (reads the tree)

async function stateOnDisk(root) {
  const Z = await import("../lib/world-zones.mjs");
  const { loadWorld } = await import("../../agent-box/layers.mjs");
  const { gridLayerDirs } = await import("../lib/worlds.mjs");
  const dirs = gridLayerDirs(root).filter((d) => existsSync(d));
  const ents = dirs.length ? loadWorld(root, dirs) : [];
  const claims = Z.readCells(root);
  const blocked = new Set(allCells().filter((c) => !claims.some((x) => x.cell === c.id) && Z.blockers(c, ents).length).map((c) => c.id));
  return { Z, claims, states: cellStates(claims, blocked) };
}

export async function main(argv, { root }) {
  const [sub = "list"] = argv;
  const { Z, claims, states } = await stateOnDisk(root);
  const layerFile = join(root, Z.GRID_LAYERS, FRAME_LAYER);
  const claimFile = join(root, Z.CELLS_DIR, `${FRAME_SLUG}.json`);
  const text = frameLayerText(states);
  if (sub === "write") {
    mkdirSync(dirname(layerFile), { recursive: true });
    mkdirSync(dirname(claimFile), { recursive: true });
    writeFileSync(layerFile, text);
    const old = claims.find(isFrameClaim);
    if (!existsSync(claimFile)) writeFileSync(claimFile, frameClaimText(old?.created ?? new Date().toISOString().slice(0, 10)));
    console.log(`lattice: wrote ${Z.GRID_LAYERS}/${FRAME_LAYER} (${framePlan(states).length} entities) and ${Z.CELLS_DIR}/${FRAME_SLUG}.json`);
    return 0;
  }
  if (sub === "check") {
    const now = existsSync(layerFile) ? readFileSync(layerFile, "utf8") : null;
    if (now === text) {
      console.log("lattice: the frame matches the claims");
      return 0;
    }
    console.log(`lattice: ${FRAME_LAYER} is ${now == null ? "missing" : "out of date"}; run node tools/grid/lattice.mjs write`);
    return 1;
  }
  states.forEach((s) => console.log(`${s.id.padEnd(5)} ${s.label.padEnd(28)} ${markerName(s.col, s.row)}`));
  console.log(boardLabel(states));
  return 0;
}

const isMain = process.argv[1] && fileURLToPath(import.meta.url) === process.argv[1];
if (isMain) {
  const root = join(dirname(fileURLToPath(import.meta.url)), "..", "..");
  main(process.argv.slice(2), { root }).then((code) => process.exit(code));
}
