import { allServerLogs } from "./_island-kit.mjs";
import { arrive, clientBox, parseState, sessionDir } from "../session.mjs";
import { graceOff } from "./_grace.mjs";

// RV-18 (#5714, chapter 3 of the 0.5.0 plan), the run wired in #5900: the reserve depot run on the real island, a
// dedicated server, read from the server log line of each beat (`[LFDebug:Reserve]`, `[LFDebug:Newspaper]`...):
//   tools\cli session up --mission island --clients 2
//   node agent-box/session.mjs reserve-run [--strict]
//   tools\cli session down
// Client 1 is the crew leader: founds the gang, buys the rota, and at the depot starts the run with the outer door's
// "Start the reserve job" row. Client 2 tries the police duty desk (a fresh account is no officer, so it does not count).
// The run's other people are harness actors (`addactors`, LF_HARNESS builds only): three stand-in robbers of client 1's gang
// beside the door and three stand-in officers, so the crew is four and the police weight three. The getaway truck is a
// stand-in too (`addactors truck` brings it beside the robber carrying a box; `addactors truckaway 400` stands in for
// the drive out of the depot radius). Beats:
//   REACHED   the gates with no run: the rota bought once and held, the switch, door and vault refuse, the start
//             refuses a crew of one;
//   RUN       the run itself: start (crew 4, police 3), the cut in prep, the crew at the door (PREP -> BREACH), the
//             door blown, the alarm, the vault open (CARRY), four boxes in the truck (ESCAPE), the escape, the Courier;
//   MONEY     at the still barn (536 m from the vault) the truck pulls up (`addactors truckhere`), one box comes out
//             of its trunk (`addactors unbox`, the stand-in for the inventory screen), is opened ($10,000 marked)
//             and the notes are washed at the barn's laundering station. Counted with the RUN beats.
//   `--strict` fails the proof on any failed REACHED or RUN beat.
// Prints one `SUMMARY reserve-run ok|fail ...` line; `--selftest` checks the log reader without a session.
export const REGISTRY = "Fit_saint_philippe_org_registry_desk";
export const QUARTERMASTER = "Fit_outpost_north_camp_outpost_npc_quartermaster";
export const DUTY_DESK = "Fit_saint_philippe_police_police_kit_duty_desk";
export const SWITCH = "Fit_reserve_depot_substation_slice_rv_15_r0";
export const DOOR = "Fit_reserve_depot_vault_slice_rv_14_r0";
export const VAULT = "Fit_reserve_depot_vault_slice_rv_14_vault";
export const STILL = "Fit_stillbarn_1_source_still_barn_launder"; // the pack's still-barn laundering station, 536 m from the vault
export const BOX_CASH = 10000; // D14: a box pays $10,000 in marked notes
export const BOX_SLOTS = [1, 2, 3, 4].map((i) => `Fit_reserve_depot_vault_slice_rv_14_box${i}`); // the rack's four slots: one hoist each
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
  const events = lines(/\[LFDebug:Reserve\] reserve run of \S+: (\w+), phase (\w+)/g).map((m) => ({ event: m[0], phase: m[1] }));
  const outcomes = lines(/\[LFDebug:Reserve\] reserve run of \S+ \(gang \S+\) ended (\w+) in phase (\w+)/g).map((m) => ({ outcome: m[0], phase: m[1] }));
  const doorsOpen = lines(/\[LFDebug:Reserve\] outer door (\S+) is open/g).map((m) => m[0]);
  const boxLoads = lines(/\[LFDebug:Reserve\] reserve boxes loaded: (\d+) of (\d+)/g).map((m) => ({ loaded: Number(m[0]), of: Number(m[1]) }));
  const stories = lines(/\[LFDebug:Newspaper\] reserve story noted: (\w+), crew (\d+)/g).map((m) => ({ outcome: m[0], crew: Number(m[1]) }));
  const boxOpens = lines(/\[LFDebug:Reserve\] cash box opened by \S+: (\d+) marked notes/g).map((m) => Number(m[0]));
  const unboxes = lines(/\[LFDebug:Reserve\] stand-in unbox: a cash box of the run of day (\d+)/g).map((m) => Number(m[0]));
  const washLoads = lines(/\[LFDebug:Laundering\] station \S+ loaded by \S+: (\d+) marked for (\d+) clean/g).map((m) => ({ marked: Number(m[0]), clean: Number(m[1]) }));
  const washTakes = lines(/\[LFDebug:Laundering\] station \S+: \S+ took (\d+) clean for (\d+) marked/g).map((m) => ({ clean: Number(m[0]), marked: Number(m[1]) }));
  return { rotaBuys, rotaGates, startRefusals, runsStarted, cutRefused, cuts, breachRefused, vaultRefused, alarms, ends, events, outcomes, doorsOpen, boxLoads, stories, boxOpens, unboxes, washLoads, washTakes };
}

