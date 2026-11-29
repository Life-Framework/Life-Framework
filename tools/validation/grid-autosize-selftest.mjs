// tools/validation/grid-autosize-selftest.mjs
// inputs: tools/grid/autosize.mjs, tools/commands/grid.mjs, tools/lib/world-zones.mjs, tools/grid/lattice.mjs, tools/place/place.mjs
//
// Proves `tools\cli grid place <slug> <prefab>` sizes its own block (docs/architecture/world-zones.md "One command for
// a building"): the span is ceil((footprint + margin) / 12) per axis for the better of the two orientations, a 15.3 x 12.7 m
// villa takes 2x2, a 1 m crate 1x1, a 30 m building 3x1 or 1x3 by yaw; the front faces the yard's gap when a yaw lets it;
// the first free block is claimed and its centre goes to `place ground`; no free block names the largest free one and
// writes nothing; --span and --cell still override; open-PR claims carry their span. The bounds are fixtures
// (the grid command's `readPrefab` seam), the place tool and the audit are stubs: no server boots here.
// red-proof: with boundsWithChildren returning the root's bounds unchanged this printed "FAIL the root with its annex is a 2x2 block (got 2x1@0,1x2@90)" (2026-11-17).
// red-proof: with visibleBounds ignoring rootMeshOff (the ghost root mesh kept) this printed "FAIL a walled shed whose root mesh is off is sized by what draws: 2x2 (got 3x2@0,2x3@90)" (2026-11-29, #5417); restored, it passes.
// red-proof: with spanFor made `Math.floor((extent + margin) / CELL.size)` (no margin rounding up) this printed 22 FAILs, from
// "a 15.3 x 12.7 m villa takes a 2x2 block" to "a 2x2 in an open PR is avoided" (2026-11-16); restored, it passes.

import { mkdirSync, readFileSync, existsSync, rmSync, writeFileSync } from "node:fs";
import { dirname, join } from "node:path";
import * as P from "../place/place.mjs";
import { main as gridMain } from "../commands/grid.mjs";
import { MARGIN, boundsWithChildren, chooseYaw, largestFree, noFitMessage, rootMeshDisabled, spanFor, spanOptions, visibleBounds } from "../grid/autosize.mjs";
import { CELLS_DIR, GRID_LAYERS, allCells, blockers, claimCellIds, claimRect, gapSide, layerOfSlug, openPrClaims } from "../lib/world-zones.mjs";
import { scratchDir } from "../lib/scratch.mjs";

let failed = 0;
const ok = (cond, what) => {
  if (!cond) {
    failed++;
    console.log(`FAIL ${what}`);
  }
};

const box = (w, h, d, base = 0) => ({ min: [-w / 2, base, -d / 2], max: [w / 2, base + h, d / 2] });
const VILLA = box(15.3, 19.6, 12.7, -4.9);
const CRATE = box(1, 1, 1);
const LONG = box(30, 5, 6);
const spans = (b, margin) => spanOptions(P, b, 1, margin).map((o) => `${o.span.join("x")}@${o.yaw}`).join(",");

// ---- the maths
ok(spans(VILLA) === "2x2@0", `a 15.3 x 12.7 m villa takes a 2x2 block (got ${spans(VILLA)})`);
ok(spans(CRATE) === "1x1@0", `a 1 m crate takes a 1x1 block (got ${spans(CRATE)})`);
ok(spans(LONG) === "3x1@0,1x3@90", `a 30 x 6 m building is 3x1 at yaw 0 or 1x3 at yaw 90 (got ${spans(LONG)})`);
ok(spans(box(24.06, 20, 17.76)) === "3x2@0,2x3@90", `a 24 x 17.8 m office takes 3x2 or 2x3 (got ${spans(box(24.06, 20, 17.76))})`);
ok(spanFor(20) === 2 && spanFor(20.1) === 3 && spanFor(8) === 1 && spanFor(8.1) === 2, "a footprint that fills a block exactly with its margin stays in it (20 + 4 = 24 = 2 cells)");
ok(spanOptions(P, box(14, 3, 14), 1, 0).map((o) => o.span.join("x")).join() === "2x2", "a square footprint gives one option, not two");
const tall = spanOptions(P, { min: [-4, 0, -4], max: [4, 40, 4] }, 1, MARGIN);
ok(tall.length === 1 && tall[0].span.join("x") === "1x1", "height never changes the span");
const scaled = spanOptions(P, box(10, 3, 10), 2, MARGIN);
ok(scaled[0].span.join("x") === "2x2", "a root scale of 2 doubles the footprint (20 m + 4 = 2 cells)");

