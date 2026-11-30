import { spawnSync } from "node:child_process";
import { readFileSync } from "node:fs";
import { join } from "node:path";
import { ROOT, arrive, clientBox, newestLog, parseState, readSession, sessionDir, sessionPaths } from "../session.mjs";
import bookingDesk from "./booking-desk-proof.mjs";

// A prisoner who rejoins sees the HUD jail clock at once, right to within seconds of the sentence (#5349, on the
// fix of #5235 / PR #5345). A rejoin takes back the logout body; the replicated jail seconds arrive unchanged, so no
// callback runs and the clock used to wait for the next 15 s server write. Two clients, one session:
//   node agent-box/session.mjs up --mission island --clients 2 --profile full --wait
//   node agent-box/session.mjs jail-clock-rejoin
//   node agent-box/session.mjs down
// 1. `booking-desk-proof` (the cell path through a `bookcharge robbery` sheet) leaves client 2 serving a sentence.
// 2. `session rejoin 2` closes client 2's game, waits for the server to let go, and starts it again.
// 3. The moment client 2 answers `state` with `jail=<seconds>` (the server's own remaining time), `seen` is read until
//    it shows `jailclock=shown@m:ss`. That must come within 2 s, and the shown time must agree with `jail=`.
// 4. The server log must hold the rejoin line (`took back their logout body`, or for a serving prisoner `logout body of <uid> despawned (rejoined to jail)`) and `jail clock written on take <uid>`.
// The proof records both values (`jail=` and the clock) whichever way it ends.
const SHOWN_WITHIN_MS = 2000;
// The HUD counts down locally from the write; `state` rounds the server's remaining time. A few seconds apart is right.
const VALUE_SLACK_SECONDS = 8;
// What the server logs when the rejoining account takes a body: a plain rejoin takes the logout body back; a serving
// prisoner's logout body is despawned and the player is put back in the cell (LF_SpawnLogic, LF_LogoutBody).
const TAKE_RE = /took back their logout body|despawned \(rejoined to jail\)/;

// "shown@4:05" -> 245; "none" or nothing -> -1.
export function clockSeconds(token) {
  const m = /^shown@(\d+):(\d{2})$/.exec(String(token ?? ""));
  return m ? Number(m[1]) * 60 + Number(m[2]) : -1;
}

// Pure judge over what the run observed. `obs`: { jailBefore, jailAfter, clockToken, shownAfterMs, log, uid }.
export function judgeJailClockRejoin(obs) {
  const fails = [];
  const clock = clockSeconds(obs.clockToken);
  if (!(obs.jailBefore > 0)) fails.push(`client 2 was not serving before the rejoin (jail=${obs.jailBefore})`);
  if (!(obs.jailAfter > 0)) fails.push(`client 2 reports no sentence after the rejoin (jail=${obs.jailAfter}): the body was not taken back serving`);
  if (clock < 0) fails.push(`the HUD jail clock is not shown after the rejoin (jailclock=${obs.clockToken})`);
  else if (obs.shownAfterMs > SHOWN_WITHIN_MS) fails.push(`the HUD jail clock came ${obs.shownAfterMs} ms after the server's jail= (limit ${SHOWN_WITHIN_MS} ms)`);
  if (clock >= 0 && obs.jailAfter > 0 && Math.abs(clock - obs.jailAfter) > VALUE_SLACK_SECONDS) {
    fails.push(`the HUD clock reads ${clock} s but the server's jail= is ${obs.jailAfter} s (more than ${VALUE_SLACK_SECONDS} s apart)`);
  }
  if (!TAKE_RE.test(obs.log)) fails.push("no rejoin line (`took back their logout body` or `despawned (rejoined to jail)`): the rejoin did not take a body");
  const written = new RegExp(`jail clock written on take ${String(obs.uid).replace(/[.*+?^${}()|[\]\\]/g, "\\$&")}`);
  if (!written.test(obs.log)) fails.push(`no \`jail clock written on take ${obs.uid}\` line in the server log`);
  return fails;
}

export function selftestJailClockRejoin() {
  const f = [];
  const uid = "00bbbddd-5e55-0000-0000-000000000003";
  const log = `[LFDebug:LogoutBody] logout body of ${uid} despawned (rejoined to jail)\n[LFDebug:Jail] jail clock written on take ${uid} seconds=120\n`;
  const good = { jailBefore: 140, jailAfter: 120, clockToken: "shown@2:01", shownAfterMs: 900, log, uid };
  const ok = judgeJailClockRejoin(good);
  if (ok.length) f.push(`a good rejoin failed: ${ok.join("; ")}`);
  // red-proof 2026-11-30: each check below fails the judge when its condition is broken (a build without #5345 shows
  // no clock until the next step write, the "not shown" case).
  if (!judgeJailClockRejoin({ ...good, clockToken: "none" }).some((x) => x.includes("not shown"))) f.push("a missing HUD clock passed");
  if (!judgeJailClockRejoin({ ...good, shownAfterMs: 9000 }).some((x) => x.includes("ms after"))) f.push("a late HUD clock passed");
  if (!judgeJailClockRejoin({ ...good, clockToken: "shown@4:00" }).some((x) => x.includes("apart"))) f.push("a stale HUD value passed");
  if (!judgeJailClockRejoin({ ...good, log: "x took back their logout body\n" }).some((x) => x.includes("jail clock written on take"))) f.push("a log without the write line passed");
  if (!judgeJailClockRejoin({ ...good, jailAfter: 0 }).some((x) => x.includes("no sentence"))) f.push("a rejoin with no sentence passed");
  return f;
}

