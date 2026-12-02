// tools/validation/world-zones-selftest.mjs
// inputs: tools/lib/world-zones.mjs, tools/lib/worlds.mjs, tools/commands/grid.mjs, tools/validation/validate-world-zones.mjs, tools/place/place.mjs
//
// Proves the debug grid and the zone guard (docs/architecture/world-zones.md) on fixtures:
// allocation is deterministic and skips claimed, reserved and occupied cells; a cell's yard has
// seven fence runs and a sign outside the gap; the rows stay inside the yard; the layer text carries
// the grid:<slug> sign id; validate-world-zones reports two claims on one cell, a grid prop outside
// its cell, a claim with no layer and a grid layer with no claim; the guard fails a slice that edits
// a town layer (core or pack) and passes a town- pass, a baselined branch and a grid layer edit.
// Open PR claims (2026-11-16): grid place and list skip or show a cell an OPEN PR claims, validate only warns
// (gh stubbed, the reader injected).
// Sibling worktree claims (2026-11-16): grid place and list skip or show a cell an uncommitted claim in another local
// worktree holds, naming the worktree (real `git worktree add` fixture; no network).
// red-proof: with CELL.cols back at 32 (tools/grid/lattice.mjs) this printed 5 FAILs, from "the lattice is 38 x 7 cells" to "the six new
// columns hold one free 6 x 7 block" and "with c0..c31 taken a 28 x 19 m shell (a 3 x 2 block) still finds room east (got null)" (2026-12-01, #5670);
// at 38 it passes. The `grid list` largest-block line fails the same way with the summary text reverted.
// red-proof: with tools/commands/grid.mjs reverted to its text before the sibling-worktree reader (`git show HEAD:...`) this printed
// 5 FAILs, from "grid place --span 2x2 avoids a cell a sibling worktree claims" (it took the sibling's c6r3) to "a failing worktree
// reader is a warning" (2026-11-16); fixed, it passes.
// red-proof: with tools/commands/grid.mjs reverted to its pre-fix text (no open-PR reader) this printed 6 FAILs, from
// "grid place avoids a cell an open PR claims" to "grid list flags two open PRs on one cell" (2026-11-16); fixed, it passes.
// red-proof: with checkGuard's town- test made always true (`TOWN_PASS.test(slug) || true`) this printed
// "FAIL a slice that edits Street_Hospital.layer is refused" and exited 1 (2026-11-15); restored, it passes.

import { spawnSync } from "node:child_process";
import { gitSync } from "../lib/git-retry.mjs";
import { mkdirSync, readFileSync, rmSync, writeFileSync } from "node:fs";
import { dirname, join } from "node:path";
import * as P from "../place/place.mjs";
import { main as gridMain, yardLayer } from "../commands/grid.mjs";
import { CELLS_DIR, DEBUG_LAYERS, GRID_LAYERS, allCells, allocate, blockers, cellBounds, claimCellIds as claimCellIdsOf, gapSide, inGrid, layerOfSlug, lookArea, mainClaimBlobs, mainClaims as mainClaimsOf, openPrClaims, parseCatFileBatch, rowLine, worktreeClaims, yardPlan, zoneOfLayer, zoneOfPath } from "../lib/world-zones.mjs";
import { carriedFiles, checkClaims, checkFreeze, checkGuard, topLevelCoords } from "./validate-world-zones.mjs";
import { scratchDir } from "../lib/scratch.mjs";

let failed = 0;
const ok = (cond, what) => {
  if (!cond) {
    failed++;
    console.log(`FAIL ${what}`);
  }
};

// ---- zones
ok(zoneOfLayer("Street_Hospital.layer") === "town", "a Street_ layer is town");
ok(zoneOfLayer("Grid_police_gates.layer") === "grid", "a Grid_ layer is grid");
ok(zoneOfLayer("Annex.layer") === "grid", "the legacy annex is grid");
ok(zoneOfLayer("Gamemode.layer") === "system", "Gamemode is neither zone");
ok(zoneOfPath("addons/LF_Everon1989/Worlds/Everon1989Town/Everon1989Town_Layers/Village_Dressing.layer") === "town", "a pack town layer is town");
ok(zoneOfPath(`${DEBUG_LAYERS}/Grid_x.layer`) === "grid" && zoneOfPath("tools/x.mjs") === null, "zoneOfPath");
ok(GRID_LAYERS === "addons/LifeFramework/Worlds/GridWorld/GridWorld_Layers", `the grid zone is GridWorld_Layers (got ${GRID_LAYERS})`);
ok(zoneOfPath(`${GRID_LAYERS}/Grid_x.layer`) === "grid" && zoneOfPath(`${GRID_LAYERS}/Gamemode.layer`) === "system", "zoneOfPath: GridWorld layers are grid, its Gamemode is system");
ok(inGrid(30, 30) && !inGrid(262, 255), "inGrid: the annex yes, the hospital no");

// ---- allocation
const a1 = allocate("police-gates");
ok(a1 && allocate("police-gates").id === a1.id, "the same slug gets the same cell");
ok(allocate("police-gates", { taken: new Set([a1.id]) }).id !== a1.id, "a claimed cell is skipped");
const fixtureCell = allCells().find((c) => c.col === 4 && c.row === 4);
ok(blockers(fixtureCell, []).some((w) => /fixture/.test(w)), "the world-test fixture ground blocks its cells");
const busy = allCells().find((c) => !blockers(c, []).length);
ok(blockers(busy, [{ x: busy.x0 + 5, z: busy.z0 + 5, layer: "Annex.layer", prefab: "Desk.et" }]).length === 1, "a legacy station blocks a cell");
ok(blockers(busy, [{ x: busy.x0 + 5, z: busy.z0 + 5, layer: "Grid_x.layer", prefab: "Desk.et" }]).length === 0, "a grid layer's own props do not block it");
const every = allCells().filter((c) => !blockers(c, []).length);
ok(allocate("x", { taken: new Set(every.map((c) => c.id)) }) === null, "a full grid allocates nothing");

