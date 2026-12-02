import { allServerLogs } from "./_island-kit.mjs";
import { arrive, clientBox, parseState, sessionDir } from "../session.mjs";
import { armAndDraw } from "./fuel-robbery-proof.mjs";

// CN-5 (#5223, chapter 1 of the 0.4.0 plan): the crew till robbery on the real island, two clients on a dedicated
// server, run on `up --mission island --clients 2 --profile full`:
//   node agent-box/session.mjs crew-rob-island [--name <shot prefix>]
// Both stand at the crew till of the Saint-Philippe fuel station (Fit_saint_philippe_fuel_crew_till, CN-4), armed,
// with no officer on duty (D5: the job needs none). Client 1 starts the job (both are wanted), client 2 stands
// lookout and cannot hold, client 1 holds until the take reaches the pack's cap (LF_CrewRob_Everon1989.conf) and
// takes: each is paid half, once. The alarm reaches dispatch as ONE record that names 2 suspects and 0 officers.
// A second start inside the till's 45 minutes is refused with the cooldown line. Every verdict reads the server log
// (`[LFDebug:CrewRob]`, `[LFDebug:Dispatch]`, `[LFDebug:Crime]` lines) or the harness state, never a client guess.
// Prints one `SUMMARY crew-rob-island ok|fail ...` line, then exits 0 on ok.
export const TILL = "Fit_saint_philippe_fuel_crew_till";
// LF_CrewRob_Everon1989.conf: m_iTakePerSecond 6, m_iTakeCap 1800, m_iMinCrew 2. Holding until the cap takes 300 s.
export const TAKE_PER_SECOND = 6;
export const TAKE_CAP = 1800;
export const CREW = 2;
// LF_RateLimit CRIME lets two presses in ten seconds; every press waits this long after the last.
const PRESS_GAP_MS = 6000;
const DISPATCH_FEATURE = "Dispatch";
const CREW_FEATURE = "CrewRob";