// ---- the yaw: front faces the gap when a yaw allows
const cellW = claimRect({ cell: "c3r3", span: [1, 3] });
const west = { out: [-1, 0] };
const long13 = chooseYaw(P, { bounds: LONG, block: cellW, out: west.out });
ok(long13 && long13.faces && long13.yaw === 270, `the long building in a 1x3 block with a west gap turns its front (+z) west: yaw 270 (got ${JSON.stringify(long13)})`);
const long31 = chooseYaw(P, { bounds: LONG, block: claimRect({ cell: "c3r3", span: [3, 1] }), out: west.out });
ok(long31 && !long31.faces && (long31.yaw === 0 || long31.yaw === 180), `in a 3x1 block with a west gap the front cannot face it (got ${JSON.stringify(long31)})`);
ok(chooseYaw(P, { bounds: LONG, block: claimRect({ cell: "c3r3", span: [1, 1] }), out: west.out }) === null, "no yaw fits a 30 m building in one cell");
ok(chooseYaw(P, { bounds: LONG, front: "+x", block: claimRect({ cell: "c3r3", span: [3, 1] }), out: west.out })?.yaw === 180, "--front +x: the +x face points west at yaw 180");

// ---- no block fits: the message names the largest free block
const gap = (c) => gapSide(c).out;
ok(gap(allCells()[0]) !== undefined, "gapSide gives a direction");
{
  const taken = new Set(allCells().map((c) => c.id));
  for (const id of claimCellIds({ cell: "c10r0", span: [2, 2] })) taken.delete(id);
  const big = largestFree({ taken, ents: [], blocked: (id, e) => blockers(allCells().find((c) => c.id === id), e).length > 0 });
  ok(big && big.w === 2 && big.h === 2 && big.id === "c10r0", `the largest free block is the one 2x2 left (got ${JSON.stringify(big)})`);
  const msg = noFitMessage(spanOptions(P, box(30, 8, 30)), big);
  ok(/no free 3x3/.test(msg) && /largest free block is 2x2 cells \(24 x 24 m\) at c10r0/.test(msg), `the no-fit message names what was tried and the largest free block (got ${msg})`);
  ok(/no free cell is left/.test(noFitMessage(spanOptions(P, box(30, 8, 30)), null)), "no free cell at all says so");
  ok(largestFree({ taken: new Set(allCells().map((c) => c.id)), ents: [], blocked: () => false }) === null, "a full grid has no free block");
}

