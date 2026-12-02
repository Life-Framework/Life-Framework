import { spawnSync } from "node:child_process";
import { mkdirSync, readFileSync, writeFileSync } from "node:fs";
import { dirname, join } from "node:path";
import { kv, openShutGate } from "./drive-proof.mjs";
import { PROOF_CAPTURES, ROOT, arrive, clientBox, newestLog, parseState, readSession, resetJailState, saveClientCaptures, sessionDir, sessionPaths } from "../session.mjs";

// The Correctional Center term on the real island, one hour of a prisoner's life (#5676, chapter #5644):
//   tools\cli session up --mission island --clients 2 --profile lowspec --hold 20 --wait
//   node agent-box/session.mjs prison-term
//   tools\cli session down
// Client 1 is the officer, client 2 the prisoner. Every beat reads its own [LFDebug:*] line from the server log:
//  1. a 20-minute sentence (the harness `prisonbreak jail 1200`) books the PRISON custody tier (Custody);
//  2. the officer signs the transfer log at the duty desk, both sit in one vehicle, the officer drives to the gate
//     and the prisoner arrives (PrisonTransfer, PrisonProperty, PrisonNumber: the coverall with its own number);
//  3. the prisoner works the laundry, the kitchen and the workshop (Jail), takes the commissary tokens and buys at the
//     hatch (Commissary), and makes the one call from the visitor phone to the officer's pager (PrisonPhone);
//  4. a REAL server restart in the middle of the term (`session restart`): the sentence, the tier and the coverall
//     are still there after the load (Custody, PrisonProperty, save loaded);
//  5. release (`prisonbreak reset`, the paid-bail ending, so the proof does not sit out 20 online minutes): the bag
//     of clothes is handed back and the tokens and the call are cleared (PrisonProperty, Commissary, PrisonPhone).
// `--sentence <s>` (default 1200, above 600 for the Correctional Center). Every step prints PASS or FAIL.

const val = (args, name, dflt) => {
  const i = args.indexOf(name);
  return i === -1 || i + 1 >= args.length ? dflt : args[i + 1];
};
const layerCoords = (layer, entity) => {
  const text = readFileSync(join(ROOT, "addons", "LF_Everon1989", "Worlds", "MainWorld", "MainWorld_Layers", layer), "utf8");
  const at = text.indexOf(`GenericEntity ${entity}`);
  const m = at < 0 ? null : /coords ([-\d.]+) ([-\d.]+) ([-\d.]+)/.exec(text.slice(at));
  return m ? [Number(m[1]), Number(m[2]), Number(m[3])] : null;
};
// The zone component's m_fRadius on that entity (the prison zone's circle; 100 m when not found).
const layerRadius = (layer, entity) => {
  const text = readFileSync(join(ROOT, "addons", "LF_Everon1989", "Worlds", "MainWorld", "MainWorld_Layers", layer), "utf8");
  const at = text.indexOf(`GenericEntity ${entity}`);
  const m = at < 0 ? null : /m_fRadius ([\d.]+)/.exec(text.slice(at));
  return m ? Number(m[1]) : 100;
};

