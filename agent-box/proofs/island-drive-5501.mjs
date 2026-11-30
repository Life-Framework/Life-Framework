import { copyFileSync, existsSync, mkdirSync } from "node:fs";
import { extname, join } from "node:path";
import { ROOT } from "../session.mjs";
import { openKit } from "./_island-kit.mjs";
import { LOT, LOT_PAD, driveAndFollow, enterWhenThere, kv, openShutGate } from "./drive-proof.mjs";
import { roadEndOf } from "./drive-night-tour.mjs";
import { planOf } from "./drive-long-proof.mjs";

// The two island drives of #5501, each on its own and with the stuck spot photographed:
//   leg 1: the Saint-Philippe lot -> the East Rise coal face (a bought car, by road)
//   leg 2: the East Rise coal face -> the power plant coal yard (the car set down at the rock with parkat)
// On `up --mission island --profile full --hold 30` (one client):
//   node agent-box/session.mjs island-drive-5501 [--legs 1,2] [--budget 900]
// Each leg prints one LEG line; a stuck leg gets pictures from behind and above the car (tmp/island-drive-5501/).
const ROCK = "Fit_eastrise_mine_mine_ore_2";
const ROCK_AT = [6681.3, 7929.6];
const EAST_RISE = [6684, 7915];
const BUYER_AT = [5872, 9801];
const OUT = join(ROOT, "tmp", "island-drive-5501");
const arg = (name, fallback) => {
  const i = process.argv.indexOf(name);
  return i > 0 && process.argv[i + 1] ? process.argv[i + 1] : fallback;
};