// ---- grid place end to end, with the bounds, the place tool and the audit stubbed
const put = (root, path, body) => {
  mkdirSync(dirname(join(root, path)), { recursive: true });
  writeFileSync(join(root, path), body);
};
const claimFile = (slug, cell, span) => JSON.stringify({ slug, cell, ...(span ? { span } : {}), layer: layerOfSlug(slug), rows: 0, created: "2026-11-16" });
const prefabs = {
  villa: { ref: "{5CADC96916FF1CC4}Prefabs/Structures/Houses/Villa/Villa_E_2I01/Villa_E_2I01.et", info: { cls: "SCR_DestructibleBuildingEntity", bounds: VILLA, scale: 1 } },
  crate: { ref: "{AAAAAAAAAAAAAAAA}Prefabs/Props/Crate_01.et", info: { cls: "GenericEntity", bounds: CRATE, scale: 1 } },
  long: { ref: "{BBBBBBBBBBBBBBBB}Prefabs/Structures/Long_01.et", info: { cls: "SCR_DestructibleBuildingEntity", bounds: LONG, scale: 1 } },
  huge: { ref: "{CCCCCCCCCCCCCCCC}Prefabs/Structures/Huge_01.et", info: { cls: "SCR_DestructibleBuildingEntity", bounds: box(30, 8, 30), scale: 1 } },
};
const readPrefab = (arg) => prefabs[arg] ?? null;
const none = () => ({ claims: [], note: "" });
const real = console.log;
async function run(root, argv, extra = {}) {
  const out = [];
  console.log = (...a) => out.push(a.join(" "));
  try {
    const code = await gridMain(argv, { root, openPrClaims: none, worktreeClaims: none, readPrefab, ...extra });
    return { code, out };
  } finally {
    console.log = real;
  }
}
const tmp = scratchDir("lf-grid-autosize-");
try {
  const fresh = (name) => {
    const r = join(tmp, name);
    put(r, `${GRID_LAYERS}/Annex.layer`, "");
    return r;
  };

  // the villa: 2x2, centred, front to the gap
  let root = fresh("villa");
  const calls = [];
  const placeMain = async (argv) => {
    calls.push(argv);
    return 0;
  };
  const auditCalls = [];
  const auditMain = async (v) => {
    auditCalls.push(v);
    return 0;
  };
  let g = await run(root, ["place", "villa-test", "villa", "--no-fetch"], { placeMain, auditMain });
  const claim = existsSync(join(root, CELLS_DIR, "villa-test.json")) ? JSON.parse(readFileSync(join(root, CELLS_DIR, "villa-test.json"), "utf8")) : null;
  ok(g.code === 0 && claim && JSON.stringify(claim.span) === "[2,2]", `grid place claims a 2x2 block for the villa (${g.out.join(" | ")})`);
  const rect = claim && claimRect(claim);
  ok(g.out.some((l) => /footprint 15\.3 x 12\.7 m, height 19\.6 m/.test(l) && /SCR_DestructibleBuildingEntity/.test(l)), `it prints the bounds and the entity class read from the prefab (${g.out[0]})`);
  ok(calls.length === 1 && calls[0][0] === "ground" && calls[0][2] === prefabs.villa.ref && calls[0].includes("--layer") && calls[0].includes(layerOfSlug("villa-test")), `it hands the villa to place ground with its full ref (${JSON.stringify(calls[0])})`);
  const at = calls[0]?.[1].split(",").map(Number);
  ok(rect && at && at[0] === (rect.x0 + rect.x1) / 2 && at[1] === (rect.z0 + rect.z1) / 2, `the footprint centre goes to the middle of the block (got ${at}, block ${rect && [rect.x0, rect.x1, rect.z0, rect.z1]})`);
  const yaw = Number(calls[0]?.[calls[0].indexOf("--yaw") + 1]);
  const facing = P.rot(yaw, 0, 1);
  const out = rect && gapSide(rect).out;
  ok(out && Math.abs(facing[0] - out[0]) < 1e-6 && Math.abs(facing[1] - out[1]) < 1e-6, `the villa's front faces the gap (yaw ${yaw}, gap out ${out})`);
  ok(auditCalls.length === 1 && auditCalls[0][0] === "audit-layer" && auditCalls[0][1] === layerOfSlug("villa-test"), `the cell's layer is audited once (${JSON.stringify(auditCalls)})`);
  ok(existsSync(join(root, GRID_LAYERS, layerOfSlug("villa-test"))), "the yard layer is written");

  // the place tool refuses: the claim and the yard are removed
  root = fresh("refused");
  g = await run(root, ["place", "refused", "villa", "--no-fetch"], { placeMain: async () => 1, auditMain });
  ok(g.code === 1 && !existsSync(join(root, CELLS_DIR, "refused.json")) && !existsSync(join(root, GRID_LAYERS, layerOfSlug("refused"))), `a building the place tool refuses leaves no claim or yard (${g.out.join(" | ")})`);

  // --dry writes nothing and prints the plan
  root = fresh("dry");
  g = await run(root, ["place", "villa-dry", "villa", "--dry", "--no-fetch"], { placeMain: async () => { throw new Error("placed in a dry run"); }, auditMain });
  ok(g.code === 0 && !existsSync(join(root, CELLS_DIR)) && !existsSync(join(root, GRID_LAYERS, layerOfSlug("villa-dry"))), "--dry writes no claim and no layer");
  ok(g.out.some((l) => /would place SCR_DestructibleBuildingEntity .*angleY/.test(l)) && g.out.some((l) => /\+2x2/.test(l)), `--dry prints the span, the class, the pose (${g.out.join(" | ")})`);

  // a 1 m crate stays a 1x1 cell with the rows of props
  root = fresh("crate");
  g = await run(root, ["place", "crate-test", "crate", "--dry", "--no-fetch"]);
  ok(g.code === 0 && g.out.some((l) => /would place 1 prop\(s\) in row 0/.test(l)) && !g.out.some((l) => /\+\d+x\d+/.test(l)), `a crate is a 1x1 cell with a row of props (${g.out.join(" | ")})`);

  // the long building: 3x1 or 1x3, whichever lets its front face the gap
  root = fresh("long");
  g = await run(root, ["place", "long-test", "long", "--dry", "--no-fetch"]);
  ok(g.code === 0 && g.out.some((l) => /\+(3x1|1x3)/.test(l)), `a 30 m building takes 3x1 or 1x3 (${g.out.join(" | ")})`);

  // explicit --span and --cell override the sizing
  root = fresh("explicit");
  g = await run(root, ["place", "villa-big", "villa", "--span", "3x3", "--cell", "c10r2", "--dry", "--no-fetch"]);
  ok(g.code === 0 && g.out.some((l) => /cell c10r2 \+3x3/.test(l)), `--span and --cell override (${g.out.join(" | ")})`);
  g = await run(root, ["place", "villa-small", "villa", "--span", "1x1", "--dry", "--no-fetch"]);
  ok(g.code === 1 && g.out.some((l) => /does not fit/.test(l)) && g.out.some((l) => /bigger --span/.test(l)), `an explicit span too small for the villa is said so (${g.out.join(" | ")})`);
  g = await run(root, ["place", "villa-cell", "villa", "--cell", "c10r2", "--dry", "--no-fetch"]);
  ok(g.code === 0 && g.out.some((l) => /cell c10r2 \+2x2/.test(l)), `--cell alone takes the sized span at that cell (${g.out.join(" | ")})`);

  // nothing fits: the message, no writes
  root = fresh("nofit");
  for (const c of allCells()) {
    if (claimCellIds({ cell: "c10r0", span: [2, 2] }).includes(c.id)) continue;
    put(root, `${CELLS_DIR}/fill-${c.id}.json`, claimFile(`fill-${c.id}`, c.id));
  }
  g = await run(root, ["place", "huge-test", "huge", "--no-fetch"], { placeMain, auditMain });
  ok(g.code === 1 && g.out.some((l) => /no free 3x3/.test(l) && /largest free block is 2x2 cells \(24 x 24 m\) at c10r0/.test(l)), `no block fits: the message names the largest free block (${g.out.join(" | ")})`);
  ok(!existsSync(join(root, CELLS_DIR, "huge-test.json")) && !existsSync(join(root, GRID_LAYERS, layerOfSlug("huge-test"))), "no block fits: nothing is written");
  g = await run(root, ["place", "villa-fits", "villa", "--dry", "--no-fetch"]);
  ok(g.code === 0 && g.out.some((l) => /cell c10r0 \+2x2/.test(l)), `the one free 2x2 is still found for the villa (${g.out.join(" | ")})`);

  // claims in other worktrees and open PRs count, with their spans
  root = fresh("claims");
  const natural = await run(root, ["place", "probe-a", "villa", "--dry", "--no-fetch"]);
  const nat = /cell (c\d+r\d+) \+2x2/.exec(natural.out.join("\n"))?.[1];
  ok(nat, "a natural 2x2 cell");
  const mine = new Set(claimCellIds({ cell: nat, span: [2, 2] }));
  g = await run(root, ["place", "probe-a", "villa", "--dry", "--no-fetch"], { worktreeClaims: () => ({ claims: [{ file: "x", slug: "other", cell: nat, span: [2, 2], worktree: "Life-Framework-ws-other", branch: "ws/other" }], note: "" }) });
  const got = /cell (c\d+r\d+) \+2x2/.exec(g.out.join("\n"))?.[1];
  ok(got && !claimCellIds({ cell: got, span: [2, 2] }).some((id) => mine.has(id)), `a 2x2 in a sibling worktree is avoided (took ${got}, sibling holds ${nat})`);
  g = await run(root, ["place", "probe-a", "villa", "--dry"], { openPrClaims: () => ({ claims: [{ file: "x", slug: "pr-claim", cell: nat, span: [2, 2], pr: 7, branch: "ws/pr" }], note: "" }) });
  const got2 = /cell (c\d+r\d+) \+2x2/.exec(g.out.join("\n"))?.[1];
  ok(got2 && !claimCellIds({ cell: got2, span: [2, 2] }).some((id) => mine.has(id)), `a 2x2 in an open PR is avoided (took ${got2}, the PR holds ${nat})`);

  // open-PR claims read from GitHub keep their span
  const gh = (cmd, args) => {
    if (args[0] === "pr") return { status: 0, stdout: JSON.stringify([{ number: 9, headRefName: "ws/bank", headRefOid: "abc", files: [{ path: `${CELLS_DIR}/bank.json` }] }]) };
    return { status: 0, stdout: claimFile("bank", "c3r1", [2, 2]) };
  };
  const pr = openPrClaims(tmp, { run: gh, cacheFile: join(tmp, "pr-cache.json") });
  ok(pr.claims.length === 1 && JSON.stringify(pr.claims[0].span) === "[2,2]", `an open PR's claim keeps its span (got ${JSON.stringify(pr.claims)})`);
} finally {
  console.log = real;
  rmSync(tmp, { recursive: true, force: true });
}

