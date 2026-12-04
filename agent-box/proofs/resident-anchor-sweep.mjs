import { readdirSync, readFileSync } from "node:fs";
import { join, resolve } from "node:path";
import { arrive, clientBox, sessionDir } from "../session.mjs";
import { parseLayer } from "../../tools/lib/npc-spots.mjs";

// Resident anchor heights on the island (#6078). A resident is spawned on the floor under their anchor (the spawner snaps from 0.5 m
// above the anchor down 1.5 m); an anchor written metres over the pavement or under the terrain gives a body in the air or in the
// ground. This proof stands the client beside every `LF_ResidentAnchorComponent` of the island layers and reads two things there:
//   groundY  the terrain (or paved surface) under the anchor (`probe ground`)
//   snap     the first solid the spawner's own floor snap finds (`probe trace`, 0.5 m above the anchor down 2 m)
// An anchor passes when it is within TOL_M of the ground, or of a solid the snap finds (a building floor, a step).
//   node agent-box/session.mjs resident-anchor-sweep [--file <layer-substring>[,..]] [--list]
// One client on `up --mission island --profile lowspec`. Prints one `SWEEP` line per anchor and a SUMMARY.

const TOL_M = 0.25;
const LAYER_DIR = "addons/LF_Everon1989/Worlds/MainWorld/MainWorld_Layers";

export function listAnchors(root, only = []) {
  const out = [];
  for (const f of readdirSync(join(root, LAYER_DIR)).sort()) {
    if (!f.endsWith(".layer") || (only.length && !only.some((o) => f.includes(o)))) continue;
    for (const e of parseLayer(readFileSync(join(root, LAYER_DIR, f), "utf8"))) {
      if (!/LF_ResidentAnchorComponent/.test(e.body)) continue;
      out.push({ file: f.replace(".layer", ""), name: e.name, id: /m_sAnchorId "([^"]*)"/.exec(e.body)?.[1] ?? "", x: e.x, y: e.y, z: e.z });
    }
  }
  return out;
}

async function main(args) {
  const only = (args.includes("--file") ? String(args[args.indexOf("--file") + 1] ?? "") : "").split(",").filter(Boolean);
  const list = listAnchors(resolve("."), only);
  if (args.includes("--list")) {
    for (const a of list) console.log(`ANCHOR ${a.file} ${a.name} ${a.id} ${a.x} ${a.y} ${a.z}`);
    return 0;
  }
  const h = await import("../harness.mjs");
  const dir = sessionDir();
  const on = (spec, timeout) => {
    h.setBoxes([clientBox(dir, 1)]);
    return h.sendCommand(spec, timeout);
  };
  const wait = (ms) => Atomics.wait(new Int32Array(new SharedArrayBuffer(4)), 0, 0, ms);
  arrive((n, spec, t) => on(spec, t), 1, wait);
  wait(4000);
  const kv = (text) => Object.fromEntries([...String(text).matchAll(/(\w+)=(\S+)/g)].map((m) => [m[1], m[2]]));
  let bad = 0;
  for (const a of list) {
    on({ verb: "stand", entityName: a.name, side: "n2" }, 20000);
    wait(800);
    const g = on({ verb: "probe", mode: "ground", x: a.x, z: a.z }, 8000);
    const gy = Number(kv(g.detail).y);
    const t = on({ verb: "probe",mode: "trace", x: a.x, y: a.y + 0.5, z: a.z, x2: a.x, y2: a.y - 1.5, z2: a.z }, 8000);
    const d = /d=([-\d.]+)/.exec(String(t.detail));
    const ent = /ent=(\S+)/.exec(String(t.detail));
    const hit = d ? a.y + 0.5 - Number(d[1]) : NaN;
    const dy = a.y - gy;
    const snapDy = a.y - hit;
    const ok = Math.abs(dy) <= TOL_M || (!Number.isNaN(snapDy) && Math.abs(snapDy) <= TOL_M);
    if (!ok) bad++;
    console.log(`SWEEP ${ok ? "ok  " : "BAD "} ${a.file} ${a.name} ${a.id} ${a.x} ${a.z} anchorY=${a.y} groundY=${gy} dy=${dy.toFixed(2)} snapHit=${Number.isNaN(hit) ? "NONE" : hit.toFixed(2)} snapDy=${Number.isNaN(hit) ? "-" : snapDy.toFixed(2)} ent=${ent ? ent[1] : "-"}`);
  }
  console.log(`SUMMARY resident-anchor-sweep ${bad ? "fail" : "ok"} anchors=${list.length} bad=${bad}`);
  return bad ? 1 : 0;
}

export default {
  name: "resident-anchor-sweep",
  usage: "resident-anchor-sweep [--file <layer-substring>[,..]] [--list]   (every resident anchor within 0.25 m of the ground or of a solid the spawner's floor snap finds, #6078)",
  run: (ctx) => main(ctx?.args ?? process.argv.slice(2)),
};
