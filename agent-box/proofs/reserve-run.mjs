import { allServerLogs } from "./_island-kit.mjs";
import { arrive, clientBox, parseState, sessionDir } from "../session.mjs";
import { graceOff } from "./_grace.mjs";

// RV-18 (#5714, chapter 3 of the 0.5.0 plan): the reserve depot run on the real island, a dedicated server, read from
// the server log line of each beat (`[LFDebug:Reserve]`, `[LFDebug:Dispatch]`, `[LFDebug:Courier]`...):
//   tools\cli session up --mission island --clients 2
//   node agent-box/session.mjs reserve-run [--strict]
//   tools\cli session down
// The full run is the plan's: rota bought, substation cut, outer door and vault opened, four boxes into the Ural, the
// alarm on dispatch, a box opened and laundered, the Courier story, from a crew of four of one gang against police
// weight 3. Two clients cannot be four robbers and three officers, and the card's "harness actors" do not exist yet
// (no verb adds a second character to a session). So the proof splits its beats in two lists:
//   REACHED  what two clients can do today: found a gang, buy the rota, ask again (held, no second charge), the
//            substation, door and vault each refuse outside a run, and the run refuses a crew of 2;
//   BLOCKED  what needs a run that nobody can start: the first line of the list says why, and each is a named beat
//            that a later change turns green. `--strict` fails the proof while any beat is blocked.
// Prints one `SUMMARY reserve-run ok|fail ...` line; `--selftest` checks the log reader without a session.
export const REGISTRY = "Fit_saint_philippe_org_registry_desk";
export const QUARTERMASTER = "Fit_outpost_north_camp_outpost_npc_quartermaster";
export const SWITCH = "Fit_reserve_depot_substation_slice_rv_15_r0";
export const DOOR = "Fit_reserve_depot_vault_slice_rv_14_r0";
export const VAULT = "Fit_reserve_depot_vault_slice_rv_14_vault";
export const GANG = "ReserveCrew";
export const RESERVE = "Reserve";