// ---- a prefab with an annex child is sized by the root and the child together (FenceYard: Workshop_01_Main + Workshop_01_Side)
{
  const MAIN = { min: [-6.19, -2.36, -3.66], max: [5.96, 4.14, 3.91] }; // 12.15 x 7.57 m: a 2x1 block on its own
  const SIDE = box(6, 3, 5); // the annex's own mesh box
  ok(spans(MAIN) === "2x1@0,1x2@90", `the root alone is 2x1 or 1x2 (got ${spans(MAIN)})`);
  const annex = { name: "Annex", x: -3.26, y: 0, z: -6.45, yaw: -90, scale: 1, bounds: SIDE, coordsText: "-3.26 0 -6.45" };
  const root = { name: "root", isPrefabRoot: true, x: 0, y: 0, z: 0, yaw: 0, scale: 1, bounds: MAIN };
  const socketed = { name: "Door", x: 0, y: 0, z: 0, yaw: 0, scale: 1, bounds: box(40, 3, 40), coordsText: "0 0 0" };
  const noMesh = { name: "Light", x: 50, y: 0, z: 50, yaw: 0, scale: 1, bounds: null, coordsText: "50 0 50" };
  const grown = boundsWithChildren(P, MAIN, 1, [root, socketed, noMesh, annex]);
  // The annex turns -90: its 6 x 5 box is 5 along x and 6 along z, centred 3.26 west and 6.45 south of the pivot.
  ok(Math.abs(grown.min[2] - (-6.45 - 3)) < 0.01 || Math.abs(grown.min[2] - (-6.45 - 2.5)) < 0.01, `the annex's south edge is in the bounds (got z min ${grown.min[2]})`);
  ok(grown.max[0] === MAIN.max[0] && grown.max[2] === MAIN.max[2] && grown.min[0] === MAIN.min[0], "a child inside the root's box moved the other edges");
  ok(spans(grown) === "2x2@0", `the root with its annex is a 2x2 block (got ${spans(grown)})`);
  ok(boundsWithChildren(P, MAIN, 1, [root, socketed, noMesh]).min[2] === MAIN.min[2], "a socket child at 0 0 0 or a child with no mesh grew the box");
  const scaled = boundsWithChildren(P, { min: [-1, 0, -1], max: [1, 2, 1] }, 2, [{ x: 10, y: 0, z: 0, yaw: 0, scale: 1, bounds: box(2, 2, 2), coordsText: "10 0 0" }]);
  ok(Math.abs(scaled.max[0] * 2 - 11) < 1e-9, `bounds stay in the root's units under a root scale (got ${scaled.max[0]})`);
}

