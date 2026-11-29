import { readFileSync } from "node:fs";
import { join } from "node:path";
import { arrive, clientBox, newestLog, parseState, sessionDir, sessionPaths } from "../session.mjs";
import { driveAndFollow, kv, openShutGate } from "./drive-proof.mjs";

// #5196, #5197: one ambulance run, driven. Client 1 clocks in as the medic at the Saint-Philippe clinic; client 2 goes
// down at the dock. The medic draws the ambulance from the motor pool (the first draw of a fresh world must not be
// refused), drives it by road to the patient, opening any shut gate on the way with its door action as a player does,
// loads the patient into the stretcher seat, drives back to the clinic and puts them in a bed. Every step is judged from
// the server's log line; the pictures are the medic's view at each step and the patient's view on the stretcher.
//   node agent-box/session.mjs up --mission island --clients 2 --profile full
//   node agent-box/session.mjs ambulance-carry [--speed 35]
//   node agent-box/session.mjs down
const DESK = "Fit_saint_philippe_clinic_lf_medic_duty_desk";
const POOL = "Fit_saint_philippe_clinic_medic_fleet_board";
const BED = "Fit_saint_philippe_clinic_lf_hospital_bed";
const DOCK = "Fit_saint_philippe_dock_dock_Place";
// The bed's layer coords; a stretcher vehicle parked within m_fBedVehicleRange (14 m) of it counts.
const BED_AT = [4435.328, 10.946, 10783.085];
const BED_RANGE_M = 14;
// LF_MedicConfig.m_fLoadRange: the ambulance must stand this close to the medic for "Load into vehicle".
const LOAD_RANGE_M = 5;

// Index of the first line at or after `from` holding every needle, or -1.
export function findLine(lines, from, ...needles) {
  for (let i = from; i < lines.length; i++) if (needles.every((n) => lines[i].includes(n))) return i;
  return -1;
}

// The bay the draw put the car in, from `drew <prefab> into the bay at <x,y,z>`: [x, y, z] or null.
export function drawnAt(lines) {
  for (const l of lines) {
    const m = /\[LFDebug:MedicCarPool\] .* drew \S+ into the bay at <?\s*(-?[\d.]+)[ ,]+(-?[\d.]+)[ ,]+(-?[\d.]+)/.exec(l);
    if (m) return [Number(m[1]), Number(m[2]), Number(m[3])];
  }
  return null;
}

const xz = (a, b) => Math.hypot(a[0] - b[0], a[2] - b[2]);
const vec = (s) => String(s ?? "").split(",").map(Number);

