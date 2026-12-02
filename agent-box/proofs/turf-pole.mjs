import { spawnSync } from "node:child_process";
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";
import { parseMoney } from "./_money.mjs";
import { allServerLogs } from "./_island-kit.mjs";
import { arrive, clientBox, parseState, sessionDir } from "../session.mjs";

// TU-18 (#5695, turf chapter #5645): the turf pole on a dedicated server with two real players, run on
//   node agent-box/session.mjs up --mission island --clients 2
//   node agent-box/session.mjs turf-pole
// Every beat is read from a server log line (`[LFDebug:Turf]`, `[LFDebug:Comms]`, `[LFDebug:TurfTakeDown]`,
// `[LFDebug:Persistence]`), never a client guess. The pole is Levie's (`levie`): the pub's barkeeper stands about 70 m
// from it, inside the 200 m street tax radius, which Meaux's pole has no buyer to match (the island's only
// counters near a pole are Levie's and Chotain's pubs).
//   1. Client 1 founds gang A and client 2 gang B at the registry desk (the real ledger, $250 each).
//   2. Client 2 runs `turfdemo levie <A>`: gang A holds the pole (a stand-in for the 30 minute raise, which the
//      LOGIC test `sites/turf-pole-hold` covers) and client 2 is an officer on duty.
//   3. Both stand at the pole: two gangs freeze it, `turf pole contested pole=levie holder=<A> organisations=2`.
//   4. Client 1 leaves, client 2 stays alone: B starts raising and A hears it,
//      `turf notice org=<A> kind=raising pole=levie`.
//   5. Client 1 sells a cigarette carton at the pub: `street tax pole=levie org=<A>` and the day's TAX notice.
//   6. `session.mjs restart`: the log says `restored 1 of 1 saved turf pole holder(s)`.
//   7. Client 2, the officer, takes the flag down: `flag taken down pole=levie holder=<A>`; the holder is the
//      same organisation id that was saved, so the restart kept it.
// Prints one `SUMMARY turf-pole ok|fail ...` line and exits 0 on ok.
export const POLE = "levie";
export const POLE_ENTITY = "Fit_levie_turf_turf_pole";
export const DESK = "Fit_saint_philippe_org_registry_desk";
export const BARKEEPER = "Fit_levie_pub_bar_barkeeper";
export const CARTON = "{37C18698D9B51EAE}Prefabs/Items/Contraband/LF_CigaretteCarton.et";
// A rerun on the same session needs fresh names (the registry keeps a gang while it has a member).
const TAG = String(Date.now() % 1000).padStart(3, "0");
export const GANG_A = `TurfAlpha${TAG}`;
export const GANG_B = `TurfBravo${TAG}`;
const HERE = dirname(fileURLToPath(import.meta.url));
const SESSION = join(HERE, "..", "session.mjs");

// Pure: what the server log says about the pole, as { field: value|null|[...] }.
export function readTurfLog(log) {
  const text = String(log ?? "");
  const first = (re) => {
    const m = text.match(re);
    return m ? m : null;
  };
  const all = (re) => [...text.matchAll(re)];
  return {
    contested: all(/\[LFDebug:Turf\][^\n]*turf pole contested pole=(\S+) holder=(\S+) organisations=(\d+)/g).map((m) => ({ pole: m[1], holder: m[2], organisations: Number(m[3]) })),
    notices: all(/\[LFDebug:[A-Za-z]+\][^\n]*turf notice org=(\S+) kind=(\w+) pole=(\S+) heard=(\d+)/g).map((m) => ({ org: m[1], kind: m[2], pole: m[3], heard: Number(m[4]) })),
    tax: all(/\[LFDebug:Turf\][^\n]*street tax pole=(\S+) org=(\S+) amount=(\d+)/g).map((m) => ({ pole: m[1], org: m[2], amount: Number(m[3]) })),
    restored: first(/restored (\d+) of (\d+) saved turf pole holder\(s\)/),
    dropped: all(/saved turf pole dropped:[^\n]*/g).map((m) => m[0]),
    takedown: all(/\[LFDebug:TurfTakeDown\][^\n]*flag taken down pole=(\S+) holder=(\S+) officer=(\S+) paid=(\S+)/g).map((m) => ({ pole: m[1], holder: m[2], officer: m[3], paid: parseMoney(m[4]) })),
    refused: all(/\[LFDebug:TurfTakeDown\][^\n]*take-down refused[^\n]*/g).map((m) => m[0]),
  };
}