// Pure: one line per beat the proof walks, in order. Each row is { id, group, ok, what, got }; group is `reached`
// or `run` (a `followup` row would be reported, never counted).
export function judgeReserveLog(parsed) {
  const rows = [];
  const add = (id, group, ok, what, got) => rows.push({ id, group, ok: Boolean(ok), what, got });
  const ev = (name) => parsed.events.find((e) => e.event === name);
  add("rota-buy", "reached", parsed.rotaBuys.length === 1 && parsed.rotaBuys[0][2] === "1500", "the quartermaster sells the rota for $1,500, once", JSON.stringify(parsed.rotaBuys));
  add("rota-held", "reached", parsed.rotaBuys.length === 1 && parsed.rotaGates.includes("HELD"), "asking again while the papers hold shows them for nothing", `gates=${parsed.rotaGates.join(",") || "none"} buys=${parsed.rotaBuys.length}`);
  add("substation-refused", "reached", parsed.cutRefused.includes("not_prep"), "the substation switch refuses with no run in prep", `refused=${parsed.cutRefused.join(",") || "none"}`);
  add("door-refused", "reached", parsed.breachRefused.some((b) => !/vault$/i.test(b.target) && b.code === "phase"), "the outer door refuses a charge outside the breach phase", JSON.stringify(parsed.breachRefused));
  add("vault-refused", "reached", parsed.vaultRefused.length >= 1 || parsed.breachRefused.some((b) => /vault$/i.test(b.target) && b.code === "phase"), "the vault refuses a drill with no run", JSON.stringify(parsed.vaultRefused.length ? parsed.vaultRefused : parsed.breachRefused));
  add("start-refused", "reached", parsed.startRefusals.some((r) => r.code === "crew" && r.crew < 4), "a crew short of four cannot start the run", JSON.stringify(parsed.startRefusals));
  const run = parsed.runsStarted[0];
  add("run-start", "run", run && run.crew >= 4 && run.police >= 3, "a crew of four of one gang starts the run against police weight 3", JSON.stringify(parsed.runsStarted));
  add("substation-cut", "run", parsed.cuts.length >= 1, "the substation is cut in PREP: the depot is dark, the alarm waits", `cuts=${parsed.cuts.join(",") || "none"}`);
  add("at-door", "run", ev("AT_DOOR")?.phase === "BREACH", "the crew arming the outer door moves the run on to BREACH", JSON.stringify(ev("AT_DOOR") ?? null));
  add("door-open", "run", parsed.doorsOpen.length >= 1, "the outer door blows", `opened=${parsed.doorsOpen.join(",") || "none"}`);
  add("alarm", "run", parsed.alarms.some((a) => /raised by/.test(a)), "the door raises the reserve alarm", parsed.alarms.join(" | ") || "none");
  add("vault-open", "run", ev("VAULT_OPEN")?.phase === "CARRY", "the vault drills open: CARRY", JSON.stringify(ev("VAULT_OPEN") ?? null));
  add("boxes-loaded", "run", ev("BOXES_LOADED")?.phase === "ESCAPE", "four cash boxes in the truck: ESCAPE", `loads=${JSON.stringify(parsed.boxLoads)}`);
  add("escaped", "run", parsed.outcomes.some((o) => o.outcome === "ESCAPED"), "the truck leaves the depot radius: the run ends ESCAPED", JSON.stringify(parsed.outcomes));
  add("courier", "run", parsed.stories.some((s) => s.outcome === "ESCAPED"), "the Courier notes the reserve story", JSON.stringify(parsed.stories));
  add("box-opened", "run", parsed.unboxes.length >= 1 && parsed.boxOpens.includes(BOX_CASH), "a box taken out of the truck at the still barn opens for $10,000 in marked notes", `unboxed=${parsed.unboxes.join(",") || "none"} opens=${parsed.boxOpens.join(",") || "none"}`);
  add("box-laundered", "run", parsed.washLoads.some((l) => l.marked > 0) && parsed.washTakes.some((t) => t.clean > 0), "the box's marked notes wash at the still barn and pay clean cash", `loads=${JSON.stringify(parsed.washLoads)} takes=${JSON.stringify(parsed.washTakes)}`);
  return rows;
}