async function run() {
  const only = String(arg("--legs", "1,2")).split(",").map(Number);
  const budget = Number(arg("--budget", "900"));
  const k = await openKit("island-drive-5501");
  const { h, on, wait, step, state, serverLog } = k;
  mkdirSync(OUT, { recursive: true });
  const veh = () => kv(on({ verb: "vehicle", words: ["state"] }).detail);
  const carAt = () => {
    const v = veh();
    const p = String(v.pos ?? "").split(",").map(Number);
    if (v.seat === "pilot" && p.length === 3) return p;
    const q = String(state().parkedat ?? "").split(",").map(Number);
    return q.length === 3 && q.every(Number.isFinite) ? q : null;
  };
  const pic = (name, spec) => {
    const r = on(spec, 40000);
    wait(1200);
    const src = h.resolveCapture(r.detail);
    if (src && existsSync(src)) {
      const to = join(OUT, `${name}${extname(src).toLowerCase() || ".bmp"}`);
      copyFileSync(src, to);
      console.log(`PICTURE ${to}`);
    } else console.log(`PICTURE-MISSING ${name} (${r.status} ${String(r.detail).slice(0, 120)})`);
  };
  let lastEnter = { detail: "" };
  const seated = () => {
    if (veh().seat === "pilot") return true;
    let p = carAt();
    if (!p) return false;
    for (let n = 0; n < 9; n++) {
      if (n > 0) {
        // The car's real place: the enter reply names it (the state's parkedat is where it was bought).
        const q = String(kv(lastEnter.detail).pos ?? "").split(",").map(Number);
        if (q.length === 3 && q.every(Number.isFinite)) p = q;
        const a = ((n - 1) * Math.PI) / 4;
        on({ verb: "capture", mode: "world", name: "d_door", x: p[0], y: p[1], z: p[2], ox: Number((3 * Math.cos(a)).toFixed(2)), oy: 0.3, oz: Number((3 * Math.sin(a)).toFixed(2)), hour: 11 }, 40000);
        wait(1200);
        on({ verb: "use", className: "LF_VehicleLockAction" }, 10000);
        wait(1300);
      }
      lastEnter = on({ verb: "vehicle", words: ["enter", "driver", `at=${p[0]},${p[2]}`, "r=25"] }, 15000);
      wait(2500);
      if (veh().seat === "pilot") return true;
    }
    return false;
  };
  const driveLeg = (label, goal, near, speed = 55) => {
    const plan = on({ verb: "drive", words: ["plan", goal.join(","), `near=${near.join(",")}`] }, 60000);
    const end = roadEndOf(plan.detail, goal);
    const pl = planOf(plan.detail);
    console.log(`PLAN ${label}: ${pl ? `${pl.route} m by road, ${pl.straight} m straight` : String(plan.detail).slice(0, 120)}; end ${end.join(",")}`);
    const mark = serverLog().length;
    let last = { status: "not_started" };
    let drivenAll = 0;
    let timeAll = 0;
    for (let attempt = 0; attempt < 4; attempt++) {
      const r = driveAndFollow(on, wait, ["road", end.join(","), `speed=${speed}`, `timeout=${budget}`, "tol=10", "mode=input"], { label, maxMs: (budget + 30) * 1000 });
      last = { ...r.end, started: r.started };
      // A shut gate splits a leg into several drives: the metres and seconds are the sum.
      drivenAll += parseFloat(last.driven ?? "0");
      timeAll += parseFloat(last.time ?? "0");
      if (r.started.status !== "ok" || !/shut_door/.test(last.why ?? "")) break;
      const at = String(veh().pos ?? "").split(",").map(Number);
      const gate = openShutGate(on, wait, at);
      console.log(`GATE ${label}: ${gate.doors} door(s), opened ${gate.opened || "none"}, back at the wheel ${gate.entered}`);
      if (!gate.opened || !gate.entered) break;
    }
    const leg = { label, status: last.status, driven: drivenAll, time: timeAll, err: last.err, why: last.why };
    console.log(`LEG ${label}: ${leg.status} ${leg.driven} m in ${leg.time} s game time, err ${leg.err} m${leg.why ? `, why ${leg.why}` : ""}; stuckat ${last.stuckat ?? "-"}`);
    // The drive's own console lines (stuck spots, blockers, the fan) go into the output.
    for (const line of serverLog().slice(mark).split("\n").filter((l) => /\[LFDebug:AgentHarness\] drive (stuck|creep stuck|escape|approach|replan)/.test(l)).slice(-14)) console.log(`LOG  ${line.slice(0, 360)}`);
    const p = carAt();
    if (p && leg.status !== "arrived" && leg.status !== "close") {
      pic(`${label}_behind`, { verb: "capture", mode: "world", name: `d_${label}_behind`, x: p[0], y: p[1], z: p[2], ox: -7, oy: 3.5, oz: 0, hour: 11 });
      pic(`${label}_above`, { verb: "capture", mode: "world", name: `d_${label}_above`, x: p[0], y: p[1], z: p[2], ox: 0.5, oy: 28, oz: 0.5, hour: 11 });
      pic(`${label}_side`, { verb: "capture", mode: "world", name: `d_${label}_side`, x: p[0], y: p[1], z: p[2], ox: 0, oy: 1.6, oz: 7, hour: 11 });
    }
    on({ verb: "vehicle", words: ["stop"] });
    wait(1500);
    return leg;
  };
  const reached = (leg) => /^(arrived|close)$/.test(String(leg.status));

  on({ verb: "time", hour: 11.0 }, 15000);
  let st = state();
  if (!st.parked || st.parked === "none") {
    on({ verb: "checkpoint", words: ["10"] }, 20000);
    wait(3000);
    on({ verb: "licence", name: "DRIVING_LICENCE" }, 10000);
    wait(1000);
    on({ verb: "stand", entityName: LOT });
    wait(2000);
    on({ verb: "use", className: "LF_VehicleBuyAction", entityName: LOT }, 10000);
    wait(2000);
    const widget = /Car\d+_Action/.exec(String(on({ verb: "ui" }).detail))?.[0] ?? "Car0_Action";
    on({ verb: "click", widget });
    wait(4000);
    on({ verb: "click", widget: "LotClose" });
    wait(1000);
    st = state();
  }
  const bought = !!st.parked && st.parked !== "none";
  // A car that is already out of the lot (leg 2 on its own) is set down at the rock below; only leg 1 starts seated at the lot.
  if (only.includes(1)) enterWhenThere(on, wait, LOT_PAD, 6);
  wait(1500);
  const sit = bought ? (only.includes(1) ? seated() : true) : false;
  step("0 a car is owned and, for leg 1, the character sits at its wheel", bought && sit, `parked=${st.parked} veh=${veh().veh}`);
  if (!bought || !sit) return k.finish();

  if (only.includes(1)) {
    const leg = driveLeg("lot_to_east_rise", ROCK_AT, EAST_RISE);
    step("1 the car is driven by road from the lot to the East Rise coal face", reached(leg) && leg.driven > 1500, `${leg.status} ${leg.driven} m in ${leg.time} s, ${leg.err} m from the road end`);
  }
  if (only.includes(2)) {
    // Straight on from leg 1 the driver stays at the wheel; on its own, the car is set down at the rock and entered.
    if (!only.includes(1)) {
      on({ verb: "vehicle", words: ["exit", "force"] }, 10000);
      wait(1500);
      const re = on({ verb: "parkat", words: [ROCK, "8"] }, 15000);
      wait(2500);
      console.log(`PARKAT at the rock: ${re.status} ${String(re.detail).slice(0, 80)}`);
    }
    if (!seated()) return k.finish();
    const leg = driveLeg("east_rise_to_power_plant", BUYER_AT, BUYER_AT);
    step("2 the car is driven by road from East Rise to the power plant coal yard", reached(leg) && leg.driven > 1500, `${leg.status} ${leg.driven} m in ${leg.time} s, ${leg.err} m from the road end`);
  }
  return k.finish();
}

export default {
  name: "island-drive-5501",
  usage: "island-drive-5501 [--legs 1,2] [--budget 900]   (on `up --mission island --profile full --hold 30`, one client; buys a car, drives lot -> East Rise and East Rise -> power plant by road, photographs a stuck spot)",
  run: () => run(),
};