// Pure: the verdicts the log must satisfy, as { ok, what, got } rows (the proof prints them, the selftest feeds them).
export function judgeTurfLog(parsed, holderId) {
  const rows = [];
  const check = (ok, what, got) => rows.push({ ok: Boolean(ok), what, got });
  const contest = parsed.contested.find((c) => c.pole === POLE);
  check(contest && contest.holder === holderId && contest.organisations === 2, `two gangs at the pole freeze it: contested pole=${POLE} holder=<A> organisations=2`, JSON.stringify(parsed.contested));
  const raising = parsed.notices.filter((n) => n.kind === "raising" && n.pole === POLE);
  check(raising.length >= 1 && raising.every((n) => n.org === holderId), "gang A, the holder, hears the rival raising on its band, and nobody else does", JSON.stringify(raising));
  const tax = parsed.tax.filter((t) => t.pole === POLE);
  check(tax.length === 1 && tax[0].org === holderId && tax[0].amount > 0, "a carton sale at the pub pays the street tax into gang A's fund", JSON.stringify(tax));
  const taxNotice = parsed.notices.filter((n) => n.kind === "tax" && n.pole === POLE);
  check(taxNotice.length === 1 && taxNotice[0].org === holderId, "gang A hears the day's tax on its band, once", JSON.stringify(taxNotice));
  check(parsed.restored && Number(parsed.restored[1]) >= 1 && Number(parsed.restored[1]) === Number(parsed.restored[2]) && parsed.dropped.length === 0, "the restart restored the saved holder and dropped none", parsed.restored ? `${parsed.restored[0]}; dropped ${parsed.dropped.length}` : "no restored line");
  const down = parsed.takedown.filter((t) => t.pole === POLE);
  check(down.length === 1 && down[0].holder === holderId, "the officer takes the flag down from gang A, the holder the restart kept", JSON.stringify(down.length ? down : parsed.refused));
  return rows;
}

export function selftest() {
  const f = [];
  const A = "org-a";
  const good = [
    "[LFDebug:Turf] turf pole contested pole=levie holder=org-a organisations=2",
    "[LFDebug:Comms] turf notice org=org-a kind=raising pole=levie heard=0",
    "[LFDebug:Turf] street tax pole=levie org=org-a amount=15 marked=0 fund+15 today=15/1500 fund=15",
    "[LFDebug:Comms] turf notice org=org-a kind=tax pole=levie heard=0",
    "[LFDebug:Turf] restored 1 of 1 saved turf pole holder(s)",
    "[LFDebug:TurfTakeDown] flag taken down pole=levie holder=org-a officer=abc paid=$100",
  ].join("\n");
  for (const r of judgeTurfLog(readTurfLog(good), A)) if (!r.ok) f.push(`a good log fails: ${r.what} (${r.got})`);
  const bad = (name, text) => {
    if (judgeTurfLog(readTurfLog(text), A).every((r) => r.ok)) f.push(`${name} passes`);
  };
  bad("a contest of one gang", good.replace("organisations=2", "organisations=1"));
  bad("a raising notice to the wrong gang", good.replace("kind=raising", "kind=raising").replace("turf notice org=org-a kind=raising", "turf notice org=org-b kind=raising"));
  bad("no tax", good.replace(/\[LFDebug:Turf\] street tax[^\n]*\n/, ""));
  bad("a second tax line", `${good}\n[LFDebug:Turf] street tax pole=levie org=org-a amount=15 marked=0`);
  bad("a restart that dropped the holder", good.replace("restored 1 of 1", "restored 0 of 1"));
  bad("a take-down of another holder", good.replace("holder=org-a officer", "holder=org-b officer"));
  bad("a refused take-down", good.replace(/\[LFDebug:TurfTakeDown\] flag taken down[^\n]*/, "[LFDebug:TurfTakeDown] take-down refused at levie: not an officer on duty"));
  return f;
}

