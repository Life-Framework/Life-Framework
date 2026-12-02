import { arrive, clientBox, sessionDir } from "../session.mjs";
import { allServerLogs, toastOf } from "./_island-kit.mjs";
import { enterWhenThere, kv } from "./drive-proof.mjs";
import { MONEY, parseMoney } from "./_money.mjs";

// proof tow-and-impound (#5736, RF-8 of the 0.5.0 police chapter): the tow loop end to end on the island with two
// players, each beat read from the server's log line, not from a toast.
//   client 2 (the owner) buys a car, drives it onto a road, leaves it and walks off
//   -> dispatch posts a TOW call for the standing car (LF_TowCalls, #5731)
//   client 1 (the officer, rostered, Cadet) clocks in, takes the call at the board, draws the police tow truck from
//   the pool (#5729), drives to the car, "Hook car" (#5730), drives to the impound lot; the car reads TOWED and the
//   officer's $50 bonus is booked inside the cap (#5732)
//   -> the owner pays the tow fee at the impound desk and the car is released; the fee goes to the treasury
//   -> the officer takes the Lieutenant checkpoint (rank, pilot license), draws the police helicopter at the hangar
//   pad (#5734) and it goes back to the hangar when the officer clocks out.
//   node agent-box/session.mjs up --mission island --clients 2 --profile lowspec --roster 1 --wait
//   node agent-box/session.mjs tow-and-impound
//   node agent-box/session.mjs down
// The wait for the call is real time: a car on a road is reported after LF_TowCalls.ROAD_WAIT_SECONDS (300 s) and the
// next 30 s scan (the scan reads the unix clock, so no harness clock skips it). The proof waits up to CALL_BUDGET_MS.
const OFFICER = 1;
const OWNER = 2;
const LOT = "Fit_saint_philippe_carlot_vehicle_lot";
const LOT_PAD = [4390.0, 10639.2];
const BAY_PAD = [4687.6, 10751.7];
const IMPOUND_DESK = "Fit_saint_philippe_carlot_impound_desk";
// The desk's yard pad: the desk (4396.787, 10627.88) + m_vOffset (9, 14.5); inside the truck's 40 m arrival radius.
const IMPOUND_PAD = [4405.8, 10642.4];
const DESK = "Fit_saint_philippe_police_police_kit_duty_desk"; // town-layout-ok: a session walk target; nothing asserts where it stands
const BOARD = "Fit_saint_philippe_police_police_kit_dispatch_board"; // town-layout-ok: a session walk target
const POOL = "Fit_saint_philippe_police_cars_board"; // town-layout-ok: the car pool board
const HANGAR = process.env.HANGAR_PAD ?? "Fit_airfield_apron_airfield_apron_hangar_pad";
const TRUCK = "veh_PoliceTow"; // part of the prefab path Prefabs/Vehicles/Liveries/LF_Ural4320_PoliceTow.et
const CALL_BUDGET_MS = 9 * 60 * 1000;
const HOOK_REACH_M = 12; // inside LF_PoliceTow.HOOK_METRES (15), the truck's origin to the car's
const LEG_BUDGET_MS = 6 * 60 * 1000; // real time one drive attempt gets
const LEG_TRIES = 3;

// Pure: how many lines of the log carry `[LFDebug:<feature>]` and every phrase.
export function lines(log, feature, ...phrases) {
  return String(log)
    .split("\n")
    .filter((l) => l.includes(`[LFDebug:${feature}]`) && phrases.every((p) => l.includes(p)));
}

// Pure: "pos=x,y,z" of a `vehicle state` answer -> [x, y, z], or null.
export function posOf(detail) {
  const p = String(kv(detail).pos ?? "").split(",").map(Number);
  return p.length === 3 && p.every(Number.isFinite) ? p : null;
}

// Pure: the ground distance of two points, each [x, z] or [x, y, z].
export function flat(a, b) {
  const z = (p) => p[p.length - 1];
  return Math.hypot(a[0] - b[0], z(a) - z(b));
}