// Pure: what a crew job wrote into a server log slice. Each field is null or empty when its line is missing.
export function readCrewLog(log) {
  const text = String(log ?? "");
  const begins = [...text.matchAll(/\[LFDebug:CrewRob\][^\n]*crew job begins at [^:\n]*: (\d+) in the crew/g)].map((m) => Number(m[1]));
  const ends = [...text.matchAll(/\[LFDebug:CrewRob\][^\n]*crew job ends: take (\d+), paid (\d+) among (\d+) present of (\d+)/g)]
    .map((m) => ({ take: Number(m[1]), paid: Number(m[2]), present: Number(m[3]), crew: Number(m[4]) }));
  const named = [...text.matchAll(/\[LFDebug:CrewRob\][^\n]*dispatch call #(\d+) names the crew: (\d+) suspects/g)].map((m) => ({ seq: Number(m[1]), suspects: Number(m[2]) }));
  const dispatch = [...text.matchAll(new RegExp(String.raw`\[LFDebug:${DISPATCH_FEATURE}\][^\n]*dispatch #(\d+) (.*?) at '([^']*)': officers=(\d+)`, "g"))]
    .map((m) => ({ seq: Number(m[1]), summary: m[2], place: m[3], officers: Number(m[4]) }));
  const shares = [...text.matchAll(/robbery \+(\d+) (marked notes|cash) to player/g)].map((m) => ({ amount: Number(m[1]), kind: m[2] }));
  const refusals = [...text.matchAll(/\[LFDebug:CrewRob\][^\n]*crew robbery refused: ([^\n]*)/g)].map((m) => m[1].trim());
  const cooldown = [...text.matchAll(/robbery refused: cooldown/g)].length;
  return { begins, ends, named, dispatch, shares, refusals, cooldown };
}

// Pure: the verdicts a crew log must satisfy, as { ok, what, got } rows (the proof prints them, the selftest feeds them).
export function judgeCrewLog(parsed, { take = TAKE_CAP, crew = CREW } = {}) {
  const rows = [];
  const check = (ok, what, got) => rows.push({ ok: Boolean(ok), what, got });
  const split = Math.floor(take / crew);
  check(parsed.begins.length === 1 && parsed.begins[0] === crew, `one crew job begins with ${crew} in the crew`, JSON.stringify(parsed.begins));
  const end = parsed.ends[parsed.ends.length - 1];
  check(parsed.ends.length === 1, "one crew job pays out", String(parsed.ends.length));
  check(end && end.take === take && end.paid === take && end.present === crew && end.crew === crew, `the job ends with take ${take}, paid ${take} among ${crew} present of ${crew}`, end ? `take ${end.take} paid ${end.paid} ${end.present}/${end.crew}` : "no payout line");
  check(parsed.shares.length === crew && parsed.shares.every((s) => s.amount === split), `${crew} shares of ${split} each`, parsed.shares.map((s) => `${s.amount} ${s.kind}`).join(", "));
  const call = parsed.named[0];
  check(parsed.named.length === 1 && call.suspects === crew, `one dispatch call names the crew: ${crew} suspects`, JSON.stringify(parsed.named));
  const record = call ? parsed.dispatch.find((d) => d.seq === call.seq) : null;
  check(record && record.officers === 0, "the dispatch record carries the same sequence and 0 officers on duty", record ? `#${record.seq} officers=${record.officers} summary=${record.summary}` : "no [LFDebug:Dispatch] record for the named call");
  check(record && /suspects/i.test(record.summary) && new RegExp(`\\b${crew}\\b|Suspects${crew}`, "i").test(record.summary), `the record's summary is the ${crew}-suspect line`, record ? record.summary : "none");
  check(parsed.cooldown >= 1, "a second start is refused with the cooldown line (robbery refused: cooldown)", `${parsed.cooldown} cooldown lines; crew refusals: ${parsed.refusals.join(" | ") || "none"}`);
  return rows;
}

export function selftest() {
  const f = [];
  const good = [
    "[LFDebug:Dispatch] dispatch #3 #LF-CrewRob_Suspects2 at 'Saint-Philippe fuel': officers=0 alarm=loud radioed=0 clothing='' vehicle=''",
    "[LFDebug:CrewRob] dispatch call #3 names the crew: 2 suspects",
    "[LFDebug:CrewRob] crew job begins at <4617.7, 18.9, 10656>: 2 in the crew, holder uid abc",
    "[LFDebug:Crime] robbery +900 cash to player abc",
    "[LFDebug:Crime] robbery +900 cash to player def",
    "[LFDebug:CrewRob] crew job ends: take 1800, paid 1800 among 2 present of 2",
    "[LFDebug:Crime] robbery refused: cooldown",
  ].join("\n");
  const rows = judgeCrewLog(readCrewLog(good));
  for (const r of rows) if (!r.ok) f.push(`a good log fails: ${r.what} (${r.got})`);
  const fewer = judgeCrewLog(readCrewLog(good.replace("paid 1800", "paid 900")));
  if (!fewer.some((r) => !r.ok)) f.push("a half payout passes");
  const noCool = judgeCrewLog(readCrewLog(good.replace("robbery refused: cooldown", "")));
  if (noCool.every((r) => r.ok)) f.push("a missing cooldown refusal passes");
  const police = judgeCrewLog(readCrewLog(good.replace("officers=0", "officers=1")));
  if (police.every((r) => r.ok)) f.push("a dispatch record with an officer on duty passes");
  const twice = judgeCrewLog(readCrewLog(`${good}\n[LFDebug:CrewRob] crew job ends: take 1800, paid 1800 among 2 present of 2`));
  if (twice.every((r) => r.ok)) f.push("a second payout passes");
  return f;
}

async function runCrewRobIsland() {
  if (process.argv.includes("--selftest")) {
    const f = selftest();
    for (const x of f) console.log(`FAIL  ${x}`);
    console.log(`SUMMARY crew-rob-island selftest ${f.length ? "fail" : "ok"}`);
    return f.length ? 1 : 0;
  }
  const h = await import("../harness.mjs");
  const dir = sessionDir();
  const at = process.argv.indexOf("--name");
  const prefix = at >= 0 && process.argv[at + 1] ? process.argv[at + 1] : "crew_rob_island";
  const on = (n, spec, timeout) => {
    h.setBoxes([clientBox(dir, n)]);
    const r = h.sendCommand(spec, timeout);
    console.log(`client ${n}: ${r.line.replace(/^\d+ /, "")} -> ${r.status} ${String(r.detail ?? "").slice(0, 240)}`);
    return r;
  };
  const wait = (ms) => Atomics.wait(new Int32Array(new SharedArrayBuffer(4)), 0, 0, ms);
  const state = (n) => {
    let r = on(n, { verb: "state" }, 10000);
    for (let i = 0; i < 4 && r.status !== "ok"; i++) {
      wait(3000);
      r = on(n, { verb: "state" }, 10000);
    }
    return parseState(r.detail);
  };
  const press = (n, className) => {
    const r = on(n, { verb: "use", className, entityName: TILL }, 10000);
    wait(PRESS_GAP_MS);
    return r;
  };
  const shot = (n, name) => on(n, { verb: "capture", mode: "ui", name: `${prefix}_${name}` }, 30000);
  const logStart = allServerLogs(dir).length; // a rerun on the same session reads only its own lines
  const fails = [];
  const expect = (cond, what) => { if (!cond) fails.push(what); };

  for (const n of [1, 2]) arrive(on, n, wait);
  for (const n of [1, 2]) {
    wait(1500);
    if (/WelcomeGuideDismissButton/.test(String(on(n, { verb: "ui" }, 10000).detail))) on(n, { verb: "click", widget: "WelcomeGuideDismissButton" }, 10000);
    on(n, { verb: "guide", words: ["close"] }, 10000);
  }
  wait(8000);
  for (const n of [1, 2]) on(n, { verb: "resetcrime" }, 10000);
  // The holder at the counter's west side, the lookout on its south side (inside the crew's 15 m join radius).
  on(1, { verb: "stand", entityName: TILL, side: "w" }, 15000);
  on(2, { verb: "stand", entityName: TILL, side: "s" }, 15000);
  wait(3000);
  // The harness `pistol` answered no_session to client 1 once, right after the move to the till: retry until it adds one.
  for (const n of [1, 2]) {
    for (let i = 0; i < 4; i++) {
      const give = armAndDraw(on, n, wait);
      if (give.status === "ok" && /pistol added=(1|true)/.test(String(give.detail))) break;
      wait(4000);
    }
  }

  const before = { 1: state(1), 2: state(2) };
  expect(Number(before[1].wanted) === 0 && Number(before[2].wanted) === 0, "nobody is wanted before the job");
  shot(1, "0_holder_at_till");
  press(1, "LF_CrewRobStartAction");
  const wanted = { 1: state(1), 2: state(2) };
  expect(Number(wanted[1].wanted) > 0, `the holder is wanted after the start (got ${wanted[1].wanted})`);
  expect(Number(wanted[2].wanted) > 0, `the lookout is wanted after the start (got ${wanted[2].wanted})`);
  shot(2, "1_lookout_wanted");

  // The lookout cannot hold; the holder holds until the take reaches the cap, then takes.
  press(2, "LF_CrewRobHoldAction");
  press(1, "LF_CrewRobHoldAction");
  const seconds = Math.ceil(TAKE_CAP / TAKE_PER_SECOND) + 10;
  wait(Math.max(0, seconds * 1000 - 2 * PRESS_GAP_MS));
  shot(1, "2_take_at_cap");
  const cashBefore = { 1: Number(state(1).cash), 2: Number(state(2).cash) };
  press(1, "LF_CrewRobTakeAction");
  const cashAfter = { 1: Number(state(1).cash), 2: Number(state(2).cash) };
  shot(2, "3_paid");

  const afterTake = readCrewLog(allServerLogs(dir).slice(logStart));
  const paidKind = afterTake.shares[0]?.kind ?? "";
  if (paidKind === "cash") {
    const split = Math.floor(TAKE_CAP / CREW);
    expect(cashAfter[1] - cashBefore[1] === split, `client 1 cash up by the split ${split} (${cashBefore[1]} -> ${cashAfter[1]})`);
    expect(cashAfter[2] - cashBefore[2] === split, `client 2 cash up by the split ${split} (${cashBefore[2]} -> ${cashAfter[2]})`);
  } else {
    console.log(`note: the take was paid as ${paidKind || "no notes"}; cash is not read, the shares come from the server log`);
  }

  // A second take pays nothing more, and a second start inside the 45 minutes is refused with the cooldown line.
  press(1, "LF_CrewRobTakeAction");
  press(1, "LF_CrewRobStartAction");
  press(2, "LF_CrewRobStartAction");
  const parsed = readCrewLog(allServerLogs(dir).slice(logStart));
  for (const r of judgeCrewLog(parsed)) {
    console.log(`${r.ok ? "PASS" : "FAIL"}  ${r.what}: ${r.got}`);
    if (!r.ok) fails.push(`${r.what} (got ${r.got})`);
  }
  const totalCash = Number(state(1).cash) + Number(state(2).cash);
  if (paidKind === "cash") expect(totalCash === cashAfter[1] + cashAfter[2], "the repeated take and start paid nothing more");

  for (const f of fails) console.log(`FAIL  ${f}`);
  const end = parsed.ends[parsed.ends.length - 1];
  const detail = `job started with ${parsed.dispatch.find((d) => d.seq === parsed.named[0]?.seq)?.officers ?? "?"} officers, paid ${end ? end.paid : 0} as ${paidKind || "none"} among ${end ? end.present : 0}, dispatch records naming the crew ${parsed.named.length}, cooldown refusals ${parsed.cooldown}`;
  console.log(`SUMMARY crew-rob-island ${fails.length ? "fail" : "ok"} ${detail} fails=${fails.length}`);
  return fails.length ? 1 : 0;
}

export default {
  name: "crew-rob-island",
  usage: "crew-rob-island [--selftest] [--name <shot prefix>]   (up --mission island --clients 2 --profile full)",
  run: () => runCrewRobIsland(),
};