// ---- the yard and rows
const cell = { id: "c0r6", col: 0, row: 6, ...cellBounds(0, 6) };
const plan = yardPlan(cell);
ok(plan.runs.length === 7, `seven fence runs (got ${plan.runs.length})`);
ok(gapSide(cell).side === "east", "a west-edge cell opens east, toward the annex centre");
ok(plan.signAt[0] > plan.yard.x1, "the sign stands outside the gap side");
for (let k = 0; k < 3; k++) {
  const r = rowLine(cell, k);
  ok(r && [r.a, r.b].every(([x, z]) => x > plan.yard.x0 && x < plan.yard.x1 && z > plan.yard.z0 && z < plan.yard.z1), `row ${k} is inside the yard`);
}
ok(rowLine(cell, 3) === null, "a cell has three rows");
const text = yardLayer("police-gates", cell, P);
const coords = topLevelCoords(text);
ok(coords.length === 8, `the yard layer places 7 fences and a sign (got ${coords.length})`);
ok(/m_sSignId "grid:police-gates"/.test(text), "the sign reads grid:<slug>");
ok(coords.every((e) => e.x >= cell.x0 && e.x <= cell.x1 && e.z >= cell.z0 && e.z <= cell.z1), "the yard stays in its cell");
ok(lookArea({ slug: "police-gates", cell: "c0r6" }).front === 90, "look grid: faces the gap");

// ---- claims
function put(root, path, body) {
  const full = join(root, path);
  mkdirSync(dirname(full), { recursive: true });
  writeFileSync(full, body);
}
const claim = (slug, c) => JSON.stringify({ slug, cell: c, layer: layerOfSlug(slug), rows: 0, created: "2026-11-15" });
const root = scratchDir("lf-grid-");
try {
  put(root, `${CELLS_DIR}/alpha.json`, claim("alpha", "c0r6"));
  put(root, `${GRID_LAYERS}/${layerOfSlug("alpha")}`, yardLayer("alpha", cell, P));
  let r = checkClaims(root);
  ok(r.errors.length === 0, `a clean claim passes (${r.errors.join("; ")})`);
  put(root, `${CELLS_DIR}/beta.json`, claim("beta", "c0r6"));
  put(root, `${GRID_LAYERS}/${layerOfSlug("beta")}`, "");
  r = checkClaims(root);
  ok(r.errors.some((e) => /claimed by/.test(e)), "two claims on one cell are reported");
  rmSync(join(root, CELLS_DIR, "beta.json"));
  r = checkClaims(root);
  ok(r.errors.some((e) => /Grid_beta\.layer: no claim/.test(e)), "a grid layer with no claim is reported");
  rmSync(join(root, GRID_LAYERS, layerOfSlug("beta")));
  put(root, `${GRID_LAYERS}/${layerOfSlug("alpha")}`, `${yardLayer("alpha", cell, P)}GenericEntity Grid_alpha_Stray : "{1111111111111111}Prefabs/Desk.et" {\n coords 262 0 255\n}\n`);
  r = checkClaims(root);
  ok(r.errors.some((e) => /Grid_alpha_Stray .* outside cell/.test(e)), "a grid prop outside its cell is reported");
  put(root, `${CELLS_DIR}/gamma.json`, claim("gamma", "c1r6"));
  r = checkClaims(root);
  ok(r.errors.some((e) => /gamma\.json: .*missing/.test(e)), "a claim with no layer is reported");
  ok(r.errors.some((e) => /gamma\.json: .*GridWorld_Layers/.test(e)), "a claim's missing layer is looked for in GridWorld_Layers");
  // a grid claim resolves to GridWorld: its layer in DebugWorld_Layers does not count, and is itself refused
  put(root, `${CELLS_DIR}/delta.json`, claim("delta", "c2r6"));
  put(root, `${DEBUG_LAYERS}/${layerOfSlug("delta")}`, yardLayer("delta", { id: "c2r6", col: 2, row: 6, ...cellBounds(2, 6) }, P));
  r = checkClaims(root);
  ok(r.errors.some((e) => /delta\.json: .*missing/.test(e)), "a claim whose layer is only in DebugWorld is missing it");
  ok(r.errors.some((e) => /DebugWorld_Layers\/Grid_delta\.layer: .*GridWorld_Layers/.test(e)), "a Grid_ layer in DebugWorld is refused, and the message names GridWorld_Layers");
  // grid place --dry names the GridWorld path (and writes nothing)
  put(root, `${GRID_LAYERS}/Annex.layer`, "");
  const lines = [];
  const realLog = console.log;
  console.log = (...a) => lines.push(a.join(" "));
  let code;
  try {
    code = await gridMain(["place", "w3-probe", "--dry"], { root });
  } finally {
    console.log = realLog;
  }
  ok(code === 0 && lines.some((l) => l.includes(`${GRID_LAYERS}/Grid_w3_probe.layer`)), `grid place --dry names ${GRID_LAYERS}/Grid_w3_probe.layer (got ${lines.join(" | ")})`);
  ok(!lines.some((l) => /DebugWorld_Layers/.test(l)), "grid place --dry does not name DebugWorld_Layers");
  ok(P.layerPath(root, "Grid_w3_probe.layer") === join(root, GRID_LAYERS, "Grid_w3_probe.layer"), "place --layer Grid_* resolves to GridWorld_Layers");
} finally {
  rmSync(root, { recursive: true, force: true });
}

