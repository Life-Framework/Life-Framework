// tools/town/locks.mjs - `node tools/town/locks.mjs <place> [--check]`: the island lock layer of a place (#3204).
//
// Reads  docs/everon/places/<place>/purpose.json (one row per enterable building: purpose a-e, use, status, card, partOf)
//        and the place's dossiers (<place>, <place>-districts, <place>-dock) for each building's footprint centre (cx, cz) and ground height (y).
// Writes addons/LF_Everon1989/Worlds/MainWorld/MainWorld_Layers/Locks_<place>.layer: one LF_BuildingLock.et per building that no other
// carrier covers, at its footprint centre, with the sign key for what the building is or will be. The marker is an invisible system
// prefab (#3203): every door of the building refuses to open and the prompt says why. A fitted place's open marker or a house marker
// beats the lock, so a slot card that fits a locked shop later needs no edit here.
// A generated file: rerun the script, never hand-edit. `--check` writes nothing and exits 1 when the file on disk differs.
//
// Skipped (they carry themselves): status exists/flight (a fitted slot), card D1 (church and chapels stay open), a row whose parent is such a
// building (`partOf`: a side shed of a fitted business), and SKIP below (sp:b49 is the org registry, its own card).
import { existsSync, readFileSync, writeFileSync } from "node:fs";
import { dirname, join, resolve } from "node:path";
import { fileURLToPath, pathToFileURL } from "node:url";

const ROOT = resolve(dirname(fileURLToPath(import.meta.url)), "..", "..");
export const LAYER_DIR = "addons/LF_Everon1989/Worlds/MainWorld/MainWorld_Layers";
export const PREFAB = "{9D4A2E6B1F83C570}Prefabs/Systems/Houses/LF_BuildingLock.et";
export const COMPONENT_GUID = "{5C81D0A7E3F2B469}"; // LF_BuildingLockComponent in the prefab: overridden by GUID
export const SKIP = new Set(["sp:b49"]);
const SURVEYS = { sp: "", di: "-districts", dk: "-dock" };

// Sign keys the pack words (addons/LF_Everon1989/Language, rule 7). Same order as the table in docs/features/houses.md.
export const KEYS = {
  private: "LF-Everon-Lock_Private", // homes, barns, lock-ups, outbuildings
  staff: "LF-Everon-Lock_StaffOnly", // fire station, co-op warehouse, dock warehouses, garage behind the gun counter
  forSale: "LF-Everon-Lock_ForSaleSoon", // the homes for sale, until their sale card lands
  opening: "LF-Everon-Lock_OpeningSoon", // planned shops
  military: "LF-Everon-Lock_Military", // dock barracks, guard house
  school: "LF-Everon-Lock_School", // school in summer holidays
  toLet: "LF-Everon-Lock_ToLetSoon", // dock workshops for the fishing chapter
  closed: "LF-Everon-Lock_Closed", // harbour company offices
};

// The sign key for a purpose row, or null when the row needs no lock. `byId` finds a row's parent.
export function keyFor(row, byId) {
  if (SKIP.has(row.id) && (!row.survey || row.survey === "saint-philippe")) return null; // sp:b49 of OTHER places is a plain building
  if (row.status === "exists" || row.status === "flight") return null;
  if (row.card === "D1") return null;
  const parent = row.partOf ? byId.get(row.partOf) : null;
  if (parent && (parent.status === "exists" || parent.status === "flight")) return null; // a side building of a fitted business
  const use = String(row.use ?? "");
  if (/staff only/i.test(use)) return KEYS.staff;
  if (/zone militaire|acc.s r.serv/i.test(use)) return KEYS.military;
  if (/vacances|\bschool\b/i.test(use)) return KEYS.school;
  if (/louer/i.test(use)) return KEYS.toLet;
  if (/ferm./i.test(use) && !/fermer/i.test(use)) return KEYS.closed;
  if (row.partOf) return row.purpose === "b" ? KEYS.opening : KEYS.private; // a shed sold with its house stays private
  if (row.purpose === "a") return KEYS.forSale;
  if (row.purpose === "b") return KEYS.opening;
  return KEYS.private; // c resident homes, e outbuildings, any other civic building
}