export function selftest() {
  const f = [];
  const reached = [
    "[LFDebug:ReserveRota] rota buy by u1 (gang 'g1'): OK",
    "[LFDebug:ReserveRota] u1 bought the rota for gang g1 at 1500; valid until 1900000000",
    "[LFDebug:ReserveRota] rota buy by u1 (gang 'g1'): HELD",
    "[LFDebug:Reserve] substation switch pressed, refused: not_prep",
    "[LFDebug:Reserve] breach of reserve_outer_door refused: phase",
    "[LFDebug:Reserve] breach of reserve_vault refused: phase",
    "[LFDebug:Reserve] reserve run for u1 (gang 'g1', crew 1, police weight 1) refused: crew",
  ];
  const ran = [
    "[LFDebug:Reserve] reserve run started by u1 for gang g1 (crew 4, police weight 3); day 20261201 is used; phase PREP",
    "[LFDebug:Reserve] substation cut in prep: the depot is dark, the alarm waits 60 s",
    "[LFDebug:Reserve] reserve run of u1: AT_DOOR, phase BREACH",
    "[LFDebug:Reserve] outer door reserve_outer_door is open; the vault is next",
    "[LFDebug:Reserve] reserve alarm raised by door: the substation is cut, the call waits 60 s",
    "[LFDebug:Reserve] reserve run of u1: VAULT_OPEN, phase CARRY",
    "[LFDebug:Reserve] reserve boxes loaded: 4 of 4",
    "[LFDebug:Reserve] reserve run of u1: BOXES_LOADED, phase ESCAPE",
    "[LFDebug:Reserve] reserve run of u1 (gang g1) ended ESCAPED in phase ESCAPE",
    "[LFDebug:Newspaper] reserve story noted: ESCAPED, crew 4",
    "[LFDebug:Reserve] stand-in unbox: a cash box of the run of day 20261201 taken out of the truck, set down at <1 2 3>",
    "[LFDebug:Reserve] cash box opened by u1: 10000 marked notes of 10000",
    "[LFDebug:Laundering] station stillbarn_launder loaded by u1: 2000 marked for 1400 clean, ready at 912.5",
    "[LFDebug:Laundering] station stillbarn_launder: u1 took 1400 clean for 2000 marked",
  ];
  const good = [...reached, ...ran].join("\n");
  const rows = judgeReserveLog(readReserveLog(good));
  for (const r of rows) if (!r.ok && r.group !== "followup") f.push(`a good log fails: ${r.id} (${r.got})`);
  const counted = (log) => judgeReserveLog(readReserveLog(log)).filter((r) => r.group !== "followup");
  if (counted(good.replace(/\n\[LFDebug:Reserve\] cash box opened[^\n]*/, "")).every((r) => r.ok)) f.push("a run with no box opened passes");
  if (counted(good.replace("10000 marked notes", "5000 marked notes")).every((r) => r.ok)) f.push("a box paying less than $10,000 passes");
  if (counted(good.replace(/\n\[LFDebug:Laundering\] station \S+: u1 took[^\n]*/, "")).every((r) => r.ok)) f.push("notes loaded but never washed pass");
  if (counted(good + "\n[LFDebug:ReserveRota] u1 bought the rota for gang g1 at 1500; valid until 2").every((r) => r.ok)) f.push("a second rota charge passes");
  if (counted(good.replace("refused: phase", "refused: crew").replace("reserve_vault refused: crew", "x")).every((r) => r.ok)) f.push("a wrong refusal code passes");
  if (counted(good.replace("(crew 4, police weight 3)", "(crew 3, police weight 3)")).every((r) => r.ok)) f.push("a run of three passes");
  if (counted(good.replace("ended ESCAPED", "ended FAILED")).every((r) => r.ok)) f.push("a failed run passes as escaped");
  if (counted(reached.join("\n")).every((r) => r.ok)) f.push("a log with no run passes");
  if (judgeReserveLog(readReserveLog("")).some((r) => r.ok)) f.push("an empty log passes a beat");
  if (readReserveLog("[LFDebug:Reserve] reserve run for u1 (gang 'g1', crew 2, police weight 0) refused: crew").startRefusals[0]?.code !== "crew") f.push("a start refusal is not read");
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
  const logStart = allServerLogs(dir).length; // a rerun on the same session reads only its own lines
  const serverLog = () => allServerLogs(dir).slice(logStart);
  const waitLog = (re, ms) => {
    const t0 = Date.now();
    while (Date.now() - t0 < ms) {
      if (re.test(serverLog())) return true;
      wait(3000);
    }
    return re.test(serverLog());
  };
  const holdDrill = () => {
    on(1, { verb: "drill" }, 10000);
    wait(1500);
    for (let i = 0; i < 3; i++) {
      if (/held=1/.test(String(on(1, { verb: "quickslot", words: ["drill"] }, 10000).detail))) return;
      on(1, { verb: "quickslot", words: ["drill", "press"] }, 10000);
      wait(3000);
    }
  };
  const at = (n, entityName, ms = 30000) => {
    on(n, { verb: "stand", entityName }, ms);
    wait(2500);
  };

  for (const n of [1, 2]) arrive(on, n, wait);
  graceOff(on, dir, wait);
  wait(6000);
  for (const n of [1, 2]) {
    wait(1000);
    if (/WelcomeGuideDismissButton/.test(String(on(n, { verb: "ui" }, 10000).detail))) on(n, { verb: "click", widget: "WelcomeGuideDismissButton" }, 10000);
    on(n, { verb: "guide", words: ["close"] }, 10000);
  }
  on(1, { verb: "addactors", words: ["clear"] }, 15000); // a rerun on the same session starts with no stand-ins

  // 1. Client 1 founds the gang (the registry fee, then the $1,500 rota); client 2 clocks on as a police officer.
  if (!inGang(1)) {
    on(1, { verb: "resetplayer", cash: 4000, keepInventory: true }, 15000);
    wait(2500);
    at(1, REGISTRY, 20000);
    on(1, { verb: "use", className: "LF_OrganizationDeskAction", entityName: REGISTRY }, 10000);
    wait(1500);
    on(1, { verb: "type", widget: "OrgName", text: GANG }, 10000);
    on(1, { verb: "click", widget: "FoundButton" }, 10000);
    wait(3000);
    on(1, { verb: "click", widget: "CloseButton" }, 10000);
    wait(1000);
  }
  const gangOk = inGang(1);
  console.log(`${gangOk ? "PASS" : "FAIL"}  client 1 leads the gang ${GANG}: ${state(1).org}`);
  at(2, DUTY_DESK, 20000);
  on(2, { verb: "use", className: "LF_DutyAction", entityName: DUTY_DESK }, 10000);
  wait(2500);

  // 2. The rota: the quartermaster sells it at underworld tier 3. A run's standing is the character's own.
  on(1, { verb: "repgrant", words: ["UNDERWORLD", "5000"] }, 10000);
  on(1, { verb: "repshow", words: ["UNDERWORLD"] }, 10000);
  const buy = () => {
    at(1, QUARTERMASTER);
    const r = on(1, { verb: "use", className: "LF_ReserveRotaBuyAction", entityName: QUARTERMASTER }, 10000);
    wait(3000);
    return r;
  };
  buy();
  buy(); // the second ask: held, no second charge

  // 3. At the depot with no run: the switch, the outer door and the vault refuse; the start refuses a crew of one.
  at(1, SWITCH, 60000);
  on(1, { verb: "use", className: "LF_ReserveSubstationCutAction", entityName: SWITCH }, 10000);
  wait(2500);
  on(1, { verb: "charge" }, 10000);
  at(1, DOOR);
  on(1, { verb: "use", className: "LF_BreachArmAction", entityName: DOOR }, 10000);
  wait(2500);
  holdDrill(); // the rob row wants the drill in the hands, or the client never asks the server
  at(1, VAULT);
  on(1, { verb: "use", className: "LF_BankRobAction", entityName: VAULT }, 10000);
  wait(2500);
  at(1, DOOR);
  on(1, { verb: "use", className: "LF_ReserveStartAction", entityName: DOOR }, 10000);
  wait(2500);

  // 4. The run: three stand-in robbers beside the door and two stand-in officers (client 2 is the third), then the start.
  on(1, { verb: "addactors", words: ["crew", "3"] }, 15000);
  on(1, { verb: "addactors", words: ["police", "3"] }, 15000);
  wait(2000);
  on(1, { verb: "use", className: "LF_ReserveStartAction", entityName: DOOR }, 10000);
  waitLog(/reserve run started by/, 10000);

  // 5. Prep: the substation cut. Then the outer door: the crew's charge brings the run to the door and arms it.
  at(1, SWITCH, 60000);
  on(1, { verb: "use", className: "LF_ReserveSubstationCutAction", entityName: SWITCH }, 10000);
  wait(2500);
  on(1, { verb: "charge" }, 10000);
  at(1, DOOR);
  on(1, { verb: "use", className: "LF_BreachArmAction", entityName: DOOR }, 10000);
  waitLog(/\[LFDebug:Reserve\] outer door \S+ is open/, 60000);

  // 6. The vault: the drill (a jam stops it; the row is used again until it opens).
  holdDrill();
  at(1, VAULT);
  // Pressing the row again while the drill runs stops it: press once, then wait until the vault opens or the drill
  // stops on its own (a jam), and only then press again.
  const drillStops = () => (serverLog().match(/drilling reserve_vault by \S+ (?:stopped|jammed)|drill jammed/gi) || []).length;
  for (let i = 0; i < 3 && !/VAULT_OPEN, phase CARRY/.test(serverLog()); i++) {
    const stopsBefore = drillStops();
    on(1, { verb: "use", className: "LF_BankRobAction", entityName: VAULT }, 10000);
    const t0 = Date.now();
    while (Date.now() - t0 < 150000 && !/VAULT_OPEN, phase CARRY/.test(serverLog()) && drillStops() === stopsBefore) wait(3000);
  }

  // 7. The boxes: the truck is set once beside the outer door (moving a truck among people knocks them down), then each box
  // is hoisted two-handed from its spot and carried back to the door to load. The drill goes back in its slot first.
  if (/held=1/.test(String(on(1, { verb: "quickslot", words: ["drill"] }, 10000).detail))) {
    on(1, { verb: "quickslot", words: ["drill", "press"] }, 10000);
    wait(3000);
  }
  at(1, DOOR);
  on(1, { verb: "addactors", words: ["truck"] }, 15000);
  wait(4000);
  // Each box is hoisted from the aisle in front of the rack, where a player stands (`stand` at the vault puts the
  // character on that floor), and `use` takes the nearest box still on the rack. Never `stand` at a box slot: the rack
  // leaves no clear spot beside a slot, so stand falls back to a spot in the air at the box's own height and wedges the
  // character into the shelf, up to 2 m over the floor; box 3 then refused the hoist (#5950).
  for (let i = 0; i < BOX_SLOTS.length; i++) {
    at(1, VAULT);
    on(1, { verb: "look" }, 10000);
    on(1, { verb: "use", className: "LF_ShoulderHoistAction" }, 10000);
    wait(2500);
    at(1, DOOR); // back to the same spot by the door: the truck stands beside it
    on(1, { verb: "use", className: "LF_VehicleLoadAction" }, 10000);
    wait(2500);
  }
  waitLog(/BOXES_LOADED, phase ESCAPE/, 10000);

  // 8. The getaway: the truck out past the radius (the stand-in for the drive); the server's watch ends the run.
  on(1, { verb: "addactors", words: ["truckaway", "400"] }, 15000);
  waitLog(/reserve story noted|ended ESCAPED/, 20000);
  wait(3000);

  // 9. The money: at the still barn, 536 m from the vault, the truck pulls up and one box comes out of its trunk
  // (`truckhere` and `unbox` stand in for the drive and the inventory screen). Set down there, it opens for
  // $10,000 in marked notes, and the barn's station washes them (a 90 s batch of world time).
  at(1, STILL, 60000);
  on(1, { verb: "addactors", words: ["truckhere"] }, 15000);
  wait(4000);
  on(1, { verb: "addactors", words: ["unbox"] }, 15000);
  wait(2500);
  on(1, { verb: "look" }, 10000);
  on(1, { verb: "use", className: "LF_ReserveCashBoxOpenAction" }, 10000);
  waitLog(/cash box opened by/, 10000);
  at(1, STILL);
  on(1, { verb: "use", className: "LF_LaunderStationAction", entityName: STILL }, 10000);
  if (waitLog(/\[LFDebug:Laundering\] station \S+ loaded by/, 10000)) {
    wait(100000); // the pack's batch is 90 s of world time
    on(1, { verb: "use", className: "LF_LaunderStationAction", entityName: STILL }, 10000);
    waitLog(/\[LFDebug:Laundering\] station \S+: \S+ took/, 10000);
  }
  on(1, { verb: "addactors", words: ["clear"] }, 15000);

  const parsed = readReserveLog(serverLog());
  const rows = judgeReserveLog(parsed);
  if (!gangOk) rows.unshift({ id: "gang", group: "reached", ok: false, what: "client 1 founds a gang", got: `${state(1).org}` });
  for (const r of rows) console.log(`${r.ok ? "PASS" : r.group === "followup" ? "NOTE" : "FAIL"}  ${r.group}/${r.id}: ${r.what} (${r.got})`);
  const counted = rows.filter((r) => r.group !== "followup");
  const failed = counted.filter((r) => !r.ok);
  const runFailed = failed.filter((r) => r.group === "run");
  const bad = failed.some((r) => r.group === "reached") || (strict && runFailed.length > 0);
  console.log(`SUMMARY reserve-run ${bad ? "fail" : "ok"} passed=${counted.length - failed.length}/${counted.length}${strict ? " strict" : ""}${failed.length ? ` failed=${failed.map((r) => r.id).join(",")}` : ""}`);
  return bad ? 1 : 0;
}

export default {
  name: "reserve-run",
  usage: "reserve-run [--strict] [--selftest]   (up --mission island --clients 2)",
  run: () => runReserveRun(),
};
