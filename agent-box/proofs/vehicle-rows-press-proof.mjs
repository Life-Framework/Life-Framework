import { readFileSync } from "node:fs";
import { join } from "node:path";
import { arrive, clientBox, newestLog, sessionDir, sessionPaths } from "../session.mjs";

// The vehicle rows #6409 rebound, pressed the way a player does (#6409): aim at the context, scroll the menu to the row,
// press F. Harness `use` calls an action directly whatever its context, so every older proof passed while unflip, hotwire
// and the plate rows were offered to nobody. Two players on a dedicated island server:
//   node agent-box/session.mjs up --mission island --clients 2 --wait
//   node agent-box/session.mjs vehicle-rows-press-proof
//   node agent-box/session.mjs down
// Client 1 (A) buys an S105 at the Saint-Philippe lot and takes it out of the garage (it comes out locked). The harness
// names it (`tipcar name`) so `ctxs HarnessCar` lists its contexts. 1: A unlocks it at the driver door (LF_VehicleLockAction,
// door_l01). 2: B, who has no key, sits at the wheel and presses Hotwire at the ignition (LF_HotwireAction, starter_switch).
// 3: the harness rolls the empty car onto its roof (`tipcar`); A presses "Push it back over" (LF_VehicleUnflipAction,
// Unflipper). Each press is read back from its server log line. Every step prints PASS, FAIL or SKIP (step 2 while the harness
// cannot aim from a seat).
const FIT = "Fit_saint_philippe_";
const GARAGE = `${FIT}carlot_garage`;
const LOT = `${FIT}carlot_vehicle_lot`;
const CAR = "HarnessCar";

// `ctxs` reply -> { name: [x, y, z] }. Exported for the selftest.
export function contextPoints(detail) {
  const out = {};
  const list = /\bc=(\S+)/.exec(String(detail))?.[1] ?? "";
  for (const part of list.split(";")) {
    const [name, xyz] = part.split(":");
    if (!name || !xyz) continue;
    const p = xyz.split(",").map(Number);
    if (p.length === 3 && p.every(Number.isFinite) && !(name in out)) out[name] = p;
  }
  // `ctxs` lists at most 16 contexts and a car has more; the vanilla Unflipper is a 5 m sphere 1 m over the car's origin
  // (Wheeled_Base.et), so the car's origin, inside that sphere upright or on its roof, stands in for it when it is cut off.
  const ent = (/\bent=(\S+)/.exec(String(detail))?.[1] ?? "").split(",").map(Number);
  if (!out.Unflipper && ent.length === 3 && ent.every(Number.isFinite)) out.Unflipper = ent;
  return out;
}

// `aim` reply -> { selected, offered: [class] }.
export function aimOf(detail) {
  const s = String(detail);
  const selected = /\bselected=([A-Za-z0-9_]+)/.exec(s)?.[1] ?? "none";
  const offered = (/\boffered=(\S+)/.exec(s)?.[1] ?? "").split(",").map((o) => o.split("@")[0]).filter(Boolean);
  return { selected, offered };
}