export function loadPlace(root, place) {
  const purposeFile = join(root, "docs/everon/places", place, "purpose.json");
  if (!existsSync(purposeFile)) throw new Error(`no docs/everon/places/${place}/purpose.json`);
  const purpose = JSON.parse(readFileSync(purposeFile, "utf8"));
  const dossier = new Map(); // id -> { cx, cz, y }
  for (const [prefix, suffix] of Object.entries(SURVEYS)) {
    const f = join(root, "docs/everon/places", `${place}${suffix}`, "dossier.json");
    if (!existsSync(f)) continue;
    for (const b of JSON.parse(readFileSync(f, "utf8")).buildings ?? []) {
      const fp = b.footprint ?? {};
      dossier.set(`${prefix}:${b.id}`, { cx: fp.cx ?? b.x, cz: fp.cz ?? b.z, y: b.y, stem: b.stem ?? "" });
    }
  }
  // The homes `tools\cli town homes` gave a house marker (#3584): the marker locks the building itself (owner and key holders pass).
  const homesFile = join(root, "docs/everon/places", place, "homes.json");
  const homes = new Set(existsSync(homesFile) ? (JSON.parse(readFileSync(homesFile, "utf8")).homes ?? []).map((h) => h.id) : []);
  // The resident homes `tools\cli town residenthomes` gave a house marker (#3233): the marker locks the building (nobody owns it), so no Private lock marker too.
  const residentFile = join(root, "docs/everon/places", place, "resident-homes.json");
  // `keepLock`: the home is a fitted house slot with no house marker of its own (Levie b10, #6191), so its Private lock marker stays.
  if (existsSync(residentFile)) for (const h of JSON.parse(readFileSync(residentFile, "utf8")).homes ?? []) if (!h.keepLock) homes.add(h.id);
  return { purpose, dossier, homes };
}

// -> { locks: [{ id, key, x, y, z, use }], errors }
export function buildLocks({ purpose, dossier, homes = new Set() }) {
  const rows = purpose.buildings ?? [];
  const byId = new Map(rows.map((r) => [r.id, r]));
  const locks = [];
  const errors = [];
  for (const r of rows) {
    if (homes.has(r.id)) continue; // a home with a house marker and a For sale sign needs no ForSaleSoon lock
    const key = keyFor(r, byId);
    if (!key) continue;
    const d = dossier.get(r.id);
    if (!d || ![d.cx, d.cz, d.y].every(Number.isFinite)) {
      errors.push(`${r.id}: no footprint centre or ground height in the dossier`);
      continue;
    }
    locks.push({ id: r.id, key, x: d.cx, y: d.y, z: d.cz, use: String(r.use ?? "") });
  }
  return { locks, errors };
}

export const entityName = (place, id) => `Lock_${place.replace(/-/g, "_")}_${id.replace(":", "_")}`;

// The layer text. One entity per lock, component overridden by the prefab's own GUID.
export function renderLayer(place, locks) {
  const out = [];
  for (const l of locks) {
    out.push(
      `GenericEntity ${entityName(place, l.id)} : "${PREFAB}" {`,
      " components {",
      `  LF_BuildingLockComponent "${COMPONENT_GUID}" {`,
      `   m_sSignKey "#${l.key}"`,
      "  }",
      " }",
      ` coords ${l.x} ${l.y} ${l.z}`,
      "}",
    );
  }
  return out.join("\n") + "\n";
}

export const layerPath = (root, place) => join(root, LAYER_DIR, `Locks_${place}.layer`);

// The entity blocks of a lock layer by name: Map name -> block text (renderLayer's one block per lock).
const blocksOf = (text) => new Map([...text.matchAll(/^GenericEntity (\S+) : [\s\S]*?^}$/gm)].map((m) => [m[1], m[0]]));