// ---- claims against origin/main: two slices in separate worktrees must not take one cell
// A temp repo whose origin/main already holds a claim the working tree has not merged yet.
const natural = allocate("clash-probe");
const mainClaim = (slug, c) => JSON.stringify({ slug, cell: c, layer: layerOfSlug(slug), rows: 0, created: "2026-11-15" });
const root2 = scratchDir("lf-grid-main-");
try {
  const git = (...a) => gitSync(["-c", "user.name=t", "-c", "user.email=t@t", "-c", "commit.gpgsign=false", ...a], { cwd: root2, encoding: "utf8" });
  git("init", "-q");
  put(root2, `${CELLS_DIR}/earlier-slice.json`, mainClaim("earlier-slice", natural.id));
  put(root2, `${GRID_LAYERS}/Annex.layer`, "");
  git("add", "-A");
  git("commit", "-q", "-m", "main has the earlier claim");
  git("update-ref", "refs/remotes/origin/main", "HEAD");
  rmSync(join(root2, CELLS_DIR, "earlier-slice.json")); // the worktree branched before it merged
  const run = async (...argv) => {
    const out = [];
    console.log = (...a) => out.push(a.join(" "));
    try {
      return { code: await gridMain(argv, { root: root2 }), out };
    } finally {
      console.log = realLogMain;
    }
  };
  const realLogMain = console.log;
  const mc = mainClaimsOf(root2, { fetch: false });
  ok(mc.claims.length === 1 && mc.claims[0].cell === natural.id, `origin/main's claims are read from git (got ${JSON.stringify(mc.claims.map((c) => c.cell))})`);
  const sha = "a".repeat(40);
  const batch = Buffer.from(`${sha} blob 3\nabc\nrefs/x:gone.json missing\n${sha} blob 3\nhé\n`, "utf8");
  const parsed = parseCatFileBatch(batch, 3);
  ok(parsed && parsed[0] === "abc" && parsed[1] === null && parsed[2] === "hé",`cat-file --batch output parses: contents in order, a missing object is null (got ${JSON.stringify(parsed)})`);
  ok(parseCatFileBatch(Buffer.from(`${sha} blob 9\nabc\n`), 1) === null, "a truncated cat-file --batch stream parses as null, so the caller falls back to git show");
  let g = await run("place", "clash-probe", "--dry", "--no-fetch");
  ok(g.code === 0 && !g.out.some((l) => l.includes(`-> cell ${natural.id} `)), `grid place avoids a cell origin/main already claims (${natural.id}); got ${g.out[0]}`);
  g = await run("place", "clash-probe", "--dry", "--no-fetch", "--cell", natural.id);
  ok(g.code === 1 && g.out.some((l) => /origin\/main/.test(l)), `grid place --cell refuses a cell origin/main claims (${g.out.join(" | ")})`);
  g = await run("place", "earlier-slice", "--dry", "--no-fetch");
  ok(g.code === 1 && g.out.some((l) => /origin\/main already/.test(l)), `grid place refuses a slug origin/main already claims (${g.out.join(" | ")})`);
  g = await run("list", "--no-fetch");
  ok(g.out.some((l) => /origin\/main/.test(l) && l.includes(natural.id)), "grid list shows the claims only origin/main has");
  ok(/\d+ free, largest free block \d+x\d+ cells \(\d+ x \d+ m\) at c\d+r\d+/.test(g.out[0]), `grid list prints the largest free block beside the free count (#5670; got ${g.out[0]})`);
} finally {
  rmSync(root2, { recursive: true, force: true });
}
{
  // validate: a branch claim on a cell origin/main gives to another slug fails; its own claim never does
  const r3 = scratchDir("lf-grid-v-");
  try {
    put(r3, `${CELLS_DIR}/signs.json`, claim("signs", "c2r4"));
    put(r3, `${GRID_LAYERS}/${layerOfSlug("signs")}`, yardLayer("signs", { id: "c2r4", col: 2, row: 4, ...cellBounds(2, 4) }, P));
    const mainSame = [{ file: `${CELLS_DIR}/signs.json`, slug: "signs", cell: "c2r4" }];
    ok(checkClaims(r3, { mainClaims: mainSame }).errors.length === 0, "a claim origin/main holds under the same slug passes");
    ok(checkClaims(r3).errors.length === 0, "without origin/main claims the check is as before");
    const e = checkClaims(r3, { mainClaims: [{ file: `${CELLS_DIR}/orgs.json`, slug: "orgs", cell: "c2r4" }] }).errors;
    ok(e.some((x) => /signs\.json/.test(x) && /c2r4/.test(x) && /origin\/main/.test(x) && /orgs/.test(x)), `a claim on a cell origin/main gives to another slice is reported (${e.join("; ")})`);
  } finally {
    rmSync(r3, { recursive: true, force: true });
  }
}