async function runProof() {
  const h = await import("../harness.mjs");
  const dir = sessionDir();
  const on = (n, spec, timeout) => {
    h.setBoxes([clientBox(dir, n)]);
    const r = h.sendCommand(spec, timeout);
    console.log(`client ${n}: ${r.line.replace(/^\d+ /, "")} -> ${r.status} ${String(r.detail).slice(0, 300)}`);
    return r;
  };
  const wait = (ms) => Atomics.wait(new Int32Array(new SharedArrayBuffer(4)), 0, 0, ms);
  const serverLog = () => {
    const f = newestLog(join(sessionPaths(dir).server, "logs"));
    return f ? readFileSync(f, "utf8") : "";
  };
  const count = (re) => (serverLog().match(re) || []).length;
  const steps = [];
  const step = (name, ok, why) => { steps.push({ name, ok }); console.log(`${ok ? "PASS" : "FAIL"}  ${name}${ok ? "" : `: ${why}`}`); };

  // Aim at a context point and press F on `cls`: scroll until it is the selected row. Returns what `aim` read.
  const press = (n, point, cls, { reachFirst = true } = {}) => {
    if (reachFirst) on(n, { verb: "reach", words: [...point.map(String), CAR] }, 15000);
    wait(1200);
    on(n, { verb: "lookat", words: point.map(String) }, 10000);
    wait(800);
    let a = aimOf(on(n, { verb: "aim", words: [] }).detail);
    const seen = a;
    for (let i = 0; i < 8 && a.selected !== cls && a.offered.includes(cls); i++) {
      on(n, { verb: "interact", step: "prev" });
      wait(400);
      a = aimOf(on(n, { verb: "aim", words: [] }).detail);
    }
    if (a.selected === cls) on(n, { verb: "interact", step: "confirm" });
    return { seen, final: a };
  };

  for (const n of [1, 2]) arrive(on, n, wait);
  for (const n of [1, 2]) { wait(3000); on(n, { verb: "click", widget: "WelcomeGuideDismissButton" }, 10000); }
  wait(6000);

  // 0. A buys an S105 and takes it out of the garage with its key (it comes out locked).
  on(1, { verb: "checkpoint", words: ["10"] }, 20000);
  on(1, { verb: "licence", name: "DRIVING_LICENCE" }, 10000);
  wait(1500);
  on(1, { verb: "stand", entityName: LOT });
  wait(1500);
  on(1, { verb: "use", className: "LF_VehicleBuyAction", entityName: LOT }, 10000);
  wait(1500);
  on(1, { verb: "click", widget: "Car1_Action" });
  wait(2500);
  on(1, { verb: "click", widget: "LotClose" });
  wait(1000);
  const park = on(1, { verb: "park" }, 10000);
  on(1, { verb: "stand", entityName: GARAGE, side: "e5" });
  wait(2500);
  on(1, { verb: "use", className: "LF_VehicleStoreAction", entityName: GARAGE }, 10000);
  wait(3000);
  on(1, { verb: "use", className: "LF_VehicleRetrieveAction", entityName: GARAGE }, 10000);
  wait(3000);
  on(1, { verb: "stand", entityName: GARAGE, side: "n12" });
  wait(3000);
  const named = on(1, { verb: "tipcar", words: ["name", "15"] }, 10000);
  step("0 A owns an S105 out of the garage, named for the harness", park.status === "ok" && named.status === "ok" && /S105/.test(String(named.detail)), `park=${park.status} named=${named.status} ${named.detail}`);
  const ctx = contextPoints(on(1, { verb: "ctxs", words: [CAR] }, 10000).detail);
  console.log(`contexts: ${Object.keys(ctx).join(", ")}`);

  // 1. Lock: A unlocks the car at the driver door.
  const unlocksBefore = count(/toggled by menu -> locked=0/g);
  const lock = ctx.door_l01 ? press(1, ctx.door_l01, "LF_VehicleLockAction") : null;
  wait(2000);
  step("1 A presses Unlock at the driver door (door_l01)", !!lock && count(/toggled by menu -> locked=0/g) > unlocksBefore, `aim=${JSON.stringify(lock?.final)} no 'toggled by menu -> locked=0' line`);

  // 2. Hotwire: B, with no key, at the wheel, presses Hotwire at the ignition.
  on(1, { verb: "stand", entityName: GARAGE, side: "e5" });
  wait(2000);
  const at = ctx.Unflipper ?? ctx.door_l01;
  on(2, { verb: "stand", entityName: GARAGE, side: "n12" });
  wait(2500);
  const seat = on(2, { verb: "vehicle", words: ["enter", "driver", `at=${at[0]},${at[2]}`, "r=8"] }, 15000);
  wait(2500);
  const hotBefore = count(/\[LFDebug:Hotwire\][^\n]*starts hotwiring/g);
  // B looks at the ignition from the seat and presses F; the server log decides.
  const hot = ctx.starter_switch ? press(2, ctx.starter_switch, "LF_HotwireAction", { reachFirst: false }) : null;
  console.log(`hotwire aim: ${JSON.stringify(hot)}`);
  wait(3000);
  // A seated `lookat` does not turn the view and `aim` reads no context from a seat (2026-12-02), so the press cannot be
  // driven yet: SKIP rather than fail. LF_Test_VehicleActionContexts proves the row hangs in starter_switch.
  if (hot && hot.seen.selected === "none" && !hot.seen.offered.length) console.log("SKIP  2 B presses Hotwire at the wheel (starter_switch): the harness reads no context from a seat");
  else step("2 B presses Hotwire at the wheel (starter_switch)", seat.status === "ok" && count(/\[LFDebug:Hotwire\][^\n]*starts hotwiring/g) > hotBefore, `seat=${seat.status} ${seat.detail}; no 'starts hotwiring' line`);
  wait(16000);
  const result = /\[LFDebug:Hotwire\][^\n]*success=\d[^\n]*/.exec(serverLog())?.[0] ?? "no result line";
  console.log(`hotwire result: ${result}`);
  on(2, { verb: "vehicle", words: ["exit", "force"] }, 10000);
  wait(2000);
  on(2, { verb: "stand", entityName: GARAGE, side: "e5" });
  wait(2000);

  // 3. Unflip: the empty car is rolled onto its roof; A pushes it back over.
  on(1, { verb: "stand", entityName: GARAGE, side: "n12" });
  wait(2000);
  const tipped = on(1, { verb: "tipcar", words: ["15"] }, 10000);
  wait(4000);
  const upside = contextPoints(on(1, { verb: "ctxs", words: [CAR] }, 10000).detail);
  const flipsBefore = count(/set back on its wheels/g);
  // On its roof the sphere's centre sits about 1 m under the origin; try there, then the origin, then above it.
  let unflip = null;
  for (const dy of [-0.9, 0, 0.6]) {
    if (!upside.Unflipper) break;
    const p = [upside.Unflipper[0], upside.Unflipper[1] + dy, upside.Unflipper[2]];
    unflip = press(1, p, "LF_VehicleUnflipAction", { reachFirst: dy === -0.9 });
    if (unflip.final.selected === "LF_VehicleUnflipAction") break;
  }
  wait(6000);
  step("3 A presses Push it back over on the overturned car (Unflipper)", tipped.status === "ok" && !!unflip && count(/set back on its wheels/g) > flipsBefore, `tip=${tipped.status} ${tipped.detail} aim=${JSON.stringify(unflip?.final)}; no 'set back on its wheels' line`);

  const failed = steps.filter((s) => !s.ok).length;
  console.log(failed ? `vehicle-rows-press-proof: FAIL (${failed} of ${steps.length})` : `vehicle-rows-press-proof: PASS (${steps.length} steps)`);
  return failed ? 1 : 0;
}

