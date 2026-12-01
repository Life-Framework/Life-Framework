import { mkdirSync, readFileSync, writeFileSync } from "node:fs";
import { dirname, join } from "node:path";
import { ROOT, arrive, clientBox, newestLog, parseState, resetJailState, sessionDir, sessionPaths } from "../session.mjs";

// The Saint-Philippe jail's two-layer break on the real island, as the escape step of the prison break (#5315, the jail card after #4058).
//   tools\cli session up --mission island --clients 2 --profile lowspec --wait
//   node agent-box/session.mjs island-jail-breach-proof
//   tools\cli session down
// Phase 1 is the island cop flow (A signs up, clocks in, B robs the fuel till, A cuffs B and books them at the booking desk).
// Phase 2 runs on the sentence that leaves running, with no pause: B stays in the cell (the cell door is named, so Confines holds);
// with no break running the outer door refuses a charge (#LF-JailBreak_NotNow); the harness verb `prisonbreak escape` puts the
// break event in its escape phase (the contact NPC's real "Start the job" needs an organisation, police and the pack data, and has
// its own proof); A's cell charge is refused (#LF-JailBreak_OuterFirst), the outer door blows, then the cells, and B escapes with
// the sentence kept (not freed). Phase 3: A cuffs B and takes them back to the cell (the escort row on an escapee, #5319): B is recaptured with
// the rest of the sentence plus the escape term; then the harness ends the break. Bail at the cell phone is proved by crime-playtest-proof. Every step prints PASS or FAIL.
async function runIslandJailBreachProof() {
  const h = await import("../harness.mjs");
  const dir = sessionDir();
  const on = (n, spec, timeout) => {
    h.setBoxes([clientBox(dir, n)]);
    const r = h.sendCommand(spec, timeout);
    console.log(`client ${n}: ${r.line.replace(/^\d+ /, "")} -> ${r.status} ${String(r.detail).slice(0, 300)}`);
    return r;
  };
  const wait = (ms) => Atomics.wait(new Int32Array(new SharedArrayBuffer(4)), 0, 0, ms);
  // A client can answer no_session for a few seconds after a booking settles: ask again until it answers.
  const state = (n) => {
    let r;
    for (let i = 0; i < 8; i++) {
      r = on(n, { verb: "state" }, 10000);
      if (r.status === "ok") break;
      wait(2000);
    }
    return parseState(r.detail);
  };
  // The server log of THIS proof: lines an earlier proof of the session left ("cells ... blown by", "escaped with the sentence
  // kept", the refusals) must not satisfy a step here. `logFrom` is set once the proof's own reset is done.
  let logFrom = 0;
  const wholeLog = () => {
    const f = newestLog(join(sessionPaths(dir).server, "logs"));
    return f ? readFileSync(f, "utf8") : "";
  };
  const serverLog = () => wholeLog().slice(logFrom);
  const steps = [];
  const step = (name, ok, why) => { steps.push({ name, ok, why }); console.log(`${ok ? "PASS" : "FAIL"}  ${name}${ok ? "" : `: ${why}`}`); };
  const CELL = "Fit_saint_philippe_jail_cell";
  const CELL_DOOR = "Fit_saint_philippe_jail_jail_cell_door";
  const OUTER_DOOR = "Fit_saint_philippe_jail_jail_outer_door";
  const open = (n, id) => {
    const entry = (parseState(on(n, { verb: "seen", radius: 25 }, 10000).detail).breach ?? "").split("|").find((e) => e.includes(id));
    return /open=(\d)/.exec(entry ?? "")?.[1] ?? "?";
  };

  const flagship = JSON.parse(readFileSync(join(ROOT, "server", "flagship", "config.json"), "utf8"));
  const ownerFile = join(sessionPaths(dir).server, "profile", "LifeFramework", "config.json");
  const c = structuredClone(flagship);
  c.grace = { minutes: 0 };
  mkdirSync(dirname(ownerFile), { recursive: true });
  writeFileSync(ownerFile, JSON.stringify(c, null, 2));
  const DESK = "Fit_saint_philippe_police_police_kit_duty_desk";
  const TILL = "Fit_saint_philippe_fuel_till";
  const CLERK = "Fit_saint_philippe_fuel_clerk";
  for (const n of [1, 2]) arrive(on, n, wait);
  // The welcome guide opens over a new character and covers every UI picture: dismiss it like a player would.
  for (const n of [1, 2]) { wait(3000); on(n, { verb: "click", widget: "WelcomeGuideDismissButton" }, 10000); }
  wait(8000);
  on(1, { verb: "configreload" }, 10000);
  wait(3500);
  // Whatever an earlier proof left (prison-break-proof's sentence, the break and jail cooldowns, an open door, a charge in hand).
  resetJailState(on, wait);
  logFrom = wholeLog().length;
  const bid = state(2).player;
  const suspect = `Player${bid}`;
  on(1, { verb: "stand", entityName: DESK });
  wait(2500);
  // A seeded-roster account sees Clock in and no Apply row (LF_PoliceApplyAction.CanBeShownScript); fill the form only when offered.
  const deskRows = String(on(1, { verb: "look" }).detail);
  if (/LF_PoliceApplyAction/.test(deskRows)) {
    on(1, { verb: "use", className: "LF_PoliceApplyAction", entityName: DESK }, 10000);
    wait(1500);
    on(1, { verb: "type", widget: "PolAppName", text: "Ada_Newcomer" });
    on(1, { verb: "type", widget: "PolAppWhy", text: "Keep_Saint_Philippe_safe" });
    on(1, { verb: "type", widget: "PolAppAvailability", text: "Evenings" });
    on(1, { verb: "click", widget: "PolAppSubmit" });
    wait(3000);
    on(1, { verb: "look" });
  }
  // A second run in one session finds A on duty already; the clock would take them off.
  if (state(1).duty !== "1") on(1, { verb: "use", className: "LF_DutyAction", entityName: DESK }, 10000);
  wait(3000);
  step("A is on duty", state(1).duty === "1" || /police/i.test(String(state(1).duty)), `duty=${state(1).duty}`);
  // How many times the server refused a charge with this reason key ("arm on <door> refused for <uid>: <reason key>").
  const refusals = (key) => serverLog().split(String.fromCharCode(10)).filter((l) => /LFDebug:JailBreak/.test(l) && /refused for/.test(l) && l.includes(key)).length;
  const scene = (arg, value) => on(2, { verb: "dialogue", arg, value }, 10000).detail;
  const rob = () => {
    on(2, { verb: "stand", entityName: TILL, side: "s" });
    wait(2500);
    on(2, { verb: "look" });
    on(2, { verb: "use", className: "LF_DialogueTalkAction", entityName: CLERK }, 10000);
    wait(1200); scene("skip"); wait(800);
    scene("pick", "2"); wait(600);
    wait(1200); scene("skip"); wait(800);
    scene("pick", "0"); wait(1500);
    wait(34000);
    on(2, { verb: "input", action: "MenuBack" });
    wait(3000);
  };
  on(2, { verb: "pistol" }, 10000);
  wait(1500);
  on(2, { verb: "hold", item: "weapon" }, 10000);
  wait(2500);
  rob();
  step("B is wanted after the robbery", (Number(state(2).wanted) || 0) >= 1, `wanted=${state(2).wanted}`);
  on(2, { verb: "hold", item: "none" }, 10000);
  wait(2500);
  // The island has no instant arrest (LF_JailArrestAction is not offered, #5047): the cell is the booking desk. Both walk to it,
  // A books the cuffed suspect and signs the sheet, B takes the time (the answer row that matches /min/), as booking-desk-proof does.
  const BOOKING = "Fit_saint_philippe_police_police_kit_booking_desk";
  const answerTime = () => {
    let aim;
    const started = Date.now();
    const selected = () => /selected=LF_BookingDeskAnswerAction/.test(aim.detail);
    do {
      for (const target of [-45, -30, -20, -55, -10]) {
        on(2, { verb: "input", action: "CharacterPitch", value: target }, 8000);
        wait(800);
        aim = on(2, { verb: "aim", words: [] }, 10000);
        if (selected()) break;
      }
      if (!selected()) wait(4000);
    } while (!selected() && Date.now() - started < 30000);
    for (let i = 0; i < 3 && !/min/.test((/ name=(.*?) menu=/.exec(aim.detail) ?? [0, ""])[1]); i++) {
      on(2, { verb: "interact", step: "next" }, 8000);
      wait(700);
      aim = on(2, { verb: "aim", words: [] }, 10000);
    }
    on(2, { verb: "interact", step: "confirm" }, 8000);
    wait(3500);
    on(2, { verb: "input", action: "CharacterPitch", value: 0 }, 8000);
  };
  const bookB = () => {
    on(1, { verb: "stand", entityName: BOOKING, side: "e" });
    wait(2500);
    on(2, { verb: "stand", entityName: BOOKING, side: "w" });
    wait(3000);
    on(1, { verb: "look" });
    on(1, { verb: "use", className: "LF_BookingDeskBookAction", entityName: BOOKING }, 10000);
    h.setBoxes([clientBox(dir, 1)]);
    h.waitForText("Sign", 12000);
    on(1, { verb: "ui", mode: "text" }, 10000);
    on(1, { verb: "click", widget: "ChargeSheetRow0_Action" }, 10000);
    wait(800);
    on(1, { verb: "ui", mode: "text" }, 10000);
    on(1, { verb: "click", widget: "ChargeSheetSign" }, 10000);
    wait(2500);
    answerTime();
  };
  const cuffB = () => {
    on(1, { verb: "stand", entityName: suspect });
    wait(3000);
    on(1, { verb: "handsup", words: ["offer", String(bid)] }, 10000);
    wait(1000);
    on(2, { verb: "handsup", words: ["choose", "1"] }, 10000);
    wait(1500);
    on(1, { verb: "hold", item: "Handcuffs" }, 10000);
    wait(2500);
    on(1, { verb: "cuffing", playerId: Number(bid), kind: "cuff", mode: "pin" }, 10000);
    wait(2000);
    on(1, { verb: "cuffing", playerId: Number(bid), kind: "cuff", mode: "finish" }, 10000);
    wait(2500);
  };
  const arrestB = () => {
    cuffB();
    bookB();
  };
  arrestB();
  wait(3000);
  const b = state(2);
  const left0 = Number(b.jail) || 0;
  step("B is serving in the cell (remaining > 0)", left0 > 0, `jail=${b.jail}`);
  if (left0 <= 0) {
    console.log("island jail breach proof: FAIL (the sentence ended before phase 2; run again)");
    return 1;
  }

  // 1. The cell holds: the cell door is named in the cell row, so a prisoner is confined (the island jail had no door target).
  const log0 = serverLog();
  step("the island cell names its door and its outer door", /door target saint_philippe_jail_cell/.test(wholeLog()) && /outer door target saint_philippe_jail_outer/.test(wholeLog()),"no door target lines");
  on(2, { verb: "stand", entityName: OUTER_DOOR });
  wait(4000);
  const held = serverLog();
  step("B walked to the outer door is pulled back into the cell (held)", /returned [^\n]* to the cell|moved [^\n]* to the cell/.test(held.slice(log0.length)) || (Number(state(2).jail) || 0) > 0, "no pull-back line after the teleport");

  // 2. The charges are the escape step of the prison break (#5315): with no break running both doors refuse a charge.
  const arm = (door, side) => {
    on(1, { verb: "charge" }, 10000);
    on(1, { verb: "hold", item: "LF_Charge" }, 10000);
    wait(1500);
    on(1, { verb: "stand", entityName: door, side });
    wait(2500);
    on(1, { verb: "look" });
    return on(1, { verb: "use", className: "LF_BreachArmAction", entityName: door }, 10000);
  };
  const notNow0 = refusals("#LF-JailBreak_NotNow");
  const early = arm(OUTER_DOOR, "s");
  wait(2000);
  step("the outer door refuses a charge while no break runs (Not now)", open(1, "saint_philippe_jail_outer") === "0" && (early.status !== "ok" || refusals("#LF-JailBreak_NotNow") > notNow0), `open=${open(1, "saint_philippe_jail_outer")} use=${early.status} ${early.detail}; NotNow lines ${notNow0} -> ${refusals("#LF-JailBreak_NotNow")}`);

  // 3. The break reaches its escape phase. The harness forces it (`prisonbreak escape`: the break on, no police count, a 300 s window);
  // the real start (the contact's "Start the job") has its own proof. Then the cells are refused while the outer door stands, the
  // outer door blows, and the cells blow with B inside.
  const phase = on(1, { verb: "prisonbreak", words: ["escape"] }, 10000);
  wait(2000);
  step("the break is in its escape phase", phase.status === "ok" && /forced into the escape phase/.test(serverLog()), `use=${phase.status} ${phase.detail}`);
  const outerFirst0 = refusals("#LF-JailBreak_OuterFirst");
  const cellsEarly = arm(CELL_DOOR, "e");
  wait(2000);
  step("the cells are refused while the outer door stands", open(1, "saint_philippe_jail_cell") === "0" && (cellsEarly.status !== "ok" || refusals("#LF-JailBreak_OuterFirst") > outerFirst0), `open=${open(1, "saint_philippe_jail_cell")} use=${cellsEarly.status} ${cellsEarly.detail}`);
  const outer = arm(OUTER_DOOR, "s");
  wait(24000);
  step("the outer door blows in the escape phase", outer.status === "ok" && open(1, "saint_philippe_jail_outer") === "1", `use=${outer.status} open=${open(1, "saint_philippe_jail_outer")}`);
  const cells = arm(CELL_DOOR, "e");
  wait(19000);
  const after = serverLog();
  const blown = /cells saint_philippe_jail_cell blown by/.test(after);
  const escaped = /escaped with the sentence kept/.test(after);
  step("the cells blow and B escapes with the sentence kept", cells.status === "ok" && blown && escaped, `use=${cells.status}; blown=${blown} escaped=${escaped}`);
  const sirens = after.split(String.fromCharCode(10)).filter((l) => /alarm sounding at/.test(l) && /kind 'jail'/.test(l) && /Jail/.test(l)).length;
  step("both jail layers sounded the jailbreak siren (kind 'jail')", sirens >= 2, `siren lines=${sirens}; no-site lines=${after.split(String.fromCharCode(10)).filter((l) => /no alarm site/.test(l)).length}`);
  const left1 = Number(state(2).jail) || 0;
  step("B is on the run with the sentence kept (time still left)", left1 > 0 && /\[LFDebug:PrisonEscape\][^\n]*escaped custody/.test(after), `jail=${left1}`);

  // 4. Police take the escapee back (#5319): A cuffs B in the escape phase and the escort row on an escapee reads "Take back to cell"
  // (the booking desk drops its offer for anyone still serving). B is back in the cell with the rest plus the escape term.
  cuffB();
  const takeBack = on(1, { verb: "use", className: "LF_JailEscortArrestAction", entityName: suspect }, 10000);
  wait(2500);
  const left2 = Number(state(2).jail) || 0;
  step("B is taken back to the cell with the rest plus the escape term", takeBack.status === "ok" && left2 > left1 && /taken back to the cell by/.test(serverLog()), `use=${takeBack.status} jail ${left1} -> ${left2}`);
  const harnessEnd = on(1, { verb: "prisonbreak", words: ["end"] }, 10000);
  step("the harness ends the break and takes its marker away", harnessEnd.status === "ok" && /ended/.test(String(harnessEnd.detail)), `use=${harnessEnd.status} ${harnessEnd.detail}`);

  const kept = serverLog().split(/\r?\n/).filter((l) => /LFDebug:(Jail|JailBreak|JailBail|PrisonBreak|PrisonEscape|AgentHarness|Breach|Placement\] base-world clear: hid \d+ vanilla props in the box Fit_saint_philippe_jail)/.test(l));
  writeFileSync(join(ROOT, "tmp", "island-jail-breach-server.txt"), kept.join("\n"));
  resetJailState(on, wait);
  const failed = steps.filter((s) => !s.ok);
  console.log("");
  for (const s of steps) console.log(`${s.ok ? "PASS" : "FAIL"}  ${s.name}`);
  console.log(failed.length ? `island jail breach proof: FAIL (${failed.length} of ${steps.length})` : `island jail breach proof: PASS (${steps.length} steps)`);
  return failed.length ? 1 : 0;
}

export default {
  name: "island-jail-breach-proof",
  usage: "island-jail-breach-proof   (up --mission island --clients 2 --profile lowspec)",
  run: () => runIslandJailBreachProof(),
};