// ---- capacity (2026-11-16): the lattice grew east, and a claim may span several cells
{
  const L = await import("../grid/lattice.mjs");
  ok(L.CELL.cols === 38 && L.CELL.rows === 7 && allCells().length === 266, "the lattice is 38 x 7 cells (25, four east columns of authoring bays, three more ordinary columns, six more for the 3 x 2 blocks, #5670)");
  ok(cellBounds(0, 0).x0 === 22 && cellBounds(6, 6).x1 === 106, "the old cells keep their coordinates (c0r0 at 22,22; c6r6 ends at 106)");
  ok(L.GRID_FENCE.x1 === 484 && L.GRID_FENCE.z1 === 112 && L.GRID_FENCE.x0 === 20, "the outer fence is x 20..484, z 20..112");
  ok(L.GRID_FENCE.x1 < L.TERRAIN_SIZE && L.GRID_FENCE.z1 < L.TERRAIN_SIZE, "the grid fits inside GridTerrain (512 m)");
  ok(inGrid(150, 30) && inGrid(478, 30) && !inGrid(485, 30), "inGrid follows the wider fence");
  ok(allCells().find((c) => c.id === "c3r4") && cellBounds(7, 0).x0 === 106 && gapSide({ ...cellBounds(10, 3) }).side === "west", "the new east cells face the centre, so an old cell's gap never flips");
  ok(L.claimCellIds({ cell: "c2r1", span: [3, 2] }).join() === "c2r1,c3r1,c4r1,c2r2,c3r2,c4r2", "a 3 x 2 claim covers six cells");
  ok(L.claimCellIds({ cell: "c36r6", span: [3, 1] }).length === 0 && L.claimCellIds({ cell: "c0r0", span: [0, 1] }).length === 0, "a span that leaves the lattice or is empty covers nothing");
  ok(L.claimCellIds({ cell: "c3r3" }).join() === "c3r3", "no span is one cell");
  const r = L.claimRect({ cell: "c7r0", span: [3, 2] });
  ok(r.x0 === 106 && r.x1 === 142 && r.z0 === 22 && r.z1 === 46, "a 3 x 2 claim from c7r0 is the 36 x 24 m rectangle (a 33 x 19 m hotel fits)");
  const hotel = allocate("hotel", { span: [3, 2], ents: [] });
  ok(hotel && hotel.w === 3 && hotel.h === 2 && L.claimCellIds({ cell: hotel.id, span: [3, 2] }).length === 6, "allocate finds a free 3 x 2 block");
  const taken = new Set(allCells().map((c) => c.id));
  for (const id of L.claimCellIds({ cell: "c8r2", span: [3, 2] })) taken.delete(id);
  ok(allocate("hotel", { span: [3, 2], ents: [], taken })?.id === "c8r2", "allocate takes the one free block, never a block with a claimed cell in it");
  ok(allocate("hotel", { span: [3, 2], ents: [], taken: new Set([...taken, "c9r3"]) }) === null, "a block with one claimed cell is not free");
  // #5670: every cell of the first 32 columns taken (the grid as it stood full on 2026-12-01), the six east columns still give a free 3 x 2 block and a whole 6 x 7 one.
  const full32 = new Set(allCells().filter((c) => c.col < 32).map((c) => c.id));
  const east = allocate("shell-28x19", { span: [3, 2], ents: [], taken: full32 });
  ok(east && east.col >= 32 && east.w === 3 && east.h === 2, `with c0..c31 taken a 28 x 19 m shell (a 3 x 2 block) still finds room east (got ${east && east.id})`);
  const whole = allocate("shell-big", { span: [6, 7], ents: [], taken: full32 });
  ok(whole && whole.id === "c32r0" && whole.w === 6 && whole.h === 7, `the six new columns hold one free 6 x 7 block (got ${whole && whole.id})`);
  ok(allocate("shell-wide", { span: [7, 1], ents: [], taken: full32 }) === null, "a 7-wide block does not fit in the six new columns");
  const wide = yardPlan(r);
  ok(wide.runs.length === 22 && wide.signAt, `a 3 x 2 yard (34 x 22 m) has 7+7+5+5 runs less the 2 left out for the gap (got ${wide.runs.length})`);
  const big = rowLine(r, 0);
  ok(big && big.a[0] >= r.x0 && big.b[0] <= r.x1 && big.a[1] >= r.z0 && big.b[1] <= r.z1, "the first row of a big yard stays inside it");
  ok(lookArea({ slug: "hotel", cell: "c7r0", span: [3, 2] }).radius === 24 && lookArea({ slug: "x", cell: "c0r0" }).radius === 8, "a big claim's look area is wider");
  const r4 = scratchDir("lf-grid-span-");
  try {
    put(r4, `${CELLS_DIR}/hotel.json`, JSON.stringify({ slug: "hotel", cell: "c7r0", span: [3, 2], layer: layerOfSlug("hotel"), rows: 0, created: "2026-11-16" }));
    put(r4, `${GRID_LAYERS}/${layerOfSlug("hotel")}`, yardLayer("hotel", r, P) + ["GenericEntity Grid_hotel_Lobby : \"{99D61E9EDBDF3CC8}Prefabs/x.et\" {", " coords 140 0 44", "}", ""].join("\n"));
    ok(checkClaims(r4).errors.length === 0, `a spanning claim with props anywhere in its block passes (${checkClaims(r4).errors.join("; ")})`);
    put(r4, `${CELLS_DIR}/inn.json`, claim("inn", "c9r1"));
    put(r4, `${GRID_LAYERS}/${layerOfSlug("inn")}`, yardLayer("inn", { id: "c9r1", col: 9, row: 1, ...cellBounds(9, 1) }, P));
    ok(checkClaims(r4).errors.some((x) => /inn.json/.test(x) && /c9r1/.test(x) && /hotel/.test(x)), "a claim on a cell inside another's span is reported");
    ok(checkClaims(r4, { mainClaims: [{ file: "x", slug: "other", cell: "c8r0", span: [2, 2] }] }).errors.some((x) => /already claimed on origin.main by other/.test(x)), "origin/main's spanning claim counts as taken");
    const bad = { slug: "tall", cell: "c10r5", span: [1, 4] };
    put(r4, `${CELLS_DIR}/tall.json`, JSON.stringify({ ...bad, layer: layerOfSlug("tall"), rows: 0 }));
    ok(checkClaims(r4).errors.some((x) => /tall.json/.test(x) && /not a block/.test(x)), "a span that leaves the lattice is reported");
  } finally {
    rmSync(r4, { recursive: true, force: true });
  }
  const r5 = scratchDir("lf-grid-spanplace-");
  try {
    mkdirSync(join(r5, GRID_LAYERS), { recursive: true });
    mkdirSync(join(r5, CELLS_DIR), { recursive: true });
    const out = [];
    const log = console.log;
    console.log = (...a) => out.push(a.join(" "));
    let code;
    try {
      code = await gridMain(["place", "ballroom", "--span", "2x2", "--no-fetch", "--no-verify"], { root: r5, openPrClaims: () => ({ claims: [], note: "" }) });
    } finally {
      console.log = log;
    }
    ok(code === 0, `grid place --span 2x2 succeeds (${out.join(" | ")})`);
    const j = JSON.parse(readFileSync(join(r5, CELLS_DIR, "ballroom.json"), "utf8"));
    ok(JSON.stringify(j.span) === "[2,2]", "the claim file records the span");
    ok(checkClaims(r5).errors.length === 0, `the spanning layer passes validate (${checkClaims(r5).errors.join("; ")})`);
  } finally {
    rmSync(r5, { recursive: true, force: true });
  }
}

