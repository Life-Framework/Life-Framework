import { mkdirSync, readFileSync, writeFileSync } from "node:fs";
import { dirname, join } from "node:path";
import { ROOT, arrive, clientBox, newestLog, parseState, resetJailState, sessionDir, sessionPaths } from "../session.mjs";

// BB-14 (#5329): the whole prison break on the island with two clients, start to cooldown.
//   tools\cli session up --mission island --clients 2 --profile lowspec --wait
//   node agent-box/session.mjs prison-break-proof
//   tools\cli session down
// Client 1 is jailed for 10 minutes (`prisonbreak jail`), client 2 joins the same organisation (`prisonbreak crew`). The phases:
//   1. client 1 uses the cell wall phone ("Call my crew"): client 2 is paged.
//   2. client 2 asks Pascal to "Start the job" with the configured police count (2, nobody on duty): refused (too-few-officers).
//   3. the session lowers the count (`prisonbreak tune officers=0`, logged); the same row starts the prep.
//   4. the prep notices (tip-off and help-is-coming); the escape phase starts, the escape notice (siren and dispatch call) follows.
//   5. client 2 (free) blows the outer door, then the cells (a prisoner cannot arm from inside); client 1 is freed and walks out.
//   6. the extraction point is picked; client 1 stands at it; the driver comes after the shortened lead time (`tune lead=`);
//      the "Escape" hold gives the outcome `escaped`.
//   7. the extraction and outcome phases run out: the summary notice, the finish and the island cooldown.
// The phase lengths are shortened for the session only (`prisonbreak tune`); every step prints PASS or FAIL and the server log
// must hold no `SCRIPT (E)` or `VME:`.
async function runPrisonBreakProof() {
  const h = await import("../harness.mjs");
  const dir = sessionDir();
  const on = (n, spec, timeout) => {
    h.setBoxes([clientBox(dir, n)]);
    const r = h.sendCommand(spec, timeout);
    console.log(`client ${n}: ${r.line.replace(/^\d+ /, "")} -> ${r.status} ${String(r.detail).slice(0, 300)}`);
    return r;
  };
  const wait = (ms) => Atomics.wait(new Int32Array(new SharedArrayBuffer(4)), 0, 0, ms);
  // The server log of THIS proof: a proof run earlier in the session (island-jail-breach-proof blows the same two doors) left
  // lines such as "cells ... blown by ...: 1 prisoner(s) escaped" that would satisfy a wait here at once. `logFrom` is set once
  // the proof's own reset is done; every read after it starts there.
  let logFrom = 0;
  const wholeLog = () => {
    const f = newestLog(join(sessionPaths(dir).server, "logs"));
    return f ? readFileSync(f, "utf8") : "";
  };
  const serverLog = () => wholeLog().slice(logFrom);
  const lines = (re) => serverLog().split(/\r?\n/).filter((l) => re.test(l));
  // Poll the server log for a line, up to `seconds`; the phases run on real clocks.
  const waitLog = (re, seconds) => {
    for (let i = 0; i < seconds; i += 2) {
      if (lines(re).length) return true;
      wait(2000);
    }
    return lines(re).length > 0;
  };
  const steps = [];
  const step = (name, ok, why) => { steps.push({ name, ok, why }); console.log(`${ok ? "PASS" : "FAIL"}  ${name}${ok ? "" : `: ${why}`}`); };
  const PBK = (rest) => new RegExp(`LFDebug:PrisonBreak\\] ${rest}`);
  const PHONE = "Fit_saint_philippe_jail_jail_cell_phone";
  const PASCAL = "Fit_saint_philippe_bar_bar_pascal";
  const CELL_DOOR = "Fit_saint_philippe_jail_jail_cell_door";
  const OUTER_DOOR = "Fit_saint_philippe_jail_jail_outer_door";
  const CREW = "Cellar_Crew_Break";

  // The grace period off, as the island proofs do, so a new character is not held back.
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
  const tune = (key) => on(2, { verb: "prisonbreak", words: ["tune", key] }, 10000);
  // Real timings stay except the ones a proof cannot wait for: the prep, the escape window, the extraction phase and the driver's lead.
  // Whatever an earlier proof left (island-jail-breach-proof's recaptured prisoner, the break and jail cooldowns, an open door).
  resetJailState(on, wait);
  logFrom = wholeLog().length;

  // Setup: the organisation, the sentence.
  const founded = on(1, { verb: "prisonbreak", words: ["crew", CREW] }, 10000);
  const joined = on(2, { verb: "prisonbreak", words: ["crew", CREW] }, 10000);
  step("client 1 founds the organisation and client 2 joins it", founded.status === "ok" && joined.status === "ok", `${founded.detail} / ${joined.detail}`);
  const jail = on(1, { verb: "prisonbreak", words: ["jail", "600"] }, 10000);
  wait(3000);
  step("client 1 serves 10 minutes in the cell", jail.status === "ok" && Number(parseState(on(1, { verb: "state" }, 10000).detail).jail) > 500, `${jail.status} ${jail.detail}`);

  // 1. "Call my crew" at the cell wall phone.
  on(1, { verb: "stand", entityName: PHONE });
  wait(2500);
  on(1, { verb: "look" });
  on(1, { verb: "use", className: "LF_JailCallCrewAction", entityName: PHONE }, 10000);
  wait(2500);
  step("the cell phone pages client 2", lines(/LFDebug:Jail\] call my crew from [^\n]*: 1 member\(s\) paged/).length > 0, "no 'member(s) paged' line");

  // 2. Pascal, with the configured police count (2) and nobody on duty: the real refusal.
  const startRow = () => {
    on(2, { verb: "stand", entityName: PASCAL });
    wait(2500);
    on(2, { verb: "look" });
    let aim;
    for (let i = 0; i < 4; i++) {
      for (const target of [0, -10, 10, -20]) {
        on(2, { verb: "input", action: "CharacterPitch", value: target }, 8000);
        wait(600);
        aim = on(2, { verb: "aim", words: [] }, 10000);
        if (/selected=LF_PrisonBreakContactAction/.test(aim.detail)) break;
      }
      if (/ name=Start/i.test(aim.detail) || /Start the job/i.test(aim.detail)) break;
      on(2, { verb: "interact", step: "next" }, 8000);
      wait(700);
      aim = on(2, { verb: "aim", words: [] }, 10000);
      if (/Start the job/i.test(aim.detail)) break;
    }
    on(2, { verb: "interact", step: "confirm" }, 8000);
    wait(2500);
    on(2, { verb: "input", action: "CharacterPitch", value: 0 }, 8000);
  };
  startRow();
  step("Pascal refuses with the configured police count (too-few-officers)", lines(PBK("break for \\S+ refused: too-few-officers")).length > 0, "no too-few-officers refusal in the log");
  step("no break runs after the refusal", lines(PBK("break started by")).length === 0, "a break started");

  // 3. The session lowers the count and shortens the phases (logged), then Pascal starts the job.
  const tuned = [tune("officers=0"), tune("prep=10"), tune("window=240"), tune("extraction=90"), tune("lead=20")];
  step("the session lowers the police count and shortens the phases (logged)", tuned.every((r) => r.status === "ok") && lines(/LFDebug:AgentHarness\] prisonbreak tune: officers set to 0/).length > 0, tuned.map((r) => r.detail).join(" / "));
  startRow();
  const started = waitLog(PBK("break started by"), 6);
  step("Pascal starts the job: the prep begins with client 1 as the prisoner", started && lines(PBK("prep started by")).length > 0 && lines(PBK("break started by [^\\n]*1 member\\(s\\) inside")).length > 0, "no 'break started by ... 1 member(s) inside' line");

  // 4. The prep notices, then the escape phase and its notice.
  step("the prep notices go out (tip-off and help-is-coming)", waitLog(PBK("prep notices: tip-off to \\d+ officer\\(s\\) naming [^\\n]*, help-is-coming to 1 prisoner\\(s\\)"), 8), "no prep notices line");
  step("the break moves to its escape phase", waitLog(PBK("phase 1 -> 2"), 30), "no phase 1 -> 2 line");
  step("the escape notice goes out (jail siren and dispatch call)", waitLog(PBK("escape notice: jail siren and dispatch call #"), 8), "no escape notice line");
  const picked = lines(PBK("extraction point (\\S+) of \\d+ picked"));
  step("one extraction point is picked", picked.length > 0, "no pick line");

  // 5. The two charges, armed by client 2 from outside (the jail refuses a prisoner, #LF-JailBreak_FromInside): the outer
  //    door first, then the cells. The helper is island-jail-breach-proof's arm, run by the free client.
  const arm = (door, side) => {
    on(2, { verb: "charge" }, 10000);
    on(2, { verb: "hold", item: "LF_Charge" }, 10000);
    wait(1500);
    on(2, { verb: "stand", entityName: door, side });
    wait(2500);
    on(2, { verb: "look" });
    return on(2, { verb: "use", className: "LF_BreachArmAction", entityName: door }, 10000);
  };
  const outer = arm(OUTER_DOOR, "s");
  wait(24000);
  const cells = arm(CELL_DOOR, "e");
  step("both charges are armed", outer.status === "ok" && cells.status === "ok" && waitLog(/LFDebug:JailBreak\] outer door saint_philippe_jail_outer blown by/, 5), `${outer.detail} / ${cells.detail}`);
  // The two-layer cells put whoever stands inside on the escaped list ("N prisoner(s) escaped"); a one-door jail logs the walk-out.
  const freed = waitLog(/cells saint_philippe_jail_cell blown by [^\n]*: [1-9]\d* prisoner\(s\) escaped/, 40) || waitLog(/LFDebug:PrisonBreak\] [^\n]*walked out in the break window[^\n]*status escaped/, 20);
  on(2, { verb: "hold", item: "none" }, 10000);
  const out = on(1, { verb: "stand", entityName: OUTER_DOOR, side: "s" });
  wait(3000);
  step("the cells open and client 1 walks out (status escaped)", freed && out.status === "ok", `freed=${freed} stand=${out.status} ${out.detail}`);

  // 6. Client 1 goes to the picked point; the driver is there after the shortened lead; the Escape hold.
  const label = (/extraction point (\S+) of \d+ picked/.exec(picked.at(-1) ?? "") ?? [0, ""])[1];
  const marker = `Fit_prison_break_${label.replace(/-/g, "_")}_extract_marker`;
  on(1, { verb: "stand", entityName: marker });
  wait(2500);
  step("the driver is at the extraction point after the shortened lead", waitLog(PBK("the driver is at extraction point"), 40), "no driver line");
  on(1, { verb: "look" });
  on(1, { verb: "use", className: "LF_PrisonBreakEscapeAction", entityName: marker }, 10000);
  step("the Escape hold gives the outcome escaped", waitLog(PBK("\\S+ got away at extraction point [^\\n]*: outcome escaped"), 10), "no 'got away ... outcome escaped' line");

  // 7. The extraction and outcome phases run out: the summary notice, the finish, the cooldown.
  step("the summary notice goes to everyone", waitLog(PBK("summary notice to everyone: 1 got away / 0 back inside"), 330), "no summary notice line");
  step("the break finishes and the island cooldown starts", waitLog(PBK("break by [^\\n]* finished \\(over\\); the island cooldown starts"), 60), "no finish line");
  // The rules ask for a member inside before the cooldown: client 1 got away (sentence cleared), so it serves again first.
  on(1, { verb: "prisonbreak", words: ["jail", "600"] }, 10000);
  wait(2000);
  startRow();
  step("Pascal now answers with the cooldown", lines(PBK("break for \\S+ refused: cooldown")).length > 0, "no cooldown refusal");

  const log = serverLog();
  step("the server log holds no SCRIPT (E) and no VME:", !/SCRIPT \(E\)/.test(log) && !/VME:/.test(log), "the log has a script error or a VME");
  // Client 1 is serving again for the cooldown check: end it and the break so the next proof starts clean.
  resetJailState(on, wait);
  const kept = log.split(/\r?\n/).filter((l) => /LFDebug:(PrisonBreak|PrisonEscape|Jail|JailBreak|AgentHarness)\]|SCRIPT \(E\)|VME:/.test(l));
  mkdirSync(join(ROOT, "tmp"), { recursive: true });
  writeFileSync(join(ROOT, "tmp", "prison-break-server.txt"), kept.join("\n"));
  const failed = steps.filter((s) => !s.ok);
  console.log("");
  for (const s of steps) console.log(`${s.ok ? "PASS" : "FAIL"}  ${s.name}`);
  console.log(failed.length ? `prison break proof: FAIL (${failed.length} of ${steps.length})` : `prison break proof: PASS (${steps.length} steps)`);
  return failed.length ? 1 : 0;
}

export default {
  name: "prison-break-proof",
  usage: "prison-break-proof   (up --mission island --clients 2 --profile lowspec)",
  run: () => runPrisonBreakProof(),
};