async function runAmbulanceCarry(args) {
  const speedAt = args.indexOf("--speed");
  const speed = speedAt >= 0 ? args[speedAt + 1] : "35";
  const h = await import("../harness.mjs");
  const dir = sessionDir();
  const on = (n, spec, timeout) => {
    h.setBoxes([clientBox(dir, n)]);
    const r = h.sendCommand(spec, timeout);
    console.log(`client ${n}: ${r.line.replace(/^\d+ /, "")} -> ${r.status} ${String(r.detail).slice(0, 240)}`);
    return r;
  };
  const wait = (ms) => Atomics.wait(new Int32Array(new SharedArrayBuffer(4)), 0, 0, ms);
  const logLines = () => {
    const f = newestLog(join(sessionPaths(dir).server, "logs"));
    return f ? readFileSync(f, "utf8").split("\n") : [];
  };
  const base = logLines().length;
  const fresh = () => logLines().slice(base);
  const state = (n) => parseState(on(n, { verb: "state" }, 10000).detail);
  const car = () => kv(on(1, { verb: "vehicle", words: ["state"] }).detail);
  const t0 = Date.now();
  const stamps = [];
  const mark = (s) => { stamps.push([s, Math.round((Date.now() - t0) / 1000)]); };
  const fails = [];
  const gates = [];
  const shot = (n, name, at, o = [6, 3, -6]) => on(n, { verb: "capture", mode: "world", name, x: at[0], y: at[1] + 0.5, z: at[2], ox: o[0], oy: o[1], oz: o[2] }, 30000);

  // Drives the car client 1 sits in by road to `goal`; a stop at a shut gate gets out, opens it and drives on (at most
  // three gates). Returns the last `drive wait` answer.
  const driveTo = (label, goal, tol) => {
    let end = { status: "not_started" };
    for (let attempt = 0; attempt < 4; attempt++) {
      if (attempt > 0) {
        if (!/shut_door/.test(end.why ?? "")) break;
        const at = vec(car().pos);
        shot(1, `ambulance_gate_${label}_${attempt}`, at, [-6, 3, 6]);
        const gate = openShutGate((spec, timeout) => on(1, spec, timeout), wait, at);
        gates.push(`${label}: ${end.why} -> opened ${gate.opened || "none"}, back at the wheel ${gate.entered}`);
        console.log(`GATE ${label}: ${gate.doors} door(s), opened ${gate.opened || "none"}, back at the wheel ${gate.entered}`);
        // No door found to open: the bar is already up or broken (a bar gate's bar is destructible; the car that
        // stopped at it can have rolled into it). Drive on; a bar still down stops the drive again.
        if (!gate.entered) break;
        shot(1, `ambulance_gate_${label}_${attempt}_open`, at, [-6, 3, 6]);
      }
      ({ end } = driveAndFollow(on.bind(null, 1), wait, ["road", `${goal[0]},${goal[2]}`, `speed=${speed}`, "timeout=240", `tol=${tol}`, "mode=input"], { maxMs: 250000, label }));
      console.log(`DRIVE ${label} attempt ${attempt}: ${end.status} why=${end.why} driven=${end.driven} err=${end.err} at=${end.at}`);
      if (end.status === "arrived") break;
    }
    return end;
  };

  arrive(on, 1, wait);
  arrive(on, 2, wait);
  wait(6000);

  // 1. Client 1 clocks in as the medic.
  if (!String(state(1).faction).includes("MEDIC")) {
    on(1, { verb: "stand", entityName: DESK });
    wait(2500);
    on(1, { verb: "look" });
    on(1, { verb: "use", className: "LF_DutyAction", entityName: DESK }, 10000);
    wait(3000);
  }
  if (!String(state(1).faction).includes("MEDIC")) fails.push("clock in: client 1 is not MEDIC after the desk");
  mark("clocked in");

  // 2. The first draw of the world (#5196): the bay must be clear.
  on(1, { verb: "stand", entityName: POOL });
  wait(2500);
  on(1, { verb: "look" });
  on(1, { verb: "use", className: "LF_MedicCarPoolDrawAction", entityName: POOL }, 10000);
  wait(3500);
  const refused = fresh().find((l) => l.includes("[LFDebug:MedicCarPool]") && l.includes("draw refused"));
  if (refused) fails.push(`draw (#5196): the first draw was refused: ${refused.slice(refused.indexOf("draw refused"))}`);
  const bay = drawnAt(fresh());
  if (!bay) {
    fails.push("draw: the car pool logged no draw");
    for (const f of fails) console.log(`FAIL  ${f}`);
    console.log("ambulance-carry: FAIL");
    return 1;
  }
  shot(1, "ambulance_drawn", bay);
  mark("ambulance drawn (first try)");

  // 3. The medic gets in at the bay.
  let enter;
  for (let i = 0; i < 6; i++) {
    enter = on(1, { verb: "vehicle", words: ["enter", "driver", `at=${bay[0]},${bay[2]}`, "r=8"] }, 15000);
    if (enter.status === "ok") break;
    wait(2000);
  }
  wait(1500);
  if (enter.status !== "ok") fails.push(`drive: the medic did not get in the ambulance: ${enter.detail}`);

  // 4. Client 2 goes down at the dock (now, so the bleed-out clock starts with the medic at the wheel).
  on(2, { verb: "stand", entityName: DOCK }, 30000);
  wait(3000);
  const victim = state(2);
  const patient = `Player${victim.player}`;
  on(1, { verb: "shoot", playerId: Number(victim.player) }, 10000);
  wait(3000);
  const downedAt = vec(state(2).pos);
  if (state(2).downed !== "1") fails.push("down: client 2 is not downed at the dock");
  console.log(`patient ${patient} down at ${downedAt.join(",")}, ${xz(downedAt, bay).toFixed(0)} m from the bay`);
  mark("patient down at the dock");

  // 5. The drive to the patient.
  const out1 = driveTo("to_dock", downedAt, 3);
  const parked1 = vec(car().pos);
  const gap1 = xz(parked1, downedAt);
  console.log(`ambulance stopped ${gap1.toFixed(1)} m from the patient (${out1.status} ${out1.why ?? ""})`);
  if (gap1 > LOAD_RANGE_M + 2.5) fails.push(`drive: the ambulance stopped ${gap1.toFixed(1)} m from the patient (${out1.status} why=${out1.why})`);
  mark(`ambulance at the patient (${gap1.toFixed(1)} m)`);

  // 5. Out, beside the body, "Load into vehicle".
  on(1, { verb: "vehicle", words: ["exit"] }, 10000);
  wait(1500);
  on(1, { verb: "stand", entityName: patient }, 30000);
  wait(2500);
  on(1, { verb: "look" });
  const load = on(1, { verb: "use", className: "LF_LoadPatientAction", entityName: patient }, 15000);
  wait(5000);
  const loadedLine = findLine(fresh(), 0, "[LFDebug:Medic]", "sits in the vehicle", "bleed-out paused: 1");
  if (load.status !== "ok" || loadedLine < 0) fails.push(`load: the patient is not on the stretcher seat (${load.status} ${load.detail}; ${findLine(fresh(), 0, "load of") >= 0 ? fresh()[findLine(fresh(), 0, "load of")].trim() : "no load line"})`);
  shot(1, "ambulance_loaded", parked1, [5, 2.5, 5]);
  on(2, { verb: "capture", mode: "ui", name: "patient_on_stretcher" }, 30000);
  mark("patient loaded");

  // 6. Back to the clinic, as close to the bed as the road goes.
  let enter2;
  for (let i = 0; i < 4; i++) {
    enter2 = on(1, { verb: "vehicle", words: ["enter", "driver", `at=${parked1[0]},${parked1[2]}`, "r=10"] }, 15000);
    if (enter2.status === "ok") break;
    wait(2000);
  }
  wait(1500);
  const out2 = driveTo("to_clinic", BED_AT, 8);
  let parked2 = vec(car().pos);
  if (xz(parked2, BED_AT) > BED_RANGE_M - 1) {
    const straight = driveAndFollow(on.bind(null, 1), wait, ["to", `${BED_AT[0]},${BED_AT[2]}`, "speed=10", "timeout=60", "tol=8", "mode=input"], { maxMs: 70000, label: "to_bed" });
    console.log(`DRIVE to_bed: ${straight.end.status} why=${straight.end.why} err=${straight.end.err}`);
    parked2 = vec(car().pos);
  }
  const gap2 = xz(parked2, BED_AT);
  console.log(`ambulance parked ${gap2.toFixed(1)} m from the bed (${out2.status} ${out2.why ?? ""})`);
  if (gap2 > BED_RANGE_M) fails.push(`drive: the ambulance parked ${gap2.toFixed(1)} m from the bed, past the ${BED_RANGE_M} m bed range`);
  const still = state(2);
  if (still.downed !== "1") fails.push(`ride: the patient is no longer downed on arrival (downed=${still.downed})`);
  shot(1, "ambulance_at_clinic", parked2, [-7, 3, -7]);
  mark(`ambulance at the clinic (${gap2.toFixed(1)} m from the bed)`);

  // 7. "Put patient in bed".
  on(1, { verb: "vehicle", words: ["exit"] }, 10000);
  wait(1500);
  on(1, { verb: "stand", entityName: BED }, 30000);
  wait(2500);
  on(1, { verb: "look" });
  const bed = on(1, { verb: "use", className: "LF_BedDeliveryAction", entityName: BED }, 20000);
  wait(6000);
  const lines = fresh();
  if (bed.status !== "ok" || findLine(lines, 0, "[LFDebug:Medic]", "put in a hospital bed by medic") < 0) fails.push(`bed: no 'put in a hospital bed' line (${bed.status} ${bed.detail})`);
  if (findLine(lines, 0, "[LFDebug:DutyBonus]", "PATIENT_DELIVERED") < 0 && findLine(lines, 0, "[LFDebug:DutyBonus]", "bonus capped for") < 0) fails.push("bed: no delivery bonus was booked or capped");
  if (state(2).downed === "1") fails.push("bed: the patient is still downed after the bed");
  on(1, { verb: "capture", mode: "ui", name: "ambulance_bed_medic" }, 30000);
  on(2, { verb: "capture", mode: "ui", name: "ambulance_bed_patient" }, 30000);
  mark("patient put in a bed");

  for (const g of gates) console.log(`gate: ${g}`);
  for (const [s, t] of stamps) console.log(`  ${String(t).padStart(4)} s  ${s}`);
  for (const f of fails) console.log(`FAIL  ${f}`);
  console.log(fails.length ? "ambulance-carry: FAIL" : `ambulance-carry: PASS (first draw, driven to the dock${gates.length ? " through the gate" : ""}, loaded, driven back, put in a bed)`);
  return fails.length ? 1 : 0;
}