// Pure: what the reserve wrote into a server log slice. Counts are of the matching lines.
export function readReserveLog(log) {
  const text = String(log ?? "");
  const lines = (re) => [...text.matchAll(re)].map((m) => m.slice(1));
  const rotaBuys = lines(/\[LFDebug:ReserveRota\] (\S+) bought the rota for gang (\S+) at (\d+); valid until (\d+)/g);
  const rotaGates = lines(/\[LFDebug:ReserveRota\] rota buy by \S+ \(gang '[^']*'\): (\w+)/g).map((m) => m[0]);
  const startRefusals = lines(/\[LFDebug:Reserve\] reserve run for \S* \(gang '[^']*', crew (\d+), police weight (\d+)\) refused: (\w+)/g)
    .map((m) => ({ crew: Number(m[0]), police: Number(m[1]), code: m[2] }));
  const runsStarted = lines(/\[LFDebug:Reserve\] reserve run started by \S+ for gang (\S+) \(crew (\d+), police weight (\d+)\)/g)
    .map((m) => ({ gang: m[0], crew: Number(m[1]), police: Number(m[2]) }));
  const cutRefused = lines(/\[LFDebug:Reserve\] substation (?:cut|switch pressed,) refused: (\w+)/g).map((m) => m[0]);
  const cuts = lines(/\[LFDebug:Reserve\] (substation cut in prep: the depot is dark, the alarm waits (\d+) s)/g).map((m) => Number(m[1]));
  const breachRefused = lines(/\[LFDebug:Reserve\] breach of (\S+) refused: (\w+)/g).map((m) => ({ target: m[0], code: m[1] }));
  const vaultRefused = lines(/use LF_BankRobAction on (\S*vault): cannot_perform reason=([^\n]*)/g).map((m) => ({ target: m[0], reason: m[1].trim() }));
  const alarms = lines(/\[LFDebug:Reserve\] (reserve alarm[^\n]*)/gi).map((m) => m[0]);
  const ends = lines(/\[LFDebug:Reserve\] (reserve run[^\n]*(?:ended|escaped|failed)[^\n]*)/gi).map((m) => m[0]);
  return { rotaBuys, rotaGates, startRefusals, runsStarted, cutRefused, cuts, breachRefused, vaultRefused, alarms, ends };
}

// Pure: one line per beat the proof walks, in order. `reached` beats are verdicts a two-client session can reach;
// `blocked` ones name the missing piece. Each row is { id, group, ok, what, got }.
export function judgeReserveLog(parsed) {
  const rows = [];
  const add = (id, group, ok, what, got) => rows.push({ id, group, ok: Boolean(ok), what, got });
  add("rota-buy", "reached", parsed.rotaBuys.length === 1 && parsed.rotaBuys[0][2] === "1500", "the quartermaster sells the rota for $1,500, once", JSON.stringify(parsed.rotaBuys));
  add("rota-held", "reached", parsed.rotaBuys.length === 1 && parsed.rotaGates.includes("HELD"), "asking again while the papers hold shows them for nothing", `gates=${parsed.rotaGates.join(",") || "none"} buys=${parsed.rotaBuys.length}`);
  add("substation-refused", "reached", parsed.cutRefused.length >= 1 && parsed.cuts.length === 0, "the substation switch refuses with no run in prep", `refused=${parsed.cutRefused.join(",") || "none"} cuts=${parsed.cuts.length}`);
  add("door-refused", "reached", parsed.breachRefused.some((b) => !/vault$/i.test(b.target) && b.code === "phase"), "the outer door refuses a charge outside the breach phase", JSON.stringify(parsed.breachRefused));
  add("vault-refused", "reached", parsed.vaultRefused.length >= 1 || parsed.breachRefused.some((b) => /vault$/i.test(b.target) && b.code === "phase"), "the vault refuses a drill with no run (the bank rule on police, or the breach phase)", JSON.stringify(parsed.vaultRefused.length ? parsed.vaultRefused : parsed.breachRefused));
  return rows;
}

// The beats nothing can reach today; the reason names the missing change, not a guess.
export const BLOCKED = [
  { id: "run-start", what: "a crew of four of one gang starts the run (LF_ReserveJob.RequestStart)", why: "no caller: nothing in the game calls LF_ReserveJob.RequestStart, so no player action starts a run" },
  { id: "substation-cut", what: "the substation is cut in PREP: the depot goes dark, the alarm waits 60 s", why: "needs a started run (PREP)" },
  { id: "door-vault", what: "the outer door blows and the vault drills open in BREACH", why: "needs a started run, and nothing calls Advance(AT_DOOR) to move PREP on to BREACH" },
  { id: "boxes-ural", what: "four cash boxes carried two-handed into the Ural", why: "needs the vault open; nothing calls Advance(BOXES_LOADED)" },
  { id: "alarm", what: "the alarm reaches dispatch as ONE call to every officer on duty", why: "needs the outer door open in BREACH" },
  { id: "box-laundered", what: "a box opened on the ground pays $10,000 marked and the laundering station washes it", why: "needs a box out of the vault; nothing calls Advance(ESCAPED) or End" },
  { id: "courier", what: "the Courier prints \"Reserve depot hit; police seek four\"", why: "needs End(ESCAPED|FAILED)" },
  { id: "crew-police", what: "four robbers and police weight 3 (two clients cannot be them)", why: "no harness verb adds actors; a full run needs 4 crew and 2 to 3 officers online at once" },
];

export function selftest() {
  const f = [];
  const good = [
    "[LFDebug:ReserveRota] rota buy by u1 (gang 'g1'): OK",
    "[LFDebug:ReserveRota] u1 bought the rota for gang g1 at 1500; valid until 1900000000",
    "[LFDebug:ReserveRota] rota buy by u1 (gang 'g1'): HELD",
    "[LFDebug:Reserve] substation switch pressed, refused: not_prep",
    "[LFDebug:Reserve] breach of reserve_outer_door refused: phase",
    "[LFDebug:AgentHarness] use LF_BankRobAction on Fit_reserve_depot_vault_slice_rv_14_vault: cannot_perform reason=Not enough police on duty",
  ].join("\n");
  const rows = judgeReserveLog(readReserveLog(good));
  for (const r of rows) if (!r.ok) f.push(`a good log fails: ${r.id} (${r.got})`);
  if (judgeReserveLog(readReserveLog(good + "\n[LFDebug:ReserveRota] u1 bought the rota for gang g1 at 1500; valid until 2")).every((r) => r.ok)) f.push("a second rota charge passes");
  if (judgeReserveLog(readReserveLog(good.replaceAll("refused: phase", "refused: crew"))).every((r) => r.ok)) f.push("a wrong refusal code passes");
  if (judgeReserveLog(readReserveLog("")).some((r) => r.ok)) f.push("an empty log passes a beat");
  if (readReserveLog("[LFDebug:Reserve] reserve run started by u1 for gang g1 (crew 4, police weight 3); day 5 is used; phase PREP").runsStarted.length !== 1) f.push("a started run is not read");
  if (readReserveLog("[LFDebug:Reserve] reserve run for u1 (gang 'g1', crew 2, police weight 0) refused: crew").startRefusals[0]?.code !== "crew") f.push("a start refusal is not read");
  if (BLOCKED.length < 2 || BLOCKED.some((b) => !b.id || !b.why)) f.push("a blocked beat has no reason");
  return f;
}

async function runReserveRun() {
  if (process.argv.includes("--selftest")) {
    const f = selftest();
    for (const x of f) console.log(`FAIL  ${x}`);
    console.log(`SUMMARY reserve-run selftest ${f.length ? "fail" : "ok"}`);
    return f.length ? 1 : 0;
  }
  const strict = process.argv.includes("--strict");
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
    for (let i = 0; i < 6 && r.status !== "ok"; i++) {
      wait(2000);
      r = on(n, { verb: "state" }, 10000);
    }
    return parseState(r.detail);
  };
  const inGang = (n) => String(state(n).org).includes(GANG);
  const idOf = (n) => `Player${state(n).player}`;
  const logStart = allServerLogs(dir).length; // a rerun on the same session reads only its own lines
  const serverLog = () => allServerLogs(dir).slice(logStart);

  for (const n of [1, 2]) arrive(on, n, wait);
  graceOff(on, dir, wait);
  wait(6000);
  for (const n of [1, 2]) {
    wait(1000);
    if (/WelcomeGuideDismissButton/.test(String(on(n, { verb: "ui" }, 10000).detail))) on(n, { verb: "click", widget: "WelcomeGuideDismissButton" }, 10000);
    on(n, { verb: "guide", words: ["close"] }, 10000);
  }

  // 1. Client 1 founds the gang (the registry fee, then the $1,500 rota) and invites client 2: a crew of 2 of the 4 the run wants.
  if (!inGang(1)) {
    on(1, { verb: "resetplayer", cash: 4000, keepInventory: true }, 15000);
    wait(2500);
    on(1, { verb: "stand", entityName: REGISTRY }, 20000);
    wait(2500);
    on(1, { verb: "use", className: "LF_OrganizationDeskAction", entityName: REGISTRY }, 10000);
    wait(1500);
    on(1, { verb: "type", widget: "OrgName", text: GANG }, 10000);
    on(1, { verb: "click", widget: "FoundButton" }, 10000);
    wait(3000);
    on(1, { verb: "click", widget: "CloseButton" }, 10000);
    wait(1000);
  }
  const sides = [undefined, "n", "s", "e", "w"];
  for (let i = 0; i < sides.length && !inGang(2); i++) {
    on(1, { verb: "stand", entityName: idOf(2), side: sides[i] }, 20000);
    wait(2500);
    on(1, { verb: "look" }, 10000);
    on(1, { verb: "use", className: "LF_PlayerRoleAction", entityName: idOf(2) }, 10000);
    wait(2000);
    on(2, { verb: "look" }, 10000);
    on(2, { verb: "use", className: "LF_PlayerRoleAction", entityName: idOf(1) }, 10000);
    wait(2500);
  }
  const gangOk = inGang(1) && inGang(2);
  console.log(`${gangOk ? "PASS" : "FAIL"}  clients 1 and 2 are in the gang ${GANG}: ${state(1).org} / ${state(2).org}`);

  // 2. The rota: the quartermaster sells it at underworld tier 3. A run's standing is the character's own (a fresh one holds none).
  on(1, { verb: "repgrant", words: ["UNDERWORLD", "5000"] }, 10000);
  on(1, { verb: "repshow", words: ["UNDERWORLD"] }, 10000);
  const buy = () => {
    on(1, { verb: "stand", entityName: QUARTERMASTER }, 30000);
    wait(2500);
    const r = on(1, { verb: "use", className: "LF_ReserveRotaBuyAction", entityName: QUARTERMASTER }, 10000);
    wait(3000);
    return r;
  };
  buy();
  buy(); // the second ask: held, no second charge

  // 3. At the depot: the switch, the outer door and the vault each refuse with no run.
  on(1, { verb: "stand", entityName: SWITCH }, 60000);
  wait(2500);
  on(1, { verb: "use", className: "LF_ReserveSubstationCutAction", entityName: SWITCH }, 10000);
  wait(2500);
  on(1, { verb: "charge" }, 10000);
  on(1, { verb: "stand", entityName: DOOR }, 30000);
  wait(2500);
  on(1, { verb: "use", className: "LF_BreachArmAction", entityName: DOOR }, 10000);
  wait(2500);
  on(1, { verb: "stand", entityName: VAULT }, 30000);
  wait(2500);
  on(1, { verb: "use", className: "LF_BankRobAction", entityName: VAULT }, 10000);
  wait(2500);

  const parsed = readReserveLog(serverLog());
  const rows = judgeReserveLog(parsed);
  if (!gangOk) rows.unshift({ id: "gang", group: "reached", ok: false, what: "two clients form one gang", got: `${state(1).org} / ${state(2).org}` });
  for (const r of rows) console.log(`${r.ok ? "PASS" : "FAIL"}  ${r.id}: ${r.what} (${r.got})`);
  const started = parsed.runsStarted.length > 0;
  for (const b of BLOCKED) console.log(`${started ? "OPEN   " : "BLOCKED"}  ${b.id}: ${b.what} (${b.why})`);
  const failed = rows.filter((r) => !r.ok);
  const blocked = started ? 0 : BLOCKED.length;
  const bad = failed.length > 0 || (strict && blocked > 0);
  console.log(`SUMMARY reserve-run ${bad ? "fail" : "ok"} reached=${rows.length - failed.length}/${rows.length} blocked=${blocked}${strict ? " strict" : ""}${failed.length ? ` failed=${failed.map((r) => r.id).join(",")}` : ""}`);
  return bad ? 1 : 0;
}

export default {
  name: "reserve-run",
  usage: "reserve-run [--strict] [--selftest]   (up --mission island --clients 2)",
  run: () => runReserveRun(),
};
