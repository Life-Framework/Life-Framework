// validate-activity-places - an F2 "What to do next" row points at a place the island registers (#5241).
// inputs: addons/*/Configs/Activities/LF_Activities_*.conf, addons/*/Worlds/**/*.layer, tools/map/lib/places.mjs
//
// A row shows its distance only when LF_ActivityTargets.Resolve finds the place: `m_sPlaceKind` (and `m_sPlaceId`
// when it names one) must be an LF_Places entry the world registers. The south outpost row named a trader "marcel"
// no component registers, so its distance stayed blank on the island with every test green. This reads the layers the
// way the game does (tools/map/lib/places.mjs, plus the outpost component) and fails when a row's place or a step's
// target is not there:
//   place   a row's `m_sPlaceKind`/`m_sPlaceId`, or a step's `m_sTargetKind`/`m_sTargetId`, is registered by no
//           island layer. A kind with no id passes when any place of that kind stands.
// Kinds the game resolves some other way (garage, job, giver) are skipped. Only the rows of the late F2 list are
// judged (LATE_ROWS): the earlier rows name places that prefabs inside layers register, which a layer scan cannot see.
// PENDING lists a place the pack wants but the island has not placed yet; each entry needs a reason and goes when it is
// placed (the airfield school stands on the debug grid only until the town pass places it).
//
// red-proof: tools/validation/activity-places-selftest.mjs plants a missing id and a missing kind in a scratch tree.
import { existsSync, readdirSync, readFileSync, statSync } from "node:fs";
import { dirname, join, relative } from "node:path";
import { fileURLToPath, pathToFileURL } from "node:url";
import { loadPlaces, PLACE_SOURCES } from "../map/lib/places.mjs";

export const LATE_ROWS = ["crewjob", "barnlease", "southoutpost", "pilotlicense"];
const RESOLVED_ELSEWHERE = new Set(["garage", "job", "giver"]);

// A place the world registers through a component of its own that PLACE_SOURCES leaves out (it has no map POI row).
const EXTRA_SOURCES = { ...PLACE_SOURCES, LF_OutpostComponent: { kind: "outpost", idAttr: "m_sOutpostId" } };

/** kind|id of places the island has not placed yet: the F2 distance stays blank until then. */
export const PENDING = {
  "Townsfolk|flight_instructor": "the airfield flight school stands only in the debug grid (Grid_slice_5292); the town pass places it",
};

function walk(dir, test, out = []) {
  if (!existsSync(dir)) return out;
  for (const name of readdirSync(dir)) {
    const p = join(dir, name);
    if (statSync(p).isDirectory()) walk(p, test, out);
    else if (test(name)) out.push(p);
  }
  return out;
}

/** Rows of one activity conf: [{ id, kind, place, at, steps: [{ kind, id, at }] }] by a scan of its blocks. */
export function activityRows(text) {
  const rows = [];
  const lines = text.split("\n");
  let row = null;
  let step = null;
  for (let i = 0; i < lines.length; i++) {
    const line = lines[i];
    if (/^\s*LF_ActivityDef\b/.test(line)) {
      row = { id: "", kind: "", place: "", at: i + 1, steps: [] };
      step = null;
      rows.push(row);
      continue;
    }

    if (!row) continue;
    if (/^\s*LF_ActivityStep\b/.test(line)) {
      step = { kind: "", id: "", at: i + 1 };
      row.steps.push(step);
      continue;
    }

    const m = /^\s*(m_sId|m_sPlaceKind|m_sPlaceId|m_sTargetKind|m_sTargetId)\s+"([^"]*)"/.exec(line);
    if (!m) continue;
    if (m[1] === "m_sId") row.id = m[2];
    else if (m[1] === "m_sPlaceKind") row.kind = m[2];
    else if (m[1] === "m_sPlaceId") row.place = m[2];
    else if (step && m[1] === "m_sTargetKind") step.kind = m[2];
    else if (step && m[1] === "m_sTargetId") step.id = m[2];
  }

  return rows;
}

/** Returns { fails: [string], rows, files } for the tree under `root`. */
export function checkActivityPlaces(root, lateRows = LATE_ROWS, pending = PENDING) {
  const fails = [];
  const addons = join(root, "addons");
  const confs = existsSync(addons)
    ? readdirSync(addons)
        .filter((a) => a !== "LifeFramework")
        .flatMap((a) => walk(join(addons, a, "Configs", "Activities"), (n) => /^LF_Activities_.*\.conf$/.test(n)))
    : [];

  let places = [];
  try {
    places = loadPlaces(root, { world: "main", sources: EXTRA_SOURCES }).places;
  } catch {
    places = []; // a tree with no island: nothing registers
  }
  const known = new Set();
  const kinds = new Set();
  for (const p of places) {
    known.add(`${p.kind}|${p.id}`);
    known.add(`${p.kind}|${p.id.replace(/#\d+$/, "")}`);
    kinds.add(p.kind);
  }

  const stands = (kind, id) => {
    if (!kind || RESOLVED_ELSEWHERE.has(kind)) return true;
    if (pending[`${kind}|${id}`]) return true;
    return id ? known.has(`${kind}|${id}`) : kinds.has(kind);
  };

  let rows = 0;
  for (const file of confs) {
    const rel = relative(root, file).split("\\").join("/");
    for (const row of activityRows(readFileSync(file, "utf8"))) {
      if (!lateRows.includes(row.id)) continue;
      rows++;
      if (!stands(row.kind, row.place)) {
        fails.push(`place: ${rel}:${row.at} ${row.id} shows a distance to ${row.kind}${row.place ? ` "${row.place}"` : ""}, which no island layer registers`);
      }

      for (const step of row.steps) {
        if (!stands(step.kind, step.id)) {
          fails.push(`place: ${rel}:${step.at} ${row.id} guides to ${step.kind}${step.id ? ` "${step.id}"` : ""}, which no island layer registers`);
        }
      }
    }
  }

  return { fails, rows, files: confs.length };
}

const root = join(dirname(fileURLToPath(import.meta.url)), "..", "..");
if (process.argv[1] && import.meta.url === pathToFileURL(process.argv[1]).href) {
  const { fails, rows, files } = checkActivityPlaces(process.env.LF_ACTIVITY_ROOT || root);
  if (fails.length) {
    console.log(fails.map((f) => `FAIL ${f}`).join("\n"));
    console.log(`validate-activity-places: ${fails.length} problem(s) in ${rows} row(s) of ${files} activity file(s).`);
    process.exit(1);
  }
  console.log(`validate-activity-places: OK (${rows} late row(s) in ${files} activity file(s))`);
}