// ---- claims in flight: open PRs count as taken (#2014 `jobs` and #2016 `shooting-range` both took c0r6)
{
  const dir = scratchDir("lf-grid-pr-");
  try {
    const cache = join(dir, "cache.json");
    const calls = [];
    const gh = (cmd, args) => {
      calls.push(args.join(" "));
      if (args[0] === "pr") {
        return { status: 0, stdout: JSON.stringify([
          { number: 2014, headRefName: "ws/jobs", headRefOid: "aaa", files: [{ path: `${CELLS_DIR}/jobs.json` }, { path: "docs/features/jobs.md" }] },
          { number: 2016, headRefName: "ws/shooting-range", headRefOid: "bbb", files: [{ path: `${CELLS_DIR}/shooting-range.json` }] },
          { number: 2017, headRefName: "ws/gone", headRefOid: "ccc", files: [{ path: `${CELLS_DIR}/gone.json` }] },
          { number: 2018, headRefName: "ws/tools-only", headRefOid: "ddd", files: [{ path: "tools/x.mjs" }] },
        ]) };
      }
      const m = args[args.length - 1].match(/cells\/(.+)\.json\?ref=/);
      if (m[1] === "gone") return { status: 1, stdout: "", stderr: "404" }; // the PR deletes its claim (grid free)
      return { status: 0, stdout: mainClaim(m[1], "c0r6") };
    };
    let t = 1000;
    const read = (extra = {}) => openPrClaims(dir, { run: gh, cacheFile: cache, now: () => t, ...extra });
    let r = read();
    ok(r.claims.length === 2 && r.claims.every((c) => c.cell === "c0r6") && r.claims.some((c) => c.slug === "jobs" && c.pr === 2014 && c.branch === "ws/jobs") && r.claims.some((c) => c.slug === "shooting-range" && c.pr === 2016), `open PR claims are read with their PR numbers (got ${JSON.stringify(r.claims)})`);
    ok(r.note === "" && !r.cached, "a clean read has no note");
    const n = calls.length;
    t += 30000;
    r = read();
    ok(r.cached && calls.length === n && r.claims.length === 2, "a second read inside the TTL is served from the cache with no gh calls");
    ok(read({ exclude: { branch: "ws/jobs" } }).claims.map((c) => c.slug).join() === "shooting-range", "the caller's own PR is left out");
    t += 61000;
    r = read();
    ok(!r.cached && calls.length > n, "an expired cache asks GitHub again");
    const none = openPrClaims(dir, { run: () => ({ status: null, error: new Error("spawn gh ENOENT") }), cacheFile: join(dir, "none.json") });
    ok(none.claims.length === 0 && /could not read the claims of open PRs/.test(none.note) && /ENOENT/.test(none.note), `no gh is a note, not a throw (got ${none.note})`);
    const junk = openPrClaims(dir, { run: () => ({ status: 0, stdout: "not json" }), cacheFile: join(dir, "junk.json") });
    ok(junk.claims.length === 0 && junk.note !== "", "an unreadable gh answer is a note, not a throw");

    // grid place and list through the injected reader (the same seam `gh` plugs into)
    const root4 = join(dir, "tree");
    put(root4, `${GRID_LAYERS}/Annex.layer`, "");
    const natural2 = allocate("race-probe");
    const inFlight = { claims: [{ file: `${CELLS_DIR}/other-pr.json`, slug: "other-pr", cell: natural2.id, pr: 99, branch: "ws/other-pr" }], note: "" };
    const realLog2 = console.log;
    const run2 = async (reader, ...argv) => {
      const out = [];
      console.log = (...a) => out.push(a.join(" "));
      try {
        return { code: await gridMain(argv, { root: root4, openPrClaims: () => reader }), out };
      } finally {
        console.log = realLog2;
      }
    };
    let g = await run2(inFlight, "place", "race-probe", "--dry", "--no-fetch");
    ok(g.code === 0 && !g.out.some((l) => l.includes(`-> cell ${natural2.id} `)), `grid place avoids a cell an open PR claims (${natural2.id}); got ${g.out.join(" | ")}`);
    g = await run2(inFlight, "place", "race-probe", "--dry", "--no-fetch", "--cell", natural2.id);
    ok(g.code === 1 && g.out.some((l) => /open PR #99/.test(l)), `grid place --cell refuses a cell an open PR claims (${g.out.join(" | ")})`);
    g = await run2({ claims: [{ ...inFlight.claims[0], slug: "race-probe" }], note: "" }, "place", "race-probe", "--dry", "--no-fetch");
    ok(g.code === 1 && g.out.some((l) => /open PR #99/.test(l) && /race-probe/.test(l)), `grid place refuses a slug an open PR already claims (${g.out.join(" | ")})`);
    g = await run2({ claims: [], note: "could not read the claims of open PRs (spawn gh ENOENT); cells claimed in flight were not checked" }, "place", "race-probe", "--dry", "--no-fetch");
    ok(g.code === 0 && g.out.some((l) => /warning: could not read the claims of open PRs/.test(l)) && g.out.some((l) => l.includes(`-> cell ${natural2.id} `)), `no gh: a warning, and the claim still goes ahead (${g.out.join(" | ")})`);
    g = await run2(inFlight, "list", "--no-fetch");
    ok(g.out.some((l) => /other-pr/.test(l) && /open PR #99/.test(l) && l.includes(natural2.id)), `grid list shows the in-flight claim with its PR number (${g.out.slice(0, 4).join(" | ")})`);
    g = await run2({ claims: [{ ...inFlight.claims[0], cell: "c1r1" }, { file: "x", slug: "twin", cell: "c1r1", pr: 100, branch: "ws/twin" }], note: "" }, "list", "--no-fetch");
    ok(g.out.some((l) => /twin/.test(l) && /CLASH with other-pr/.test(l)), `grid list flags two open PRs on one cell (${g.out.join(" | ")})`);
    // offline: --no-fetch with no injected reader never calls gh
    const quiet = console.log;
    console.log = () => {};
    try {
      g = await gridMain(["list", "--no-fetch"], { root: root4 });
    } finally {
      console.log = quiet;
    }
    ok(g === 0, "grid list --no-fetch is offline and still works");

    // validate: another open PR's claim is a warning, never an error
    const root5 = join(dir, "tree5");
    put(root5, `${CELLS_DIR}/signs.json`, claim("signs", "c2r4"));
    put(root5, `${GRID_LAYERS}/${layerOfSlug("signs")}`, yardLayer("signs", { id: "c2r4", col: 2, row: 4, ...cellBounds(2, 4) }, P));
    const other = { file: `${CELLS_DIR}/orgs.json`, slug: "orgs", cell: "c2r4", pr: 77, branch: "ws/orgs" };
    const v = checkClaims(root5, { prClaims: [other] });
    ok(v.errors.length === 0 && v.warnings.length === 1 && /#77/.test(v.warnings[0]) && /orgs/.test(v.warnings[0]) && /c2r4/.test(v.warnings[0]), `a cell another open PR claims is a warning, not an error (${JSON.stringify(v)})`);
    ok(checkClaims(root5, { prClaims: [{ ...other, slug: "signs" }, { ...other, cell: "c3r3" }] }).warnings.length === 0, "the same slug, or another cell, in an open PR warns nothing");
    ok(checkClaims(root5).warnings.length === 0, "without open PR claims the check is as before");
  } finally {
    rmSync(dir, { recursive: true, force: true });
  }
}

// ---- claims in sibling worktrees: an uncommitted claim in another local worktree counts as taken
// (ws/police-station-kit and ws/building-bank both took c3r1 for a 2x2, 2026-11-16). Real git worktrees.
{
  const dir = scratchDir("lf-grid-wt-");
  const git = (cwd, ...args) => gitSync(["-c", "user.name=t", "-c", "user.email=t@t", ...args], { cwd, encoding: "utf8" });
  try {
    const mainTree = join(dir, "main");
    const sibTree = join(dir, "Life-Framework-ws-building-bank");
    mkdirSync(mainTree, { recursive: true });
    put(mainTree, `${GRID_LAYERS}/Annex.layer`, "");
    git(mainTree, "init", "-q", "-b", "main");
    git(mainTree, "add", "-A");
    git(mainTree, "commit", "-q", "--allow-empty", "-m", "init");
    const wt = git(mainTree, "worktree", "add", "-q", "-b", "ws/building-bank", sibTree);
    ok(wt.status === 0, `fixture: git worktree add works (${wt.stderr})`);
    const natural = allocate("police-station-kit", { span: [2, 2] });
    // the sibling worktree holds the claim, uncommitted (`?? tools/grid/cells/building-bank.json`)
    put(sibTree, `${CELLS_DIR}/building-bank.json`, JSON.stringify({ slug: "building-bank", cell: natural.id, span: [2, 2], layer: layerOfSlug("building-bank"), rows: 0, created: "2026-11-16" }));
    const none = () => ({ claims: [], note: "" });
    const realLog3 = console.log;
    const run3 = async (...argv) => {
      const out = [];
      console.log = (...a) => out.push(a.join(" "));
      try {
        return { code: await gridMain(argv, { root: mainTree, openPrClaims: none }), out };
      } finally {
        console.log = realLog3;
      }
    };
    const taken = new Set(claimCellIdsOf({ cell: natural.id, span: [2, 2] }));
    const overlaps = (id) => taken.has(id);

    const found = worktreeClaims(mainTree);
    ok(found.claims.length === 1 && found.claims[0].slug === "building-bank" && found.claims[0].worktree === "Life-Framework-ws-building-bank" && found.claims[0].branch === "ws/building-bank" && JSON.stringify(found.claims[0].span) === "[2,2]", `worktreeClaims reads the sibling's uncommitted claim, not this tree's (got ${JSON.stringify(found.claims)})`);
    ok(worktreeClaims(sibTree).claims.length === 0, "a worktree does not read its own claims as a sibling's");
    // Windows CI hands over the 8.3 short form of the temp dir (RUNNER~1) while git prints the long one
    if (process.platform === "win32") {
      const q = spawnSync("powershell", ["-NoProfile", "-Command", `(New-Object -ComObject Scripting.FileSystemObject).GetFolder('${sibTree}').ShortPath`], { encoding: "utf8" });
      const short = String(q.stdout || "").trim();
      if (q.status === 0 && short && short.toLowerCase() !== sibTree.toLowerCase()) ok(worktreeClaims(short).claims.length === 0, `a worktree given by its 8.3 short path (${short}) does not read its own claims as a sibling's`);
    }

    let g = await run3("place", "police-station-kit", "--span", "2x2", "--dry", "--no-fetch");
    const m = g.out.map((l) => /-> cell (c\d+r\d+)/.exec(l)?.[1]).find(Boolean);
    ok(g.code === 0 && m && claimCellIdsOf({ cell: m, span: [2, 2] }).every((id) => !overlaps(id)), `grid place --span 2x2 avoids a cell a sibling worktree claims (${natural.id}); got ${g.out.join(" | ")}`);
    g = await run3("place", "police-station-kit", "--span", "2x2", "--dry", "--no-fetch", "--cell", natural.id);
    ok(g.code === 1 && g.out.some((l) => /worktree Life-Framework-ws-building-bank/.test(l) && /building-bank/.test(l)), `grid place --cell refuses it and names the worktree (${g.out.join(" | ")})`);
    g = await run3("place", "building-bank", "--dry", "--no-fetch");
    ok(g.code === 1 && g.out.some((l) => /worktree Life-Framework-ws-building-bank/.test(l) && /already claims building-bank/.test(l)), `grid place refuses a slug a sibling worktree already claims (${g.out.join(" | ")})`);
    g = await run3("list", "--no-fetch");
    ok(g.out.some((l) => /building-bank/.test(l) && /worktree Life-Framework-ws-building-bank/.test(l) && l.includes(natural.id)), `grid list shows the sibling's claim with its worktree (${g.out.slice(0, 4).join(" | ")})`);
    // a failing worktree reader (the injected seam) is a warning, not a throw
    const hush = console.log;
    const warned = [];
    console.log = (...a) => warned.push(a.join(" "));
    try {
      g = await gridMain(["list", "--no-fetch"], { root: mainTree, openPrClaims: none, worktreeClaims: () => ({ claims: [], note: "could not list the worktrees (boom)" }) });
    } finally {
      console.log = hush;
    }
    ok(g === 0 && warned.some((l) => /warning: could not list the worktrees/.test(l)), "a failing worktree reader is a warning, not a throw");

    // fail soft: a pruned or missing folder, bare entries and no git
    const porcelain = `worktree ${mainTree.replace(/\\/g, "/")}\nHEAD abc\nbranch refs/heads/main\n\nworktree ${join(dir, "gone").replace(/\\/g, "/")}\nHEAD abc\nbranch refs/heads/ws/gone\nprunable gitdir file points to non-existent location\n\nworktree ${join(dir, "nofolder").replace(/\\/g, "/")}\nHEAD abc\ndetached\n\nworktree ${sibTree.replace(/\\/g, "/")}\nHEAD abc\nbranch refs/heads/ws/building-bank\n`;
    const stub = worktreeClaims(sibTree, { run: () => ({ status: 0, stdout: porcelain }) });
    ok(stub.claims.length === 0 && stub.note === "", `missing and prunable folders are skipped, the caller's own tree is left out (got ${JSON.stringify(stub)})`);
    const stub2 = worktreeClaims(mainTree, { run: () => ({ status: 0, stdout: porcelain }) });
    ok(stub2.claims.length === 1 && stub2.claims[0].slug === "building-bank", "from the main tree the sibling's claim is read through the same listing");
    const nogit = worktreeClaims(mainTree, { run: () => ({ status: null, error: new Error("spawn git ENOENT") }) });
    ok(nogit.claims.length === 0 && /could not list the worktrees/.test(nogit.note), `no git is a note, not a throw (got ${nogit.note})`);
    put(sibTree, `${CELLS_DIR}/broken.json`, "{ not json");
    ok(worktreeClaims(mainTree).claims.length === 1, "an unreadable claim file in a sibling is skipped");

    // Merged, freed and duplicated claims are not claims in flight (2026-11-23: 3966 "claimed", 0 free, from 919 worktrees).
    // A claim merged by a --no-ff PR and freed on main afterwards; a plain `git log -- cells/` prunes the side branch.
    rmSync(join(sibTree, CELLS_DIR, "broken.json"));
    const merged = JSON.stringify({ slug: "slice-merged", cell: "c1r1", layer: layerOfSlug("slice-merged"), rows: 0, created: "2026-11-01" });
    git(mainTree, "checkout", "-q", "-b", "feature");
    put(mainTree, `${CELLS_DIR}/slice-merged.json`, merged);
    git(mainTree, "add", "-A");
    git(mainTree, "commit", "-q", "-m", "claim");
    git(mainTree, "checkout", "-q", "main");
    put(mainTree, "other.txt", "x");
    git(mainTree, "add", "-A");
    git(mainTree, "commit", "-q", "-m", "other");
    git(mainTree, "merge", "-q", "--no-ff", "-m", "merge feature", "feature");
    git(mainTree, "rm", "-q", `${CELLS_DIR}/slice-merged.json`);
    git(mainTree, "commit", "-q", "-m", "Grid: free stale slice cells");
    ok(mainClaimBlobs(mainTree, { ref: "main" }).size >= 1, "mainClaimBlobs finds a claim a merge added and main freed");
    // stale copies of the merged claim in three checkouts (a detached look checkout, warm-pool copies)
    const extra = [];
    for (const n of ["look-viewer", "warm-1", "warm-2"]) {
      const t = join(dir, n);
      git(mainTree, "worktree", "add", "-q", "--detach", t);
      put(t, `${CELLS_DIR}/slice-merged.json`, merged);
      put(t, `${CELLS_DIR}/slice-live.json`, JSON.stringify({ slug: "slice-live", cell: "c2r2", rows: 0 }));
      extra.push(t);
    }
    let live = worktreeClaims(mainTree, { ref: "main" });
    ok(!live.claims.some((c) => c.slug === "slice-merged"), `a sibling's copy of a claim main merged then freed is free (got ${JSON.stringify(live.claims.map((c) => c.slug))})`);
    ok(live.claims.filter((c) => c.slug === "slice-live").length === 1, "the same claim held by three worktrees counts once");
    ok(live.claims.some((c) => c.slug === "building-bank"), "a claim main never held still counts");
    // without the history (the red state: no origin/main to read) every copy counts, three times
    live = worktreeClaims(mainTree, { ref: "no-such-ref" });
    ok(live.claims.some((c) => c.slug === "slice-merged"), "red proof: with no history the stale claim is counted");
  } finally {
    rmSync(dir, { recursive: true, force: true });
  }
}

// ---- the guard
const hosp =`${DEBUG_LAYERS}/Street_Hospital.layer`;
const packTown = "addons/LF_Everon1989/Worlds/Everon1989Town/Everon1989Town_Layers/Village_Dressing.layer";
ok(checkGuard({ branch: "ws/slice-1500", files: [hosp], baseline: [] }).errors.length === 1, "a slice that edits Street_Hospital.layer is refused");
ok(checkGuard({ branch: "ws/slice-1500", files: [packTown], baseline: [] }).errors.length === 1, "a slice that edits the pack town is refused");
ok(checkGuard({ branch: "ws/town-m4-ch2", files: [hosp, packTown], baseline: [] }).errors.length === 0, "a town- pass may edit town layers");
ok(checkGuard({ branch: "ws/slice-1200", files: [hosp], baseline: ["ws/slice-1200"] }).errors.length === 0, "a branch from before the guard keeps working");
ok(checkGuard({ branch: "ws/slice-1500", files: [`${DEBUG_LAYERS}/Grid_slice_1500.layer`, `${DEBUG_LAYERS}/Annex.layer`, "tools/x.mjs"], baseline: [] }).errors.length === 0, "grid and annex layers are free to edit");
ok(checkGuard({ branch: "main", files: [hosp], baseline: [] }).skipped, "main is not checked");
ok(checkGuard({ branch: "ws/town-m4-ch2", files: [hosp, `${GRID_LAYERS}/Grid_x.layer`], baseline: [] }).errors.length === 0, "a town change on a town- branch still passes beside a GridWorld edit");
ok(checkGuard({ branch: "ws/slice-1500", files: [`${GRID_LAYERS}/Grid_slice_1500.layer`, `${GRID_LAYERS}/Annex.layer`], baseline: [] }).errors.length === 0, "GridWorld layers are free to edit");

// ---- a wt sync-base branch carries town edits that already passed the guard on the other long-lived branch (2026-11-23)
// red-proof: with SYNC_BRANCH made never to match (`/^never-match-/`) this printed 2 FAILs, "a sync branch that only carries release
// town layers passes" and "a sync branch still fails for a town layer that is not carried", and exited 1 (2026-11-23); restored, it passes.
ok(checkGuard({ branch: "ws/sync-main-202611222205", files: [hosp, packTown], baseline: [], carried: (fs) => new Set(fs) }).errors.length === 0, "a sync branch that only carries release town layers passes");
ok(checkGuard({ branch: "ws/sync-main-202611222205", files: [hosp, packTown], baseline: [], carried: (fs) => new Set([hosp]) }).errors.length === 1, "a sync branch still fails for a town layer that is not carried");
ok(checkGuard({ branch: "ws/slice-1500", files: [hosp], baseline: [], carried: (fs) => new Set(fs) }).errors.length === 1, "a normal slice gets no carried exemption");
ok(checkGuard({ branch: "ws/syncing-1500", files: [hosp], baseline: [], carried: (fs) => new Set(fs) }).errors.length === 1, "only the sync- slug prefix counts");
{
  const dir = scratchDir("lf-zone-sync-");
  const git = (...a) => gitSync(["-c", "user.name=t", "-c", "user.email=t@t", "-c", "commit.gpgsign=false", ...a], { cwd: dir, encoding: "utf8" });
  const write = (rel, text) => {
    mkdirSync(dirname(join(dir, rel)), { recursive: true });
    writeFileSync(join(dir, rel), text);
  };
  const commit = (msg) => {
    git("add", "-A");
    git("commit", "-q", "-m", msg);
  };
  git("init", "-q", "-b", "main");
  write(hosp, "v1\n");
  write("tools/x.txt", "x\n");
  commit("base");
  git("update-ref", "refs/remotes/origin/main", "HEAD");
  git("checkout", "-q", "-b", "release-0.2.1");
  write(hosp, "v2\n");
  commit("town- PR on the release branch");
  git("update-ref", "refs/remotes/origin/release-0.2.1", "HEAD");
  write(hosp, "v4\n"); // the release moves on after the sync was cut
  commit("later town- PR on the release branch");
  git("update-ref", "refs/remotes/origin/release-0.2.1", "HEAD");
  git("update-ref", "refs/remotes/origin/ws/other", "HEAD"); // a ws/ branch is never a source
  // the sync branch: cut from main, the release merged in at its first town edit
  git("checkout", "-q", "-b", "ws/sync-main", "origin/main");
  git("merge", "-q", "--no-edit", "release-0.2.1~1");
  const carried = carriedFiles(dir, [hosp], "origin/main");
  ok(carried.has(hosp), "carriedFiles finds a layer the release branch committed, even after it moved on");
  // a slice's own edit hidden in a sync branch is not on any long-lived branch
  write(hosp, "slice edit\n");
  ok(!carriedFiles(dir, [hosp], "origin/main").has(hosp), "carriedFiles refuses a town layer nobody committed on a long-lived branch");
  git("checkout", "-q", "--", hosp);
  // a ws/ branch alone does not carry anything
  git("checkout", "-q", "-b", "ws/slice-2", "origin/main");
  write(hosp, "v9\n");
  commit("slice edit");
  git("update-ref", "refs/remotes/origin/ws/slice-2", "HEAD");
  ok(!carriedFiles(dir, [hosp], "origin/main").has(hosp), "a ws/ branch is not a source of carried layers");
}

// ---- the freeze: no new or changed entity inside the annex rectangle in DebugWorld (until W6 deletes it)
const ent = (name, x, z) => `GenericEntity ${name} : "{1111111111111111}Prefabs/Desk.et" {
 coords ${x} 0 ${z}
}
`;
const annexEnt = ent("Annex_Desk", 30, 30);
const townEnt = ent("Street_Lamp", 262, 255);
const annexLayer = `${DEBUG_LAYERS}/Annex.layer`;
const freeze = (base, now, file = annexLayer) => checkFreeze({ files: [file], baseText: () => base, nowText: () => now });
ok(freeze(annexEnt + townEnt, annexEnt + townEnt).errors.length === 0, "an unchanged annex layer passes the freeze");
ok(freeze(annexEnt, annexEnt + ent("Annex_New", 40, 40)).errors.some((e) => /Annex_New/.test(e)), "a new annex entity in DebugWorld fails");
ok(freeze(annexEnt, ent("Annex_Desk", 31, 30)).errors.some((e) => /Annex_Desk/.test(e)), "a changed annex entity in DebugWorld fails");
ok(freeze(null, annexEnt, `${DEBUG_LAYERS}/Annex_More.layer`).errors.length === 1, "a new layer file holding an annex entity fails");
ok(freeze(annexEnt + townEnt, townEnt).errors.length === 0, "deleting an annex entity passes (W6)");
ok(freeze(annexEnt + townEnt, annexEnt + ent("Street_Lamp", 270, 255)).errors.length === 0, "a changed town entity outside the annex is not the freeze's business");
ok(freeze(annexEnt, annexEnt + ent("Edge", 114, 114)).errors.length === 1 && freeze(annexEnt, annexEnt + ent("Edge", 115, 114)).errors.length === 0, "the rectangle is x 18..114, z 18..114");
ok(checkFreeze({ files: [`${GRID_LAYERS}/Annex.layer`, "tools/x.mjs"], baseText: () => null, nowText: () => annexEnt }).errors.length === 0, "edits in GridWorld are not frozen");

if (failed) {
  console.log(`world-zones-selftest: ${failed} FAILED`);
  process.exit(1);
}
console.log("world-zones-selftest: OK");