// ---- a shed whose root mesh is switched off is sized by its visible children (ShedMetal_02_walls_base: Enabled 0 on the
// 31 m mesh it inherits, the 16 m bay drawn by a coordinate-less child prefab; #5417: it measured 31 x 11 m, a 3x2 block no cell had)
{
  const OFF = `SCR_DestructibleBuildingEntity : "{A43A100E3C377DB2}Prefabs/Structures/Core/Building_Base.et" {
 ID "F0DBA538AC2A0552"
 components {
  MeshObject "{506EDA9D46FC6C06}" {
   Enabled 0
   Object "{1BDC8B39F1162465}Assets/Structures/Industrial/Sheds/ShedMetal_02/ShedMetal_02.xob"
  }
  RigidBody "{506EDA9CBE1B57FF}" {
   Enabled 0
  }
 }
}`;
  const CHILD_ON = `GenericEntity : "{0000000000000000}Prefabs/A.et" {
 components {
  MeshObject "{506EDA9D46FC6C06}" {
   Enabled 1
   Object "{1BDC8B39F1162465}Assets/X.xob"
  }
 }
}`;
  const CHILD_NOTHING = `SCR_DestructibleBuildingEntity : "{0000000000000000}Prefabs/Parent.et" {
 ID "A50AD276E6A5AB6B"
}`;
  const WITH_RIGID = `X : "{0000000000000000}Prefabs/B.et" {
 components {
  RigidBody "{506EDA9CBE1B57FF}" {
   Enabled 0
  }
  MeshObject "{AAAAAAAAAAAAAAAA}" {
   Object "{1BDC8B39F1162465}Assets/X.xob"
  }
 }
}`;
  ok(rootMeshDisabled([CHILD_NOTHING, OFF]) === true, "an inherited MeshObject with Enabled 0 is off");
  ok(rootMeshDisabled([CHILD_ON, OFF]) === false, "a child that sets Enabled 1 on the mesh turns it back on");
  ok(rootMeshDisabled([CHILD_NOTHING]) === false && rootMeshDisabled([]) === false, "no MeshObject block is not 'off'");
  ok(rootMeshDisabled([WITH_RIGID]) === false, "another component's Enabled 0 does not switch the mesh off");

  const GHOST = { min: [-15.56, -1.9, -5.53], max: [15.46, 5.23, 5.72] }; // the inherited 31 m mesh
  const BAY = { min: [-8.01, -1.9, -5.53], max: [8.24, 5.23, 5.72] }; // the short_nowalls child at the pivot
  const WALL = { name: "w", x: -7.78, y: -0.17, z: -0.21, yaw: 0, scale: 1, bounds: { min: [-0.32, -1.9, -5.05], max: [0.32, 4.16, 5.05] }, coordsText: "-7.777 -0.172 -0.21" };
  const kids = [{ name: "root", isPrefabRoot: true, x: 0, y: 0, z: 0, yaw: 0, scale: 1, bounds: GHOST }, WALL, { name: "bay", x: 0, y: 0, z: 0, yaw: 0, scale: 1, bounds: BAY }];
  const seen = visibleBounds(P, GHOST, 1, kids, true);
  ok(spans(seen) === "2x2@0", `a walled shed whose root mesh is off is sized by what draws: 2x2 (got ${spans(seen)})`);
  ok(spans(visibleBounds(P, GHOST, 1, kids, false)) !== "2x2@0", "with the root mesh on the 31 m box still counts (the off case is what changed)");
  ok(visibleBounds(P, GHOST, 1, [], true) === GHOST, "no children and a root mesh that is off falls back to the root's box");
  ok(boundsWithChildren(P, null, 1, []) === null, "no root box and no children is no box");
}

if (failed) {
  console.log(`grid-autosize-selftest: ${failed} FAIL(s)`);
  process.exit(1);
}
console.log("grid-autosize-selftest: ok");
