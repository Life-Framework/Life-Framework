// validate-island-place-ids - no two island places share a kind and id (#6768).
// inputs: addons/LF_Everon1989/Worlds/MainWorld/MainWorld_Layers/*.layer, addons/*/Prefabs/**/*.et, addons/*/Configs/**/*.et, tools/map/lib/layers.mjs, tools/validation/island-place-ids-baseline.json
//
// LF_Places registers a place under (kind, id) and refuses the second one (`register refused: <kind> '<id>' is
// already placed; ids must be unique`, LF_Places.c). A kit copied from another town carries its first town's id
// and the game logs the refusal at boot, the place never registers, and whatever looked it up finds the first one.
//
// This reads every `LF_PlaceComponent` in the island layers the way the game does (tools/map/lib/layers.mjs): the
// layer's `m_sKind` / `m_sId` when it overrides them, else the instanced prefab's default, and `#order` appended
// to the id when `m_iOrder` is set (LF_Places.OrderedId). It fails when:
//   new    a (kind, id) is placed more often than the baseline allows;
//   stale  a baseline row is placed fewer times than it lists: shrink the row or delete it (the baseline only shrinks).
//
// red-proof: tools/validation/island-place-ids-selftest.mjs plants a copied id in a scratch tree.
import { existsSync, readFileSync } from "node:fs";
import { basename, dirname, join } from "node:path";
import { fileURLToPath, pathToFileURL } from "node:url";
import { layerFiles, readLayers } from "../map/lib/layers.mjs";

const LAYERS = "addons/LF_Everon1989/Worlds/MainWorld/MainWorld_Layers";
const BASELINE = "tools/validation/island-place-ids-baseline.json";

/** Every registered place of the island layers: [{ kind, id, entity, file }], in layer order. */
export function islandPlaces(root, files) {
  const out = [];
  for (const e of readLayers(root, files || layerFiles(join(root, LAYERS)))) {
    const p = e.comps.LF_PlaceComponent;
    if (!p) continue;
    const kind = p.m_sKind || "";
    let id = p.m_sId || e.name;
    const order = Number(p.m_iOrder ?? -1);
    if (order >= 0) id = `${id}#${order}`;
    if (!kind || !id) continue; // the game logs an error and registers nothing
    out.push({ kind, id, entity: e.name, file: basename(e.file) });
  }
  return out;
}

/** The (kind, id) pairs placed more than once: Map "kind|id" -> [{ kind, id, entity, file }]. */
export function duplicates(places) {
  const by = new Map();
  for (const p of places) {
    const key = `${p.kind}|${p.id}`;
    if (!by.has(key)) by.set(key, []);
    by.get(key).push(p);
  }
  for (const [key, list] of by) if (list.length < 2) by.delete(key);
  return by;
}

/** Returns { fails: [string], places, dupes } for the tree under `root`; `baseline` is { rows: [{ kind, id, count }] }. */
export function checkIslandPlaceIds(root, baseline, files) {
  const fails = [];
  const places = islandPlaces(root, files);
  const dupes = duplicates(places);
  const allowed = new Map((baseline?.rows || []).map((r) => [`${r.kind}|${r.id}`, Number(r.count) || 0]));
  for (const [key, list] of dupes) {
    const count = allowed.get(key) || 0;
    const where = list.map((p) => `${p.file}:${p.entity || "?"}`).join(", ");
    if (list.length > count) {
      fails.push(`new: ${list[0].kind} '${list[0].id}' is placed ${list.length} times${count ? ` (baseline allows ${count})` : ""}; the game refuses all but the first at boot (${where}). Give each place its own m_sId`);
    }
  }
  for (const [key, count] of allowed) {
    const now = dupes.get(key)?.length || 0;
    if (now < count) fails.push(`stale: baseline row ${key.replace("|", " '")}' lists ${count} placements, the layers now have ${now}; lower or delete the row in ${BASELINE}`);
  }
  return { fails, places: places.length, dupes: dupes.size };
}

const root = join(dirname(fileURLToPath(import.meta.url)), "..", "..");
if (process.argv[1] && import.meta.url === pathToFileURL(process.argv[1]).href) {
  const base = process.env.LF_PLACE_IDS_ROOT || root;
  const file = join(root, BASELINE);
  const baseline = existsSync(file) ? JSON.parse(readFileSync(file, "utf8")) : { rows: [] };
  const { fails, places, dupes } = checkIslandPlaceIds(base, baseline);
  if (fails.length) {
    console.log(fails.map((f) => `FAIL ${f}`).join("\n"));
    console.log(`validate-island-place-ids: ${fails.length} problem(s) in ${places} island place(s).`);
    process.exit(1);
  }
  console.log(`validate-island-place-ids: OK (${places} island place(s), ${dupes} baselined duplicate id(s))`);
}