function selftest() {
  const f = [];
  const at = drawnAt(["x", "12:00 SCRIPT : [LFDebug:MedicCarPool] 765 (rank 0) drew {A}Prefabs/LF_UAZ452_AmbulanceFleet.et into the bay at <4422.63,10.73,10766.4>"]);
  if (!at || at[0] !== 4422.63 || at[2] !== 10766.4) f.push("drawnAt reads the bay from the draw line");
  if (drawnAt(["[LFDebug:MedicCarPool] draw refused: a vehicle stands in the bay at <1,2,3>: x"])) f.push("drawnAt ignores a refusal");
  if (findLine(["a b", "c d"], 0, "c", "d") !== 1) f.push("findLine finds every needle on one line");
  for (const x of f) console.log(`FAIL  ${x}`);
  console.log(f.length ? "ambulance-carry selftest: FAIL" : "ambulance-carry selftest: PASS");
  return f.length ? 1 : 0;
}

export default {
  name: "ambulance-carry",
  usage: "ambulance-carry [--speed kmh] [--selftest]   (on `up --mission island --clients 2 --profile full`)",
  run: (ctx) => {
    const args = (ctx && ctx.args) || process.argv.slice(3);
    return args.includes("--selftest") ? selftest() : runAmbulanceCarry(args);
  },
};