async function runJailClockRejoin(ctx) {
  if (ctx?.args?.includes("--selftest")) {
    const f = selftestJailClockRejoin();
    for (const x of f) console.log(`  ${x}`);
    console.log(f.length ? "jail-clock-rejoin selftest: FAIL" : "jail-clock-rejoin selftest: OK");
    return f.length ? 1 : 0;
  }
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
  const cli = (...args) => spawnSync(process.execPath, [join(ROOT, "tools", "cli.mjs"), "session", ...args], { encoding: "utf8", windowsHide: true, env: { ...process.env, LF_SESSION_ROUTED: "1" }, timeout: 420000 });

  // 1. The cell: the booking desk proof, with the robbery sheet (no fuel-till dialogue), leaves client 2 serving.
  const booked = await bookingDesk.run({ args: ["--cell-crime", "robbery", "--name", "jail_clock_rejoin"] });
  if (booked !== 0) {
    console.log("FAIL  the booking desk proof did not leave client 2 in the cell; nothing to rejoin");
    console.log("jail-clock-rejoin proof: FAIL");
    return 1;
  }
  const before = parseState(on(2, { verb: "state" }, 10000).detail);
  const jailBefore = Number(before.jail) || 0;
  const countTakes = (text) => text.split("\n").filter((l) => TAKE_RE.test(l)).length;
  const takenBefore = countTakes(serverLog());
  const writtenBefore = (serverLog().match(/jail clock written on take/g) ?? []).length;

  // 2. Close client 2, let the server release the slot, start it again.
  const re = cli("rejoin", "2");
  process.stdout.write(re.stdout ?? "");
  const fails = [];
  if (re.status !== 0) fails.push(`session rejoin 2 exited ${re.status}`);
  arrive(on, 2, wait);
  const uid = readSession(dir)?.clients?.find((c) => c.n === 2)?.identity?.uid ?? "unknown-uid";

  // 3. The first state that carries the sentence, then how long `seen` takes to show the clock.
  let jailAfter = 0;
  let tState = 0;
  for (let i = 0; i < 40 && !(jailAfter > 0); i++) {
    const r = on(2, { verb: "state" }, 10000);
    if (r.status === "ok") {
      jailAfter = Number(parseState(r.detail).jail) || 0;
      if (jailAfter > 0) tState = Date.now();
    }
    if (!(jailAfter > 0)) wait(400);
  }
  let clockToken = "none";
  let shownAt = 0;
  for (let i = 0; i < 30 && tState; i++) {
    const r = on(2, { verb: "seen" }, 10000);
    clockToken = /jailclock=(\S+)/.exec(String(r.detail))?.[1] ?? "none";
    if (clockSeconds(clockToken) >= 0) { shownAt = Date.now(); break; }
    if (Date.now() - tState > 6000) break;
    wait(250);
  }
  const shownAfterMs = shownAt && tState ? shownAt - tState : 99999;
  on(2, { verb: "capture", mode: "ui", name: "jail_clock_after_rejoin" }, 25000);
  wait(1000);

  const log = serverLog();
  // Only lines after the rejoin count: the take line of an earlier spawn must not satisfy the proof.
  const takenNow = countTakes(log);
  const writtenNow = (log.match(/jail clock written on take/g) ?? []).length;
  const events = log.split("\n").filter((l) => TAKE_RE.test(l) || /jail clock written on take/.test(l));
  const tail = events.slice(-6).join("\n");
  // The judge reads only the lines this rejoin added.
  const added = takenNow - takenBefore + writtenNow - writtenBefore;
  const newLines = added > 0 ? events.slice(-added).join("\n") : "";

  const verdict = judgeJailClockRejoin({ jailBefore, jailAfter, clockToken, shownAfterMs, log: newLines, uid });
  console.log("");
  console.log(`server jail= before the rejoin: ${jailBefore} s`);
  console.log(`server jail= after the rejoin:  ${jailAfter} s`);
  console.log(`HUD jailclock= after the rejoin: ${clockToken} (${clockSeconds(clockToken)} s), ${shownAfterMs} ms after the first jail= answer`);
  console.log(`server log new lines: took-back +${takenNow - takenBefore}, clock-written +${writtenNow - writtenBefore}`);
  if (tail) console.log(tail);
  for (const x of [...fails, ...verdict]) console.log(`FAIL  ${x}`);
  const bad = fails.length + verdict.length;
  console.log(bad ? "jail-clock-rejoin proof: FAIL" : "jail-clock-rejoin proof: PASS (the HUD clock was shown within 2 s of the server's jail=, and the server wrote it on take)");
  return bad ? 1 : 0;
}

export default {
  name: "jail-clock-rejoin",
  usage: "jail-clock-rejoin [--selftest]   (up --mission island --clients 2 --profile full --wait)",
  run: (ctx) => runJailClockRejoin(ctx),
};