function selftest() {
  const fails = [];
  const c = contextPoints("ctxs ent=1,2,3 n=3 c=door_l01:4390.1,12.5,10640.2:0.6;Unflipper:4390,13.4,10639:5;starter_switch:4390.3,13.1,10640:0.2");
  if (c.door_l01?.[0] !== 4390.1 || c.Unflipper?.[2] !== 10639 || !c.starter_switch) fails.push("contextPoints reads every context point");
  const a = aimOf("aim selected=SCR_OpenVehicleDoorUserAction@S105 context=door_l01@S105 offered=SCR_OpenVehicleDoorUserAction@S105:1,LF_VehicleLockAction@S105:1 name=Open menu=none");
  if (a.selected !== "SCR_OpenVehicleDoorUserAction" || !a.offered.includes("LF_VehicleLockAction")) fails.push("aimOf reads the selected and offered rows");
  if (aimOf("aim none camera=x").selected !== "none") fails.push("aimOf reads aim none");
  for (const f of fails) console.log(`FAIL  ${f}`);
  console.log(fails.length ? "vehicle-rows-press-proof selftest: FAIL" : "vehicle-rows-press-proof selftest: PASS");
  return fails.length ? 1 : 0;
}

export default {
  name: "vehicle-rows-press-proof",
  usage: "vehicle-rows-press-proof [--selftest]   (on `up --mission island --clients 2`)",
  run: (ctx) => ((ctx?.args ?? []).includes("--selftest") ? selftest() : runProof()),
};