async function runTurfPole() {
  if (process.argv.includes("--selftest")) {
    const f = selftest();
    for (const x of f) console.log(`FAIL  ${x}`);
    console.log(`SUMMARY turf-pole selftest ${f.length ? "fail" : "ok"}`);
    return f.length ? 1 : 0;
  }
  const h = await import("../harness.mjs");
  const dir = sessionDir();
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
  const logStart = allServerLogs(dir).length; // a rerun on the same session reads only its own lines
  const log = () => allServerLogs(dir).slice(logStart);
  const waitFor = (re, seconds) => {
    for (let i = 0; i < seconds / 5; i++) {
      if (re.test(log())) return true;
      wait(5000);
    }
    return re.test(log());
  };
  const fails = [];
  const expect = (cond, what) => { if (!cond) fails.push(what); };

  for (const n of [1, 2]) arrive(on, n, wait);
  for (const n of [1, 2]) {
    wait(1500);
    if (/WelcomeGuideDismissButton/.test(String(on(n, { verb: "ui" }, 10000).detail))) on(n, { verb: "click", widget: "WelcomeGuideDismissButton" }, 10000);
    on(n, { verb: "guide", words: ["close"] }, 10000);
  }
  wait(6000);

  // 1. Each founds a gang at the registry desk.
  for (const [n, name] of [[1, GANG_A], [2, GANG_B]]) {
    on(n, { verb: "cash", player: String(state(n).player), amount: "500" }, 10000);
    on(n, { verb: "stand", entityName: DESK }, 15000);
    wait(2500);
    on(n, { verb: "use", className: "LF_OrganizationDeskAction", entityName: DESK }, 10000);
    wait(1500);
    on(n, { verb: "type", widget: "OrgName", text: name });
    on(n, { verb: "click", widget: "FoundButton" });
    wait(3000);
    on(n, { verb: "click", widget: "CloseButton" });
    wait(1000);
  }
  expect(state(1).org === GANG_A, `client 1 founded ${GANG_A} (org=${state(1).org})`);
  expect(state(2).org === GANG_B, `client 2 founded ${GANG_B} (org=${state(2).org})`);

  // 2. Gang A holds the pole; client 2 is the officer.
  on(2, { verb: "stand", entityName: POLE_ENTITY }, 15000);
  wait(2000);
  const demo = on(2, { verb: "turfdemo", words: [POLE, GANG_A] }, 15000);
  const holderId = (String(demo.detail).match(/holder=(\S+)/) ?? [])[1] ?? "";
  expect(demo.status === "ok" && holderId, `turfdemo posed gang A as holder (${demo.status} ${demo.detail})`);

  // 3. Both stand at the pole: contested.
  on(1, { verb: "stand", entityName: POLE_ENTITY }, 15000);
  waitFor(/turf pole contested pole=levie/, 40);

  // 4. Client 1 leaves for the pub, client 2 alone raises as gang B.
  on(1, { verb: "stand", entityName: BARKEEPER }, 15000);
  waitFor(/turf notice org=\S+ kind=raising pole=levie/, 60);

  // 5. A carton sold at the pub pays the tax.
  // The wait in step 4 can run a minute and the barkeeper (a resident) drifts off the spot the first `stand` read, so the counter reach
  // (3 m, `counter sale refused (TOO_FAR)` otherwise, #5924) is checked by the server log: stand at the counter again before the sale,
  // and on a TOO_FAR try the next side of the barkeeper (a customer's side at 2 m first) until a sale goes through.
  on(1, { verb: "itemgive", prefab: CARTON }, 10000);
  wait(1500);
  const cash = Number(state(1).cash);
  for (const side of ["n2", "s2", "e2", "w2", "n", "s"]) {
    on(1, { verb: "stand", entityName: BARKEEPER, side }, 15000);
    wait(2000);
    const mark = log().length;
    on(1, { verb: "use", className: "LF_CounterOutletAction", entityName: BARKEEPER }, 10000);
    wait(2500);
    if (!/counter sale refused \(TOO_FAR\)/.test(log().slice(mark))) break;
    console.log(`NOTE  street tax sale: TOO_FAR from side ${side}, standing again`);
  }
  waitFor(/street tax pole=levie/, 15);
  console.log(`client 1 cash ${cash} -> ${state(1).cash}`);

  // 6. Restart: save, stop, load, rejoin.
  const restart = spawnSync(process.execPath, [SESSION, "restart"], { encoding: "utf8", timeout: 580000 });
  console.log(String(restart.stdout ?? "").trim().split("\n").slice(-6).join("\n"));
  expect(restart.status === 0, `session restart exited ${restart.status}`);
  wait(5000);

  // 7. The officer takes the flag down (held 5 s).
  on(2, { verb: "stand", entityName: POLE_ENTITY }, 15000);
  wait(2000);
  const st = state(2);
  expect(String(st.faction).toLowerCase() === "police" && st.duty === "1", `client 2 is still an officer on duty after the restart (faction=${st.faction} duty=${st.duty})`);
  on(2, { verb: "use", className: "LF_TurfTakeDownAction", entityName: POLE_ENTITY }, 15000);
  waitFor(/flag taken down pole=levie|take-down refused at levie/, 30);

  const parsed = readTurfLog(log());
  for (const r of judgeTurfLog(parsed, holderId)) {
    console.log(`${r.ok ? "PASS" : "FAIL"}  ${r.what}: ${r.got}`);
    if (!r.ok) fails.push(`${r.what} (got ${r.got})`);
  }
  console.log(`SUMMARY turf-pole ${fails.length ? "fail" : "ok"} contested=${parsed.contested.length} notices=${parsed.notices.length} tax=${parsed.tax.length} takedown=${parsed.takedown.length} fails=${fails.length}`);
  return fails.length ? 1 : 0;
}

export default {
  name: "turf-pole",
  usage: "turf-pole [--selftest]   (up --mission island --clients 2)",
  run: () => runTurfPole(),
};