// The `--check` logic as data, for validate-locks-fresh: the same text comparison, plus what differs.
// -> { ok, locks, errors, problems: [{ kind: "stale"|"missing"|"changed"|"unreadable", entity, id?, msg }] }
// stale = a marker on disk the rules no longer want (a slot was fitted, a house marker or a D1 chapel took the building over);
// missing = a marker the rules want that the layer lacks (a building lost its fitted status or a new row was added).
export function checkPlace(root, place) {
  let loaded;
  try {
    loaded = loadPlace(root, place);
  } catch (e) {
    return { ok: false, locks: 0, errors: [], problems: [{ kind: "unreadable", entity: "", msg: e.message }] };
  }
  const { locks, errors } = buildLocks(loaded);
  const want = blocksOf(renderLayer(place, locks));
  const file = layerPath(root, place);
  const disk = existsSync(file) ? readFileSync(file, "utf8") : null;
  const have = blocksOf(disk ?? "");
  const idOf = new Map((loaded.purpose.buildings ?? []).map((r) => [entityName(place, r.id), r.id]));
  const problems = [];
  for (const e of errors) problems.push({ kind: "unreadable", entity: "", msg: e });
  if (disk === null) problems.push({ kind: "unreadable", entity: "", msg: `${LAYER_DIR}/Locks_${place}.layer does not exist` });
  for (const [name] of have) if (!want.has(name)) problems.push({ kind: "stale", entity: name, id: idOf.get(name), msg: `marker ${name}${idOf.has(name) ? ` (building ${idOf.get(name)})` : ""} is on disk but the rules no longer lock that building` });
  for (const [name, block] of want) {
    if (!have.has(name)) problems.push({ kind: "missing", entity: name, id: idOf.get(name), msg: `marker ${name} (building ${idOf.get(name)}) is wanted but the layer has none` });
    else if (have.get(name) !== block) problems.push({ kind: "changed", entity: name, id: idOf.get(name), msg: `marker ${name} (building ${idOf.get(name)}) differs from what the rules write (sign key or position)` });
  }
  const same = disk !== null && disk === renderLayer(place, locks);
  // A text difference no block explains (an extra line, a hand edit between blocks) still fails.
  if (!same && disk !== null && !problems.length) problems.push({ kind: "changed", entity: "", msg: "the layer text differs from what the rules write (a hand edit outside the markers)" });
  return { ok: same && !errors.length, locks: locks.length, errors, problems };
}

export function main(args, { root = ROOT } = {}) {
  const check = args.includes("--check");
  const place = args.find((a) => !a.startsWith("--"));
  if (!place || !/^[a-z0-9][a-z0-9-]*$/.test(place)) {
    console.log("usage: node tools/town/locks.mjs <place> [--check]");
    return 1;
  }
  let loaded;
  try {
    loaded = loadPlace(root, place);
  } catch (e) {
    console.log(`locks: ${e.message}`);
    return 1;
  }
  const { locks, errors } = buildLocks(loaded);
  for (const e of errors) console.log(`ERROR ${e}`);
  const text = renderLayer(place, locks);
  const file = layerPath(root, place);
  const counts = {};
  for (const l of locks) counts[l.key] = (counts[l.key] ?? 0) + 1;
  const summary = Object.entries(counts).map(([k, n]) => `${k.replace("LF-Everon-Lock_", "")}=${n}`).join(" ");
  if (check) {
    const same = existsSync(file) && readFileSync(file, "utf8") === text;
    console.log(`SUMMARY locks ${same && !errors.length ? "ok" : "fail"} place=${place} locks=${locks.length} ${summary}${same ? "" : " (layer on disk differs: rerun node tools/town/locks.mjs " + place + ")"}`);
    return same && !errors.length ? 0 : 1;
  }
  writeFileSync(file, text);
  console.log(`SUMMARY locks ${errors.length ? "fail" : "ok"} place=${place} locks=${locks.length} ${summary} wrote=${LAYER_DIR}/Locks_${place}.layer`);
  return errors.length ? 1 : 0;
}

if (process.argv[1] && pathToFileURL(resolve(process.argv[1])).href === import.meta.url) process.exit(main(process.argv.slice(2)));