function selftest() {
  const f = [];
  const log = "x\n[LFDebug:TowCalls] tow call #3 for veh7 at 'Main Street'\n[LFDebug:PoliceTow] hooked veh7 plate=AB 12 to truck 5\n[LFDebug:PoliceTow] noise";
  if (lines(log, "TowCalls", "tow call #").length !== 1) f.push("lines finds the call");
  if (lines(log, "PoliceTow", "hooked", "veh7").length !== 1) f.push("lines needs every phrase");
  if (lines(log, "PoliceTow", "dropped").length !== 0) f.push("lines misses what is absent");
  const p = posOf("seat=driver veh=S105.et pos=10.5,20,-30.25 drive=idle");
  if (!p || p[0] !== 10.5 || p[2] !== -30.25) f.push("posOf reads x,y,z");
  if (posOf("seat=none") !== null) f.push("posOf reads none");
  if (Math.round(flat([0, 5, 0], [3, 9, 4])) !== 5) f.push("flat is the ground distance of x,y,z points");
  if (Math.round(flat([0, 0], [3, 4])) !== 5) f.push("flat reads x,z pairs");
  if (toastOf("toast=Released") !== "Released") f.push("toastOf");
  for (const x of f) console.log(`FAIL  ${x}`);
  console.log(f.length ? "tow-and-impound selftest: FAIL" : "tow-and-impound selftest: PASS");
  return f.length ? 1 : 0;
}

