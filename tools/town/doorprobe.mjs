// tools/town/doorprobe.mjs - `tools\cli town doorprobe <place>`: the door probe `town homes` keeps its For sale signs out of door swings with.
//
//   town doorprobe <place> [--from <out.txt>] [--near 22] [--dry]
//
// Reads  the audit's runtime dump (tmp/place-audit/out.txt, written by any `audit placement --world MainWorld` run,
//        which `town homes <place>` makes), which holds one `door ...` line per door leaf of the island within the run's circle;
//        addons/LF_Everon1989/Worlds/MainWorld/MainWorld_Layers/Homes_<place>.layer for the sale signs (HomeSign_*), or docs/everon/places/<place>/purpose.json
//        when the layer does not exist yet (a first run: the doors within --near of each home's building).
// Writes tools/town/probes/doors-<place>.json: the leaves within --near metres (default 22) of a sale sign, as { root, rp, c, h, a }, the shape
//        `doorHit` in homes.mjs reads (the audit's own box: centre, half sizes, three axes).
// Order of a new place: `town homes <place>` (its audit leaves the dump), `town doorprobe <place>`, `town homes <place>` again (now the signs
//        clear the doors), commit the probe. `town homes` prints a WARN banner for a place with no probe (#6154).
import { existsSync, mkdirSync, readFileSync, writeFileSync } from "node:fs";
import { dirname, join, resolve } from "node:path";
import { fileURLToPath } from "node:url";
import { parseDoor } from "../../agent-box/place-audit.mjs";

export const help = "doorprobe <place> [--from out.txt] [--near 22] [--dry]   write tools/town/probes/doors-<place>.json (the door leaves near the sale signs, from the audit's out.txt) that `town homes` seats signs against";

const ROOT = resolve(dirname(fileURLToPath(import.meta.url)), "..", "..");
const SLUG_RX = /^[a-z0-9][a-z0-9-]*$/;
const LAYER_DIR = "addons/LF_Everon1989/Worlds/MainWorld/MainWorld_Layers";
const DEFAULT_OUT = "tmp/place-audit/out.txt";
const r3 = (n) => Math.round(n * 1000) / 1000;

// Pure: the door leaves of an audit out.txt, { root, rp, c, h, a }.
export function doorsOfOut(text) {
  const out = [];
  for (const line of String(text).split("\n")) {
    if (!line.startsWith("door ")) continue;
    const d = parseDoor(line.slice(5).trim());
    if (![d.rp, d.box.c, d.box.h, ...d.box.a].every((v) => Array.isArray(v) && v.length === 3 && v.every(Number.isFinite))) continue;
    out.push({ root: d.root, rp: d.rp.map(r3), c: d.box.c.map(r3), h: d.box.h.map(r3), a: d.box.a.map((v) => v.map(r3)) });
  }
  return out;
}

// Pure: the sale signs' x, z of a Homes layer.
export function signSpots(layerText) {
  const out = [];
  for (const m of String(layerText).matchAll(/GenericEntity (HomeSign_\S+) : [^\n]*\{[\s\S]*?coords (\S+) (\S+) (\S+)/g)) out.push({ name: m[1], x: Number(m[2]), z: Number(m[4]) });
  return out;
}

// Pure: the leaves within `near` metres (x, z) of any spot.
export function nearSpots(doors, spots, near) {
  return doors.filter((d) => spots.some((s) => Math.hypot(d.c[0] - s.x, d.c[2] - s.z) <= near));
}

// Pure: the spots of a place before its layer exists: the footprint centre of each home row's building in the dossiers.
export function homeSpots(purpose, dossiers) {
  const out = [];
  for (const r of purpose.buildings ?? []) {
    if (r.purpose !== "a" || !r.houseId) continue;
    const b = dossiers[r.id.split(":")[0]]?.buildings?.find((x) => x.id === r.building);
    const x = b?.footprint?.cx ?? b?.x;
    const z = b?.footprint?.cz ?? b?.z;
    if (Number.isFinite(x) && Number.isFinite(z)) out.push({ name: r.id, x, z });
  }
  return out;
}

export async function main(args, { root = ROOT } = {}) {
  const pos = [];
  const flags = {};
  for (let i = 0; i < args.length; i++) {
    const a = args[i];
    if (a === "--from" || a === "--near") flags[a.slice(2)] = args[++i];
    else if (a === "--dry") flags.dry = true;
    else pos.push(a);
  }
  if (pos.length !== 1 || !SLUG_RX.test(pos[0]) || (flags.near !== undefined && !(Number(flags.near) > 0))) {
    console.log("usage: tools\\cli town doorprobe <place> [--from out.txt] [--near 22] [--dry]");
    return 2;
  }
  const place = pos[0];
  const near = Number(flags.near ?? 22);
  const from = resolve(root, flags.from ?? DEFAULT_OUT);
  if (!existsSync(from)) {
    console.log(`REFUSE  no audit dump at ${from}; run \`tools\\cli town homes ${place}\` (its audit writes it) or pass --from <out.txt>`);
    return 1;
  }
  const doors = doorsOfOut(readFileSync(from, "utf8"));
  const layerFile = join(root, LAYER_DIR, `Homes_${place}.layer`);
  let spots = existsSync(layerFile) ? signSpots(readFileSync(layerFile, "utf8")) : [];
  if (!spots.length) {
    const pf = join(root, "docs", "everon", "places", place, "purpose.json");
    if (!existsSync(pf)) {
      console.log(`REFUSE  no ${LAYER_DIR}/Homes_${place}.layer and no docs/everon/places/${place}/purpose.json to take the sign spots from`);
      return 1;
    }
    const dossiers = {};
    for (const [prefix, suffix] of Object.entries({ sp: "", di: "-districts", dk: "-dock" })) {
      const f = join(root, "docs", "everon", "places", `${place}${suffix}`, "dossier.json");
      if (existsSync(f)) dossiers[prefix] = JSON.parse(readFileSync(f, "utf8"));
    }
    spots = homeSpots(JSON.parse(readFileSync(pf, "utf8")), dossiers);
  }
  if (!spots.length || !doors.length) {
    console.log(`REFUSE  ${doors.length} door leaf(s) in ${from} and ${spots.length} sale sign spot(s): nothing to probe against (is the dump an island run of this place?)`);
    return 1;
  }
  const kept = nearSpots(doors, spots, near);
  const file = join(root, "tools", "town", "probes", `doors-${place}.json`);
  const body = { schema: 1, note: `Door leaves (oriented boxes) within ${near} m of a home-for-sale sign, from the audit placement runtime dump (the door lines of the MainWorld audit out.txt; \`town doorprobe ${place}\`). town homes seats a sign out of their swing and walk-up (#3886).`, doors: kept };
  const text = `{"schema":${body.schema},"note":${JSON.stringify(body.note)},"doors":[\n${kept.map((d) => JSON.stringify(d)).join(",\n")}\n]}\n`;
  if (!flags.dry) {
    mkdirSync(dirname(file), { recursive: true });
    writeFileSync(file, text);
  }
  console.log(`SUMMARY town-doorprobe ${flags.dry ? "dry" : "ok"} ${place}: ${kept.length} of ${doors.length} door leaf(s) within ${near} m of ${spots.length} sale sign spot(s), ${flags.dry ? "would write" : "wrote"} tools/town/probes/doors-${place}.json`);
  return 0;
}

if (process.argv[1] && resolve(process.argv[1]) === fileURLToPath(import.meta.url)) process.exit(await main(process.argv.slice(2), { root: ROOT }));
