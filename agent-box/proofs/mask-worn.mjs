import { arrive, clientBox, parseState, sessionDir } from "../session.mjs";

// A face mask WORN, photographed from the front in daylight (#5225: the heist mask looked right dropped and chrome on
// a head, so `look item` is not proof of a worn mask). On a running two-client session:
//   node agent-box/session.mjs up --mission island --clients 2 --profile full --wait
//   node agent-box/session.mjs mask-worn [--prefab "{GUID}Prefabs/...et"] [--part LF_HeistMask] [--name heist_mask] [--at <Entity>]
// Client 2 is given the mask (`itemgive`), puts it on (`wear <part>`); client 1 goes outdoors to <Entity> (a bus stop),
// client 2 stands beside client 1, which turns it to face client 1. Client 1's free camera shoots client 2's head from 1.2 m in front, at noon, then from the 3/4 side.
const DEFAULT_PREFAB = "{47D9D83FD1A4707D}Prefabs/Items/Clothing/LF_HeistMask.et";

async function runMaskWorn() {
  const h = await import("../harness.mjs");
  const dir = sessionDir();
  const flag = (name, dflt) => { const i = process.argv.indexOf(name); return i > 0 ? process.argv[i + 1] : dflt; };
  const prefab = flag("--prefab", DEFAULT_PREFAB);
  const part = flag("--part", "LF_HeistMask");
  const name = flag("--name", "mask_worn");
  const on = (n, spec, timeout) => {
    h.setBoxes([clientBox(dir, n)]);
    const r = h.sendCommand(spec, timeout);
    console.log(`client ${n}: ${r.line.replace(/^\d+ /, "")} -> ${r.status} ${String(r.detail ?? "").slice(0, 300)}`);
    return r;
  };
  const wait = (ms) => Atomics.wait(new Int32Array(new SharedArrayBuffer(4)), 0, 0, ms);
  const state = (n) => parseState(on(n, { verb: "state" }, 10000).detail);
  const pos = (n) => String(state(n).pos ?? "").split(",").map(Number);
  const fails = [];

  for (const n of [1, 2]) arrive(on, n, wait);
  for (const n of [1, 2]) {
    wait(1500);
    if (/WelcomeGuideDismissButton/.test(String(on(n, { verb: "ui" }, 10000).detail))) on(n, { verb: "click", widget: "WelcomeGuideDismissButton" }, 10000);
    on(n, { verb: "guide", words: ["close"] }, 10000);
  }
  wait(6000);
  const give = on(2, { verb: "itemgive", prefab }, 10000);
  if (give.status !== "ok") fails.push(`itemgive ${prefab}: ${give.status} ${give.detail}`);
  wait(2000);
  const wear = on(2, { verb: "wear", words: [part] }, 15000);
  wait(3500);
  const worn = on(2, { verb: "wear", words: ["list"] }, 10000);
  if (wear.status !== "ok" || !String(worn.detail).toLowerCase().includes(part.toLowerCase().replace(/^lf_/, ""))) fails.push(`wear ${part}: ${wear.detail}; worn: ${worn.detail}`);

  // Outdoors in daylight: both stand at an open-air entity (a bus stop by default), not the hostel room they wake in.
  const outside = flag("--at", "Fit_saint_philippe_bus_stops_drop_b12");
  on(1, { verb: "stand", entityName: outside }, 20000);
  wait(3000);
  // Client 2 faces client 1: its front is the direction from 2 to 1.
  const p1 = state(1).player;
  on(2, { verb: "stand", entityName: `Player${p1}` }, 20000);
  wait(3500);
  const at = pos(2), to = pos(1);
  if (!(at.length === 3 && to.length === 3 && [...at, ...to].every(Number.isFinite))) fails.push("no positions; nothing shot");
  else {
    const len = Math.hypot(to[0] - at[0], to[2] - at[2]) || 1;
    const fx = (to[0] - at[0]) / len, fz = (to[2] - at[2]) / len;
    const head = { x: at[0], y: at[1] + 1.66, z: at[2] };
    // --oy: camera height from the head; the free camera sits higher than the offset says, so the default is negative.
    const oy = Number(flag("--oy", "-1.2"));
    on(1, { verb: "capture", mode: "world", name: `${name}_front`, ...head, ox: +(fx * 1.2).toFixed(2), oy, oz: +(fz * 1.2).toFixed(2), hour: 12, free: true }, 25000);
    wait(1500);
    on(1, { verb: "capture", mode: "world", name: `${name}_three_quarter`, ...head, ox: +(fx * 0.95 + fz * 0.75).toFixed(2), oy, oz: +(fz * 0.95 - fx * 0.75).toFixed(2), hour: 12, free: true }, 25000);
  }
  for (const f of fails) console.log(`FAIL  ${f}`);
  console.log(`SUMMARY mask-worn ${fails.length ? "fail" : "ok"} (read the ${name}_front and ${name}_three_quarter shots)`);
  return fails.length ? 1 : 0;
}

export default {
  name: "mask-worn",
  usage: "mask-worn [--prefab \"{GUID}path.et\"] [--part LF_HeistMask] [--name mask_worn] [--at <Entity>]   (up --mission island --clients 2 --profile full)",
  run: () => runMaskWorn(),
};
