import { mkdirSync } from "node:fs";
import { dirname, join, resolve } from "node:path";
import { fileURLToPath } from "node:url";
import { bmpFileToPng } from "../bmp.mjs";
import { arrive, clientBox, sessionDir } from "../session.mjs";

// The open map's corner labels and cluster counts (#5229, backlog row 12 / #5201): the vanilla "Zoom out" label must
// not sit on the scale bar's "0", and every grey cluster mark must show how many places it folds.
//
//   map-labels [--out <dir>]
//
//   node agent-box/session.mjs up --mission everon --profile full --wait
//   node agent-box/session.mjs map-labels
//   node agent-box/session.mjs down
// Opens the map, reads the harness `maplabels` verb at the start zoom and at the farthest zoom and takes a picture of
// each (tmp/map-labels/start.png and far.png). Passes when the zoom label's rectangle does not overlap any other text in
// the corner (the scale bar's "0" and its length label) and every cluster mark carries a count text.
// Prints one line per zoom; exit 1 on a fault or when the map never opens.
const ROOT = join(dirname(fileURLToPath(import.meta.url)), "..", "..");
const OPEN_TRIES = 10;
const FAR = { x: 6400, z: 6400, zoom: 0 };
const ZOOM_LABEL = /^zoom out$/i;
// The scale bar is a canvas draw of the vanilla map, not a widget: its bar, "0" and length label sit at the lower left of the
// 1920x1080 reference (read off the session pictures: 40..240 px of 1280x720 = 60..360, from 975 down). Same units as `maplabels`.
const SCALE_BAR = { name: "scale bar", text: "scale bar", x: 55, y: 975, w: 310, h: 60 };

function opt(args, name) {
  const i = args.indexOf(`--${name}`);
  return i < 0 ? undefined : args[i + 1];
}

function parseDetail(detail) {
  const out = {};
  for (const m of String(detail).matchAll(/(\w+)=([^\s]*)/g)) out[m[1]] = m[2];
  return out;
}

// `clusters=2 counted=2 [Name:text@x,y,w,h] ...` to { clusters, counted, texts: [{ name, text, x, y, w, h }] }.
export function parseLabels(detail) {
  const head = parseDetail(String(detail).replace(/\[.*$/, ""));
  const texts = [];
  for (const m of String(detail).matchAll(/\[([^:\]]*):([^@\]]*)@(-?\d+),(-?\d+),(-?\d+),(-?\d+)\]/g)) {
    texts.push({ name: m[1], text: m[2].trim(), x: Number(m[3]), y: Number(m[4]), w: Number(m[5]), h: Number(m[6]) });
  }
  return { clusters: Number(head.clusters || 0), counted: Number(head.counted || 0), texts };
}

export function overlaps(a, b) {
  return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h;
}

// The faults one reading shows: [] when the zoom label is clear of every other corner text and each cluster has a count.
export function faults(reading) {
  const out = [];
  const label = reading.texts.find((t) => ZOOM_LABEL.test(t.text));
  if (!label) out.push("no 'Zoom out' text found in the corner");
  else {
    for (const other of [...reading.texts, SCALE_BAR]) {
      if (other === label || !other.text) continue;
      if (overlaps(label, other)) out.push(`'Zoom out' (${label.x},${label.y},${label.w},${label.h}) overlaps '${other.text}' (${other.x},${other.y},${other.w},${other.h})`);
    }
  }
  if (reading.counted < reading.clusters) out.push(`${reading.clusters - reading.counted} of ${reading.clusters} cluster mark(s) show no count`);
  return out;
}

async function run(args) {
  const out = resolve(opt(args, "out") || join(ROOT, "tmp", "map-labels"));
  mkdirSync(out, { recursive: true });
  const h = await import("../harness.mjs");
  const dir = sessionDir();
  const on = (spec, timeout = 15000) => {
    h.setBoxes([clientBox(dir, 1)]);
    const r = h.sendCommand(spec, timeout);
    console.log(`${r.line.replace(/^\d+ /, "")} -> ${r.status} ${r.detail}`);
    return r;
  };
  const wait = (ms) => Atomics.wait(new Int32Array(new SharedArrayBuffer(4)), 0, 0, ms);
  const fail = (why) => {
    console.log(`SUMMARY map-labels fail ${why}`);
    return 1;
  };

  arrive((n, spec, t) => on(spec, t), 1, wait);
  wait(6000);

  let opened = on({ verb: "map", words: ["open"] });
  for (let i = 1; i < OPEN_TRIES && opened.status !== "ok" && /not_carried|no_character/.test(opened.detail); i++) {
    wait(2000);
    opened = on({ verb: "map", words: ["open"] });
  }
  if (opened.status !== "ok") return fail(`map open: ${opened.detail}`);

  let status = {};
  for (let i = 0; i < 20; i++) {
    wait(1000);
    status = parseDetail(on({ verb: "map", words: ["status"] }).detail);
    if (status.open === "1" && Number(status.view_m) > 0) break;
  }
  if (status.open !== "1") return fail("the map did not open after map open");
  wait(2000);

  const problems = [];
  const shots = [];
  const look = (name) => {
    const reading = on({ verb: "maplabels", words: [] });
    if (reading.status !== "ok") return `maplabels ${name}: ${reading.detail}`;
    const parsed = parseLabels(reading.detail);
    const bad = faults(parsed);
    console.log(`${name}: clusters=${parsed.clusters} counted=${parsed.counted} corner texts=${parsed.texts.map((t) => `${t.text}@${t.x},${t.y}`).join(" ")} -> ${bad.length ? "FAULT" : "ok"}`);
    for (const f of bad) problems.push(`${name}: ${f}`);
    const shot = on({ verb: "capture", mode: "ui", name: `maplabels_${name}` }, 30000);
    const bmp = shot.status === "ok" ? h.resolveCapture(shot.detail) : null;
    if (!bmp) return `capture ${name}: ${shot.detail}`;
    shots.push(bmpFileToPng(bmp, join(out, `${name}.png`)));
    return "";
  };

  // The start zoom is the view the map opens on; the far zoom is the whole island.
  let err = look("start");
  if (err) return fail(err);
  on({ verb: "map", words: ["pan", String(FAR.x), String(FAR.z), String(FAR.zoom)] });
  wait(2500);
  err = look("far");
  if (err) return fail(err);

  // A few stand-in places at the square fold into marks at a middle zoom, so the count check has something to read.
  on({ verb: "maplegend", words: ["demo", "4503", "10772"] });
  on({ verb: "map", words: ["pan", "4503", "10772", "1"] });
  wait(2500);
  err = look("mid");
  if (err) return fail(err);

  on({ verb: "map", words: ["close"] });
  if (problems.length) return fail(problems.join("; "));
  console.log(`SUMMARY map-labels ok ${shots.length} picture(s) in ${out}: ${shots.join(" ")}`);
  return 0;
}

export default {
  name: "map-labels",
  usage: "map-labels [--out <dir>]   (up --mission everon --profile full; the zoom label clears the scale bar, clusters show a count)",
  run: (ctx) => run(ctx?.args || []),
};