async function run(args) {
  if (args.includes("--selftest")) return selftest();
  const skipCall = args.includes("--skip-call");
  const h = await import("../harness.mjs");
  const dir = sessionDir();
  const on = (n, spec, timeout) => {
    h.setBoxes([clientBox(dir, n)]);
    const r = h.sendCommand(spec, timeout ?? 10000);
    console.log(`client ${n}: ${r.line.replace(/^\d+ /, "")} -> ${r.status} ${String(r.detail ?? "").slice(0, 300)}`);
    return r;
  };
  const wait = (ms) => Atomics.wait(new Int32Array(new SharedArrayBuffer(4)), 0, 0, ms);
  const results = [];
  const step = (name, ok, detail) => {
    results.push({ name, ok });
    console.log(`${ok ? "PASS" : "FAIL"}  ${name}${detail ? `: ${detail}` : ""}`);
    return ok;
  };
  const state = (n) => {
    let r = on(n, { verb: "state" });
    for (let i = 0; i < 4 && r.status !== "ok"; i++) {
      wait(2000);
      r = on(n, { verb: "state" });
    }
    return kv(r.detail);
  };
  const log = () => allServerLogs(dir);
  const owner = (spec, t) => on(OWNER, spec, t);
  const officer = (spec, t) => on(OFFICER, spec, t);
  // Polls the server log until `feature`+`phrases` appear (a count above `after`), keeping the session leased.
  const awaitLog = (feature, phrases, after, budgetMs) => {
    const t0 = Date.now();
    for (;;) {
      const found = lines(log(), feature, ...phrases);
      if (found.length > after) return found[found.length - 1];
      if (Date.now() - t0 > budgetMs) return "";
      wait(10000);
      owner({ verb: "state" });
    }
  };

  // One drive leg of the officer's truck, driven as a player does (input mode, the default) and given the time a loaded
  // session needs: a game second runs slower than a real one with two clients and the server on one box (2026-12-01: 60 s
  // of drive in the 160 s the old poll gave it, then `vehicle stop` cut a truck that was still making headway, #5932).
  // `done()` is polled between state reads. A drive that ends or stalls for the budget is asked again from where the truck
  // stands (a fresh `drive road` re-plans the way out of a corner). Returns whether `done()` held.
  const driveLeg = (label, goal, done) => {
    for (let attempt = 1; attempt <= LEG_TRIES; attempt++) {
      const started = officer({ verb: "drive", words: ["road", `${goal[0]},${goal[1]}`, "speed=30", "timeout=300", "tol=8"] });
      if (started.status !== "ok") {
        wait(3000);
        continue;
      }
      const t0 = Date.now();
      let ended = false;
      while (!ended && Date.now() - t0 < LEG_BUDGET_MS) {
        wait(3000);
        if (done()) break;
        const d = kv(officer({ verb: "vehicle", words: ["state"] }).detail).drive ?? "";
        ended = !/^(driving|braking|stop|backing|routing)$/.test(d);
      }
      const end = ended ? officer({ verb: "drive", words: ["wait"] }, 30000) : null;
      if (done()) return true;
      console.log(`leg ${label}: attempt ${attempt} of ${LEG_TRIES} ended ${ended ? "early" : "over budget"}: ${String(end?.detail ?? "still driving").slice(0, 300)}`);
      if (!ended) officer({ verb: "vehicle", words: ["stop"] });
    }
    return false;
  };

  arrive(on, OFFICER, wait);
  arrive(on, OWNER, wait);
  wait(6000);
  for (const n of [OFFICER, OWNER]) {
    on(n, { verb: "guide", words: ["close"] });
  }

  // 1. The owner: a licence and money, the cheapest car at the lot, driven onto a road, left standing.
  owner({ verb: "checkpoint", words: ["10"] }, 20000);
  wait(3000);
  owner({ verb: "stand", entityName: LOT });
  wait(2000);
  owner({ verb: "use", className: "LF_VehicleBuyAction", entityName: LOT }, 10000);
  wait(2000);
  const widget = /Car\d+_Action/.exec(String(owner({ verb: "ui" }).detail))?.[0] ?? "Car0_Action";
  owner({ verb: "click", widget });
  wait(3500);
  let st = state(OWNER);
  step("1 the owner buys a car", !!st.parked && st.parked !== "none", `parked=${st.parked} cash=${st.cash}`);
  const cashBought = Number(st.cash || 0);
  const enter = enterWhenThere(owner, wait, LOT_PAD, 10);
  step("1b the owner sits at the wheel", enter.status === "ok", `${enter.status} ${enter.detail}`);
  const started = owner({ verb: "drive", words: ["road", BAY_PAD.join(","), "speed=30", "timeout=90", "dist=100"] });
  for (let i = 0; i < 50 && started.status === "ok"; i++) {
    wait(2000);
    const d = kv(owner({ verb: "vehicle", words: ["state"] }).detail).drive ?? "";
    if (!/^(driving|braking|stop|backing|routing)$/.test(d)) break;
  }
  owner({ verb: "drive", words: ["wait"] }, 30000);
  const carAt = posOf(owner({ verb: "vehicle", words: ["state"] }).detail);
  owner({ verb: "vehicle", words: ["stop"] });
  wait(1000);
  owner({ verb: "vehicle", words: ["exit", "force"] }, 10000);
  step("1c the car stands where the owner left it", !!carAt, `at=${carAt}`);
  // The owner walks off, more than the 50 m the call rule reads as "owner near". The lot's own entity stands 28 m
  // from the parked car (round 2026-12-12-a: no call in 14 minutes), so the owner goes to the police kit's board.
  owner({ verb: "stand", entityName: BOARD });
  const callsBefore = lines(log(), "TowCalls", "tow call #").length;
  const mark = log().length;

  // 2. The officer clocks in (an application first when the roster seed needs one) and waits for the call.
  officer({ verb: "stand", entityName: DESK });
  wait(2500);
  if (officer({ verb: "use", className: "LF_PoliceApplyAction", entityName: DESK }, 10000).status === "ok") {
    wait(1500);
    officer({ verb: "type", widget: "PolAppName", text: "Cy_Officer" });
    officer({ verb: "type", widget: "PolAppWhy", text: "Tow_proof" });
    officer({ verb: "type", widget: "PolAppAvailability", text: "Evenings" });
    officer({ verb: "click", widget: "PolAppSubmit" });
    wait(3000);
  }
  officer({ verb: "use", className: "LF_DutyAction", entityName: DESK }, 10000);
  wait(3000);
  const duty = state(OFFICER);
  step("2 the officer is on duty", String(duty.duty) === "1", `duty=${duty.duty} faction=${duty.faction}`);

  // --skip-call (a dev loop on the drive legs only): no 6-minute wait, the hook finds the car by distance.
  let vehicleId = "";
  if (!skipCall) {
    const callLine = awaitLog("TowCalls", ["tow call #"], callsBefore, CALL_BUDGET_MS);
    step("2b dispatch posts a TOW call for the standing car", !!callLine, callLine.trim());
    if (!callLine) return finish(results, "tow-and-impound");
    vehicleId = /for (\S+) at/.exec(callLine)?.[1] ?? "";

    // 3. The officer takes the call at the board (the board hangs over the duty desk spot).
    officer({ verb: "stand", entityName: DESK });
    wait(2500);
    officer({ verb: "use", className: "LF_PoliceCallBoardAction", entityName: BOARD }, 10000);
    wait(2000);
    step("3 the officer takes the tow call", lines(log().slice(mark), "PoliceCalls", "taken by").length > 0);
    // What the officer reads is a picture: the server log's call site is "<sign key>^<town key>" and `seen` reports the toast's
    // message key, so neither shows the localized words (RC 0.5.0 note 4; the picture reads "Call taken: Cafe, Saint-Philippe").
    if (args.includes("--shots")) officer({ verb: "capture", mode: "ui", name: "tow_call_taken" }, 30000);
  }

  // 4. The tow truck from the pool (slot 1 of the Cadet's board: the S105, the tow truck, the UAZ469).
  officer({ verb: "stand", entityName: POOL });
  wait(2500);
  officer({ verb: "look" });
  const drawn = officer({ verb: "use", className: "LF_PoliceCarPoolDrawAction__1", entityName: POOL }, 10000);
  wait(2500);
  const truckSeat = officer({ verb: "vehicle", words: ["enter", "driver", TRUCK, "r=30"] }, 15000);
  step("4 the officer draws the police tow truck and sits in it", drawn.status === "ok" && truckSeat.status === "ok", `${drawn.status} ${drawn.detail} / ${truckSeat.status} ${truckSeat.detail}`);

  // 5. Drive to the car, hook it.
  const reachedCar = driveLeg("to the car", [carAt[0], carAt[2]], () => {
    const here = posOf(officer({ verb: "vehicle", words: ["state"] }).detail);
    return !!here && flat(here, carAt) <= HOOK_REACH_M;
  });
  officer({ verb: "vehicle", words: ["stop"] });
  step("5a the truck reaches the car", reachedCar, `within ${HOOK_REACH_M} m of ${carAt}`);
  let hook = officer({ verb: "use", className: "LF_PoliceTowHookAction" }, 10000);
  if (hook.status !== "ok") {
    officer({ verb: "vehicle", words: ["exit", "force"] }, 10000);
    wait(1500);
    officer({ verb: "look" });
    hook = officer({ verb: "use", className: "LF_PoliceTowHookAction" }, 10000);
  }
  wait(1500);
  const hooked = lines(log().slice(mark), "PoliceTow", "hooked", vehicleId);
  step("5 the officer hooks the car", hook.status === "ok" && hooked.length > 0, `${hook.status} ${hooked[0] ?? hook.detail}`.trim());

  // 6. Drive the truck to the impound lot: the car leaves the street as TOWED, the officer is booked $50.
  officer({ verb: "vehicle", words: ["enter", "driver", TRUCK, "r=30"] }, 15000);
  // The drop fires inside 40 m of the desk (a 2 s server tick), so the leg is done when the `dropped` line is in the log.
  driveLeg("to the impound lot", IMPOUND_PAD, () => lines(log().slice(mark), "PoliceTow", "dropped", vehicleId).length > 0);
  wait(4000);
  const dropped = lines(log().slice(mark), "PoliceTow", "dropped", vehicleId);
  step("6 the truck drops the car at the impound lot", dropped.length > 0, dropped[0]?.trim() ?? "no 'dropped ... at the impound lot' line");
  const bonus = lines(log().slice(mark), "PoliceTowPay", "bonus +$", vehicleId);
  step("6b the officer's tow bonus is booked inside the duty cap", bonus.length > 0, bonus[0]?.trim() ?? "no 'bonus +$' line");
  officer({ verb: "vehicle", words: ["exit", "force"] }, 10000);

  // 7. The owner pays the fee at the desk and the car is released.
  st = state(OWNER);
  step("7 the owner's car reads towed (impounded)", !!st.parked && st.parked !== "none" && st.parkedat === "none", `parked=${st.parked} parkedat=${st.parkedat}`);
  const cashBefore = Number(st.cash || 0);
  owner({ verb: "stand", entityName: IMPOUND_DESK });
  wait(2500);
  owner({ verb: "look" });
  const collect = owner({ verb: "use", className: "LF_ImpoundCollectAction", entityName: IMPOUND_DESK }, 10000);
  wait(2500);
  st = state(OWNER);
  const paid = lines(log().slice(mark), "Vehicle", "impound collected", vehicleId);
  const fee = Number(/fee=(\d+)/.exec(paid[0] ?? "")?.[1] ?? NaN);
  step("7b the owner pays the tow fee and takes the car back", collect.status === "ok" && paid.length > 0 && fee > 0 && !!st.parkedat && st.parkedat !== "none", `${collect.status}; cash ${cashBefore} -> ${st.cash} (bought with ${cashBought} left); fee=${fee}; parkedat=${st.parkedat}`);
  const treasury = lines(log().slice(mark), "PoliceTowPay", "treasury +$", vehicleId);
  const treasuryFee = parseMoney(new RegExp(String.raw`treasury \+(${MONEY.replace("[+-]?", "")})`).exec(treasury[0] ?? "")?.[1]);
  step("7c the fee goes to the treasury, not the officer", treasury.length > 0 && treasuryFee === fee, treasury[0]?.trim() ?? "no treasury line");

  // 8. The lieutenant draws the police helicopter at the hangar pad.
  officer({ verb: "checkpoint", words: ["25"] }, 20000);
  wait(3500);
  officer({ verb: "stand", entityName: HANGAR });
  wait(2500);
  const out = /inworld=(\d+)/.exec(String(officer({ verb: "heli", words: ["list"] }).detail))?.[1] ?? "0";
  if (Number(out) > 0) {
    officer({ verb: "heli", words: ["putaway"] }, 15000);
    wait(2000);
  }
  const heliMark = log().length;
  officer({ verb: "look" });
  const draw = officer({ verb: "use", className: "LF_PoliceHeliDrawAction", entityName: HANGAR }, 10000);
  wait(2500);
  const drew = lines(log().slice(heliMark), "PoliceHeli", "drew the police helicopter");
  step("8 a lieutenant with the pilot license draws the police helicopter", draw.status === "ok" && drew.length > 0, `${draw.status} ${drew[0]?.trim() ?? lines(log().slice(heliMark), "PoliceHeli", "refused")[0] ?? ""}`.trim());

  // 9. It goes back when the officer's duty ends.
  officer({ verb: "stand", entityName: DESK });
  wait(2500);
  officer({ verb: "use", className: "LF_DutyAction", entityName: DESK }, 10000);
  wait(7000);
  const back = lines(log().slice(heliMark), "PoliceHeli", "went back to the hangar");
  step("9 the helicopter goes back to the hangar at clock-out", back.length > 0, back[0]?.trim() ?? "no 'went back to the hangar' line");
  return finish(results, "tow-and-impound");
}

function finish(results, label) {
  const failed = results.filter((r) => !r.ok);
  console.log(failed.length ? `${label}: FAIL (${failed.length} of ${results.length}: ${failed.map((r) => r.name).join("; ")})` : `${label}: PASS (${results.length} of ${results.length})`);
  return failed.length ? 1 : 0;
}

export default {
  name: "tow-and-impound",
  usage: "tow-and-impound [--selftest] [--shots]   (--shots: a picture of the call-taken toast, needs --profile full; on `up --mission island --clients 2 --roster 1`; waits ~6 min of real time for the tow call)",
  run: (ctx) => run(ctx?.args ?? []),
};