async function runPrisonTerm(ctx) {
  const args = ctx?.args ?? [];
  const sentence = Number(val(args, "--sentence", "1200"));
  // `--transfer harness` skips the car pool and the 7.5 km drive (the run arrives through `prisonbreak transfer`),
  // for a run whose subject is the term and the restart; the default `drive` is the whole van run.
  const harnessTransfer = val(args, "--transfer", "drive") === "harness";
  const h = await import("../harness.mjs");
  const dir = sessionDir();
  const on = (n, spec, timeout) => {
    h.setBoxes([clientBox(dir, n)]);
    const r = h.sendCommand(spec, timeout);
    console.log(`client ${n}: ${r.line.replace(/^\d+ /, "")} -> ${r.status} ${String(r.detail).slice(0, 240)}`);
    return r;
  };
  const wait = (ms) => Atomics.wait(new Int32Array(new SharedArrayBuffer(4)), 0, 0, ms);
  const state = (n) => {
    let r;
    for (let i = 0; i < 8; i++) {
      r = on(n, { verb: "state" }, 10000);
      if (r.status === "ok") break;
      wait(2000);
    }
    return parseState(r.detail);
  };
  // The server log of THIS proof across the restart: each boot writes its own console.log; the older ones are kept.
  const logsDir = () => join(sessionPaths(dir).server, "logs");
  let earlier = "";
  let logFrom = 0;
  const currentLog = () => {
    const f = newestLog(logsDir());
    return f ? readFileSync(f, "utf8") : "";
  };
  const serverLog = () => (earlier + currentLog()).slice(logFrom);
  const lines = (re) => serverLog().split(/\r?\n/).filter((l) => re.test(l));
  // `--shots`: a player-view picture at each beat (needs a `--profile full` session; `session.mjs pull` before `down`).
  const shots = args.includes("--shots");
  const shot = (n, name) => {
    if (shots) on(n, { verb: "capture", mode: "ui", name: `prison_${name}` }, 30000);
  };
  const steps = [];
  const step = (name, ok, why) => {
    steps.push({ name, ok, why });
    console.log(`${ok ? "PASS" : "FAIL"}  ${name}${ok ? "" : `: ${why}`}`);
    return ok;
  };
  const finish = () => {
    const failed = steps.filter((s) => !s.ok);
    console.log("");
    for (const s of steps) console.log(`${s.ok ? "PASS" : "FAIL"}  ${s.name}`);
    console.log(failed.length ? `prison term proof: FAIL (${failed.length} of ${steps.length})` : `prison term proof: PASS (${steps.length} steps)`);
    const kept = serverLog().split(/\r?\n/).filter((l) => /LFDebug:(Custody|PrisonTransfer|PrisonProperty|PrisonNumber|PrisonPhone|PrisonZone|Commissary|Jail|AgentHarness)\]/.test(l));
    mkdirSync(join(ROOT, "tmp"), { recursive: true });
    writeFileSync(join(ROOT, "tmp", "prison-term-server.txt"), kept.join("\n"));
    return failed.length ? 1 : 0;
  };

  if (!(sentence > 600 && sentence <= 1800)) {
    console.log(`FAIL  --sentence must be 601 to 1800 seconds (the Correctional Center tier, got ${sentence})`);
    return 1;
  }
  const DESK = "Fit_saint_philippe_police_police_kit_duty_desk"; // town-layout-ok: a session walk target
  const POOL = "Fit_saint_philippe_police_cars_board"; // town-layout-ok: the car pool board
  const VAN = "veh_S105_Police"; // the harness filter: part of the pool car's path Prefabs/Vehicles/Liveries/LF_S105_Police.et
  const P = (id) => `Fit_prison_${id}`;
  const CLERK = P("gate_prison_gate_property_clerk");
  const STATIONS = [
    ["laundry", P("work_prison_work_laundry_station")],
    ["kitchen", P("work_prison_work_kitchen_station")],
    ["workshop", P("work_prison_work_workshop_station")],
  ];
  const HATCH = P("work_prison_work_hatch");
  const PHONE = "Fit_prison_visit_visit_phone";
  const gate = layerCoords("Place_prison_gate.layer", "Fit_prison_gate_prison_gate_zone");
  const gateRadius = layerRadius("Place_prison_gate.layer", "Fit_prison_gate_prison_gate_zone");
  const deskAt = layerCoords("Place_saint-philippe_police.layer", DESK);
  if (!gate || !deskAt) {
    console.log(`FAIL  the proof needs the gate zone (${gate}) and the duty desk (${deskAt}) in the pack layers`);
    return 1;
  }

  // Config: no grace minutes, so the officer's clock-in is not held back.
  const flagship = JSON.parse(readFileSync(join(ROOT, "server", "flagship", "config.json"), "utf8"));
  const ownerFile = join(sessionPaths(dir).server, "profile", "LifeFramework", "config.json");
  const c = structuredClone(flagship);
  c.grace = { minutes: 0 };
  mkdirSync(dirname(ownerFile), { recursive: true });
  writeFileSync(ownerFile, JSON.stringify(c, null, 2));
  for (const n of [1, 2]) arrive(on, n, wait);
  for (const n of [1, 2]) { wait(3000); on(n, { verb: "click", widget: "WelcomeGuideDismissButton" }, 10000); }
  wait(8000);
  on(1, { verb: "configreload" }, 10000);
  wait(3500);
  resetJailState(on, wait);
  logFrom = currentLog().length;
  const officer = state(1).player;
  const prisoner = state(2).player;
  console.log(`officer player ${officer}, prisoner player ${prisoner}`);

  // The officer is on duty (a seeded roster account sees only Clock in; fill the form when the Apply row is offered).
  on(1, { verb: "stand", entityName: DESK });
  wait(2500);
  if (/LF_PoliceApplyAction/.test(String(on(1, { verb: "look" }).detail))) {
    on(1, { verb: "use", className: "LF_PoliceApplyAction", entityName: DESK }, 10000);
    wait(1500);
    on(1, { verb: "type", widget: "PolAppName", text: "Ada_Newcomer" });
    on(1, { verb: "type", widget: "PolAppWhy", text: "Keep_Saint_Philippe_safe" });
    on(1, { verb: "type", widget: "PolAppAvailability", text: "Evenings" });
    on(1, { verb: "click", widget: "PolAppSubmit" });
    wait(3000);
  }
  if (state(1).duty !== "1") on(1, { verb: "use", className: "LF_DutyAction", entityName: DESK }, 10000);
  wait(3000);
  if (!step("the officer is on duty", state(1).duty === "1" || /police/i.test(String(state(1).duty)), `duty=${state(1).duty}`)) return finish();

  // 1. The sentence books the Correctional Center tier.
  const jail = on(2, { verb: "prisonbreak", words: ["jail", String(sentence)] }, 10000);
  wait(2500);
  const jailLeft = Number(state(2).jail) || 0;
  step(`a ${Math.round(sentence / 60)}-minute sentence books the Correctional Center tier`, jail.status === "ok" && jailLeft > 600 && lines(/LFDebug:Custody\][^\n]*booked seconds=\d+ tier=TRANSFER_PENDING/).length > 0, `use=${jail.status} ${jail.detail}; jail=${jailLeft}; custody lines=${lines(/LFDebug:Custody\]/).slice(-2).join(" / ")}`);
  if (!(jailLeft > 600)) return finish();

  // 2. The transfer: the officer signs the log, both sit in one vehicle, the officer drives to the compound gate.
  const open = on(1, { verb: "use", className: "LF_PrisonTransferLogAction", entityName: DESK }, 10000);
  wait(2500);
  on(1, { verb: "ui", mode: "text" }, 10000);
  const sign = on(1, { verb: "click", widget: "TransferSign0" }, 10000);
  wait(2500);
  shot(1, "transfer_log_signed");
  step("the officer signs the transfer log at the duty desk", open.status === "ok" && sign.status === "ok" && lines(/LFDebug:PrisonTransfer\] log signed: officer/).length > 0, `open=${open.status} ${open.detail}; sign=${sign.status} ${sign.detail}; ${lines(/LFDebug:PrisonTransfer\]/).slice(-2).join(" / ")}`);

  const arrivedNow = () => lines(/LFDebug:PrisonTransfer\][^\n]*arrived at the compound gate: transfer complete/).length > 0;
  let driveState = "";
  let drive = { status: "" };
  if (harnessTransfer) {
    // `--transfer harness`: the signed run takes its real arrival step at the gate with no drive (#5938).
    drive = on(2, { verb: "prisonbreak", words: ["transfer"] }, 10000);
    wait(6000);
    driveState = "harness transfer, no drive";
  } else {
  // The van is the car an officer draws at the pool board (the Cadet's slot 0, the S105 in POLICE livery): it stands
  // in the open bay south of the villa (#5888). The parked lot UAZs are dressing, boxed in by barriers and each other.
  on(1, { verb: "stand", entityName: POOL });
  wait(2500);
  const drawn = on(1, { verb: "use", className: "LF_PoliceCarPoolDrawAction__0", entityName: POOL }, 10000);
  wait(3000);
  step("the officer draws a police car at the pool board", drawn.status === "ok" && lines(/LFDebug:CarPool\]/).length > 0, `use=${drawn.status} ${drawn.detail}; ${lines(/LFDebug:CarPool\]/).slice(-2).join(" / ")}`);
  // The new car can reach the officer's client a few seconds after the draw (a full-profile session: `no_vehicle_within_40m`
  // at 3 s, in at 9 s): ask again before calling it missing.
  let driver = on(1, { verb: "vehicle", words: ["enter", "driver", VAN, "r=40"] }, 20000);
  for (let t = 0; t < 4 && driver.status !== "ok"; t++) {
    wait(3000);
    driver = on(1, { verb: "vehicle", words: ["enter", "driver", VAN, "r=40"] }, 20000);
  }
  wait(1500);
  // The prisoner's body is in the cell: put it at the vehicle first, then in the passenger seat.
  on(2, { verb: "stand", entityName: POOL });
  wait(3000);
  let passenger = on(2, { verb: "vehicle", words: ["enter", "passenger", VAN, "r=40"] }, 20000);
  for (let t = 0; t < 4 && passenger.status !== "ok"; t++) {
    wait(3000);
    passenger = on(2, { verb: "vehicle", words: ["enter", "passenger", VAN, "r=40"] }, 20000);
  }
  wait(6000);
  shot(1, "van_officer");
  shot(2, "van_prisoner");
  step("the prisoner is in the vehicle, the run reads it", driver.status === "ok" && passenger.status === "ok" && lines(/LFDebug:PrisonTransfer\][^\n]*is in the vehicle, officer/).length > 0, `driver=${driver.status} ${driver.detail}; passenger=${passenger.status} ${passenger.detail}; ${lines(/LFDebug:PrisonTransfer\]/).slice(-2).join(" / ")}`);

  // `drive road` answers once it is under way: read the car until the transfer completes or the leg ends. The
  // harness driver leaves the road on the stony stretch near 6270,8100 at 70 km/h (rocks in the lane, then a spruce),
  // so the 7.5 km run is three legs: full speed to the stretch, 30 km/h through it, full speed to the gate.
  const LEGS = [
    [6273, 8160, 70, 360, 25],
    [6300, 7900, 30, 200, 25],
    [Math.round(gate[0]), Math.round(gate[2]), 70, 360, 60],
  ];
  // A boom barrier across the road (one stands shut at 6723,7118): the officer gets out and lifts it, as a player does.
  const officerOn = (spec, timeout) => on(1, spec, timeout);
  for (const [x, z, speed, timeout, tol] of LEGS) {
    for (let attempt = 0; attempt < 3 && !arrivedNow(); attempt++) {
      drive = on(1, { verb: "drive", words: ["road", `${x},${z}`, `speed=${speed}`, `timeout=${timeout}`, `tol=${tol}`, "wait"] }, (timeout + 60) * 1000);
      for (let i = 0; i < timeout / 10 + 6 && !arrivedNow(); i++) {
        wait(10000);
        driveState = String(on(1, { verb: "vehicle", words: ["state"] }, 10000).detail);
        if (/drive=(arrived|close|distance|stopped|timeout|stuck|lost_vehicle|exited)|seat=none/.test(driveState)) break;
      }
      if (arrivedNow() || !/drive=stuck/.test(driveState)) break;
      const end = String(on(1, { verb: "drive", words: ["wait"] }, 30000).detail);
      if (!/shut_door/.test(end)) break;
      const gateOpen = openShutGate(officerOn, wait, String(kv(driveState).pos ?? "").split(",").map(Number));
      console.log(`GATE ${x},${z}: ${gateOpen.doors} door(s), opened ${gateOpen.opened || "none"}, back at the wheel ${gateOpen.entered}`);
      if (!gateOpen.opened || !gateOpen.entered) break;
    }
    if (arrivedNow() || /drive=(stuck|lost_vehicle|exited)/.test(driveState)) break;
  }
  }
  wait(4000);
  shot(1, "van_end_officer");
  shot(2, "van_end_prisoner");
  const arrived = arrivedNow();
  step(harnessTransfer ? "the signed run arrives at the gate (harness transfer, no drive)" : "the officer drives the van to the gate and the transfer completes", arrived, `drive=${drive.status}; car ${driveState.slice(0, 160)}; ${lines(/LFDebug:(PrisonTransfer|Custody)\]/).slice(-3).join(" / ")}`);
  step("the transport run is paid inside the duty cap", lines(/transport bonus, paid at clock-out/).length > 0, `${lines(/transport bonus/).slice(-2).join(" / ")}`);
  on(1, { verb: "vehicle", words: ["exit", "force"] }, 10000);
  on(2, { verb: "vehicle", words: ["exit", "force"] }, 10000);
  wait(2000);
  if (!arrived) return finish();

  // The gate: the coverall with its own number, the bag with the property clerk.
  wait(3000);
  shot(2, "gate_coverall");
  step("the prisoner wears the coverall with its own number and the clerk keeps the bag", lines(/LFDebug:PrisonProperty\][^\n]*(changed into the outfit at the gate|at the gate: the property clerk keeps the bag)/).length > 0 && lines(/LFDebug:PrisonNumber\][^\n]*wears (the coverall printed|number|No)/i).length > 0, `${lines(/LFDebug:Prison(Property|Number)\]/).slice(-3).join(" / ")}`);
  const term = Number(state(2).jail) || 0;
  step("the term at the Correctional Center is capped and still running", term > 0 && term <= 1800, `jail=${term}`);

  // 3. Work, tokens, the hatch, the visitor phone.
  let shifts = 0;
  for (const [id, entity] of STATIONS) {
    // The first stand after the long jump from the van can reach the server late ("out of reach of the station"):
    // stand and use again once when the shift did not start.
    let r;
    for (let t = 0; t < 2; t++) {
      on(2, { verb: "stand", entityName: entity });
      wait(t === 0 ? 2500 : 5000);
      r = on(2, { verb: "use", className: "LF_PrisonWorkAction", entityName: entity }, 10000);
      wait(1500);
      if (lines(new RegExp(`LFDebug:Jail\\][^\\n]*prison work ${id} started by`)).length > 0) break;
    }
    shot(2, `station_${id}`);
    wait(12500);
    if (r.status === "ok" && lines(new RegExp(`LFDebug:Jail\\][^\\n]*prison work ${id} done by`)).length > 0) shifts++;
  }
  const afterWork = Number(state(2).jail) || 0;
  step("three prison work shifts take time off the term", shifts === 3 && afterWork < term, `shifts=${shifts}; jail ${term} -> ${afterWork}; ${lines(/LFDebug:Jail\][^\n]*prison work/).slice(-3).join(" / ")}`);
  step("each shift earns commissary tokens", lines(/LFDebug:Commissary\][^\n]*earned \d+ token/).length >= 1, `${lines(/LFDebug:Commissary\]/).slice(-3).join(" / ")}`);
  on(2, { verb: "stand", entityName: HATCH });
  wait(2500);
  shot(2, "hatch_rows");
  const hatch = on(2, { verb: "use", className: "LF_CommissaryHatchAction", entityName: HATCH }, 10000);
  wait(2500);
  shot(2, "hatch_bought");
  step("the hatch sells coffee for tokens", hatch.status === "ok" && lines(/LFDebug:Commissary\][^\n]*hatch sold/).length > 0, `use=${hatch.status} ${hatch.detail}; ${lines(/LFDebug:Commissary\]/).slice(-2).join(" / ")}`);
  on(2, { verb: "stand", entityName: PHONE });
  wait(2500);
  shot(2, "phone_rows");
  const call = on(2, { verb: "use", className: "LF_PrisonPhoneAction", entityName: PHONE }, 10000);
  wait(2500);
  shot(2, "phone_called");
  shot(1, "pager_officer");
  step("one call from the visitor phone pages the officer", call.status === "ok" && lines(/LFDebug:PrisonPhone\][^\n]*called the pager of/).length > 0, `use=${call.status} ${call.detail}; ${lines(/LFDebug:PrisonPhone\]/).slice(-2).join(" / ")}`);
  const second = on(2, { verb: "use", className: "LF_PrisonPhoneAction", entityName: PHONE }, 10000);
  wait(1500);
  step("a second call is refused", lines(/LFDebug:PrisonPhone\][^\n]*call refused for/).length > 0 || second.status !== "ok", `use=${second.status} ${second.detail}`);

  // 4. The real restart in the middle of the term.
  const before = Number(state(2).jail) || 0;
  // The restart clears each client's capture folder: park the pictures taken so far where `session.mjs pull` finds them
  // (tmp/proof-captures/<stamp>-before-restart/, copied by `pull` as proof-captures/; RC 2026-12-02 lost 13 of 15).
  if (shots) {
    const keep = join(PROOF_CAPTURES, `${new Date().toISOString().replace(/[:.]/g, "-").slice(0, 19)}-before-restart`);
    const kept = saveClientCaptures(dir, keep);
    console.log(`prison-term: ${kept} pictures kept before the restart in ${keep}`);
  }
  earlier += currentLog();
  const pre = earlier.length;
  logFrom = Math.min(logFrom, pre);
  const rs = spawnSync(process.execPath, [join(ROOT, "tools", "cli.mjs"), "session", "restart"], { encoding: "utf8", windowsHide: true, env: { ...process.env, LF_SESSION_ROUTED: "1" }, timeout: 480000 });
  process.stdout.write(rs.stdout ?? "");
  const s2 = readSession(dir);
  step("the server restarts from its save (the real session restart)", rs.status === 0 && !!s2?.readyAt, `session restart exited ${rs.status}`);
  wait(10000);
  let after = state(2);
  for (let i = 0; i < 6 && !(Number(after.jail) > 0); i++) {
    wait(5000);
    after = state(2);
  }
  shot(2, "after_restart");
  const left = Number(after.jail) || 0;
  step("after the restart the prisoner is still serving the same term", left > 0 && left <= before + 5 && lines(/save loaded:/).length > 0, `jail before=${before} after=${left}; ${lines(/save loaded:/).slice(-1).join("")}`);
  // #5938: the body comes back inside the compound (the gate zone's circle), and the zone never calls it an escape.
  const at = String(after.pos ?? "").split(",").map(Number);
  const off = at.length >= 3 && at.every(Number.isFinite) ? Math.hypot(at[0] - gate[0], at[2] - gate[2]) : Infinity;
  step("after the restart the prisoner stands inside the compound", off <= gateRadius, `pos=${after.pos} is ${Math.round(off)} m from the gate zone (radius ${gateRadius}); ${lines(/LFDebug:Jail\][^\n]*spawn/).slice(-2).join(" / ")}`);
  const escapes = (earlier + currentLog()).slice(pre).split(/\r?\n/).filter((l) => /LFDebug:PrisonZone\][^\n]*escapee/.test(l));
  step("after the restart the zone calls no escape", escapes.length === 0, escapes.slice(-1).join(""));
  step("the custody tier and the coverall are loaded back", lines(/LFDebug:Custody\]/).length > 0 && lines(/LFDebug:PrisonProperty\]/).length > 0, `${lines(/LFDebug:(Custody|PrisonProperty)\]/).slice(-3).join(" / ")}`);

  // 5. Release: the sentence ends like a paid bail; the clothes come back from the property clerk, the tokens and the call clear.
  const mark = serverLog().length;
  resetJailState(on, wait);
  shot(2, "released_clothes");
  const tail = serverLog().slice(mark);
  const sawTail = (re) => tail.split(/\r?\n/).some((l) => re.test(l));
  step("release hands the bag of clothes back", sawTail(/LFDebug:PrisonProperty\][^\n]*property bag of [^\n]* handed back/), `${tail.split(/\r?\n/).filter((l) => /PrisonProperty/.test(l)).slice(-2).join(" / ")}`);
  step("release clears the tokens and gives the call back", sawTail(/LFDebug:Commissary\][^\n]*released/) && sawTail(/LFDebug:PrisonPhone\][^\n]*released/), `${tail.split(/\r?\n/).filter((l) => /Commissary|PrisonPhone/.test(l)).slice(-2).join(" / ")}`);
  step("the prisoner is free", (Number(state(2).jail) || 0) === 0, `jail=${state(2).jail}`);
  return finish();
}

export default {
  name: "prison-term",
  usage: "prison-term [--sentence <s, 601-1800, default 1200>] [--transfer drive|harness] [--shots]   (up --mission island --clients 2 --profile lowspec --hold 20 --wait; --shots needs --profile full and keeps the pre-restart pictures, `session.mjs pull` brings them back as proof-captures/)",
  run: (ctx) => runPrisonTerm(ctx),
};
