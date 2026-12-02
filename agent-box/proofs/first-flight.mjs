import { openKit, selftestKit } from "./_island-kit.mjs";

// proof first-flight (#5295, WW-17, epic #4142): the helicopter climb end to end on Everon, in two phases around a
// restart (`session.mjs restart` saves, stops, loads, rejoins):
//   node agent-box/session.mjs up --mission island --profile full --wait
//   node agent-box/session.mjs first-flight --phase fly      license, $14,000 buy, landings, hangar store
//   node agent-box/session.mjs restart
//   node agent-box/session.mjs first-flight --phase back     the hangar listing after the restart, take it out again
//   node agent-box/session.mjs pull <dir> ; node agent-box/session.mjs down
// What is real and what is a stand-in (said here and in the PR, never hidden):
//   real     the desk's $750 booking and the written sheet (the sheet's own buttons), the hangar's buy, take out and
//            put away server functions (`heli buy|takeout|putaway`: LF_HangarPad, the rows' own reach check), the
//            $14,000 charge, the landing rule (LF_LandingRule reading the seated pilot), the hangar save.
//   real     the desk's "Take the trainer out" row (LF_FlightTrainer), the four gates judged by the server's gate
//            tick off the seated pilot's helicopter, the pilot license those gates grant, the trainer sent back.
//   stand-in a session cannot fly: `heli hover` holds the helicopter at a point (re-set every 100 ms) and `heli fly`
//            sets it at a height or on the ground, like `truckcheck` sets the lent truck: a teleport, not a flight.
//            The town and hangar legs hold every climb with `heli hover` (climbWords): an engine-off airframe set
//            once in the air falls and crashes before the next step (#5954).
// The town pad legs need the two Saint-Philippe landing pads (WW-16); with none placed they print SKIP, not PASS.
const DESK = process.env.FLIGHT_DESK ?? "Fit_airfield_desk_airfield_school_flight_desk";
const HANGAR = process.env.HANGAR_PAD ?? "Fit_airfield_apron_airfield_apron_hangar_pad";
const FEE = 750;
const PRICE = 14000;
// The written sheet's answer key (LF_FlightCheck.CorrectAnswers), 0 based choices.
export const ANSWERS = [1, 0, 2, 1, 0];

// Pure: the bool a `heli allow` answer carries ("town=1" or "town=true").
export function flag(text, key) {
  const m = new RegExp(`${key}=(\\w+)`).exec(String(text ?? ""));
  return !!m && /^(1|true)$/i.test(m[1]);
}

// Pure: `heli pads` answer "pads=2 4400,10600;4000,10300;" -> [[x, z], ...].
export function parsePads(detail) {
  const m = /pads=(\d+)\s*(.*)$/.exec(String(detail ?? ""));
  if (!m) return [];
  return m[2].split(";").filter((s) => /,/.test(s)).map((s) => s.split(",").map(Number)).filter((p) => p.length === 2 && p.every(Number.isFinite));
}

// Pure: `heli gates` answer "gates=4 0:10,20;1:30,40;..." -> [[order, x, z], ...].
export function parseGates(detail) {
  const m = /gates=(\d+)\s*(.*)$/.exec(String(detail ?? ""));
  if (!m) return [];
  return m[2].split(";").map((s) => /^(\d+):(-?[\d.]+),(-?[\d.]+)$/.exec(s.trim())).filter(Boolean).map((g) => [Number(g[1]), Number(g[2]), Number(g[3])]);
}

// Pure: the gate tick logged that gate `order` was met with this answer.
export function gateLog(log, order, answer) {
  return String(log).split("\n").some((l) => l.includes("[LFDebug:License]") && l.includes(`flight check gate ${order}:`) && l.includes(answer));
}

// Pure: how many log lines of a feature carry a phrase.
export function countLog(log, feature, phrase) {
  return String(log).split("\n").filter((l) => l.includes(`[LFDebug:${feature}]`) && l.includes(phrase)).length;
}

// The helicopter on a transit leg is HELD at CLIMB_M, never set there once: an engine-off airframe set 40 m up at rest
// free-falls in about 3 s, and the harness answers a step 2 to 4 s apart, so a one-off `heli fly ... 40` crashed it
// into the town and downed the pilot (#5954). The hold outlasts any gap between steps; the next `heli hover` replaces
// it (LF_HeliHover.Start stops the old hold first), so the set-down is a short hover on the skids, never `heli fly`
// (which would be pulled back up by a hold still running).
export const CLIMB_M = 40;
export const CLIMB_HOLD_MS = 30000;
export const SETDOWN_HOLD_MS = 600;

// Pure: the `heli` words that hold the helicopter CLIMB_M over x,z until the next hover replaces the hold.
export function climbWords(x, z) {
  return ["hover", String(x), String(z), String(CLIMB_M), String(CLIMB_HOLD_MS)];
}

// Pure: the `heli` words that set it down on the skids at x,z (replacing any climb hold), then let go.
export function setDownWords(x, z) {
  return ["hover", String(x), String(z), "0", String(SETDOWN_HOLD_MS)];
}

export function selftest() {
  const f = selftestKit();
  const climb = climbWords(10, 20);
  if (climb[0] !== "hover" || Number(climb[3]) !== CLIMB_M || Number(climb[4]) < 10000) f.push("a climb is a long hover hold, not a one-off fly (#5954)");
  const down = setDownWords(10, 20);
  if (down[0] !== "hover" || Number(down[3]) >= 1 || Number(down[4]) > 1000) f.push("a set-down is a short hover on the skids that replaces the climb hold");
  if (!flag("town=1 nearpad=0 allowed=0", "town")) f.push("town=1 reads true");
  if (flag("town=1 nearpad=0 allowed=0", "nearpad")) f.push("nearpad=0 reads false");
  if (!flag("town=true nearpad=false allowed=false", "town")) f.push("town=true reads true");
  const pads = parsePads("pads=2 4400,10600;4000,10300;");
  if (pads.length !== 2 || pads[1][0] !== 4000) f.push("pads parse");
  if (parsePads("pads=0 ").length !== 0) f.push("no pads parse");
  if (countLog("[LFDebug:Hangar] sold x\n[LFDebug:Hangar] took y\nnoise", "Hangar", "sold") !== 1) f.push("countLog");
  if (ANSWERS.length !== 5) f.push("five answers");
  const g = parseGates("gates=2 0:4400,10600;3:-12.5,7;");
  if (g.length !== 2 || g[1][0] !== 3 || g[1][1] !== -12.5) f.push("gates parse");
  if (parseGates("gates=0 ").length !== 0) f.push("no gates parse");
  if (!gateLog("[LFDebug:License] flight check gate 3: u met it, the check says PASSED", 3, "PASSED")) f.push("gateLog hit");
  if (gateLog("[LFDebug:License] flight check gate 2: u met it, the check says GATE_OK", 3, "PASSED")) f.push("gateLog miss");
  return f;
}

const kv = (detail) => Object.fromEntries(String(detail ?? "").split(/\s+/).filter((p) => p.includes("=")).map((p) => [p.slice(0, p.indexOf("=")), p.slice(p.indexOf("=") + 1)]));

async function run(args) {
  if (args.includes("--selftest")) {
    const f = selftest();
    for (const x of f) console.log(`FAIL  ${x}`);
    console.log(f.length ? "first-flight selftest: FAIL" : "first-flight selftest: PASS");
    return f.length ? 1 : 0;
  }
  const pi = args.indexOf("--phase");
  const phase = pi >= 0 ? args[pi + 1] : "fly";
  const k = await openKit("first-flight", { arriveFirst: phase === "fly" || phase === "store" });
  const { on, wait, step, state, shot, serverLog } = k;
  const heli = (...words) => on({ verb: "heli", words }, 15000);
  const climb = (x, z) => heli(...climbWords(x, z));
  const setDown = (x, z) => heli(...setDownWords(x, z));
  const worth = () => Number(state().cash || 0) + Number(state().bank || 0);
  const logSince = (mark) => serverLog().slice(mark);
  // A helicopter just handed out on the pad takes a few seconds to stand there: ask again (as enterWhenThere in drive-proof does).
  const sitDown = () => {
    let r;
    for (let i = 0; i < 6; i++) {
      r = on({ verb: "vehicle", words: ["enter", "driver", "r=40", "veh_UH1H"] }, 15000);
      if (r.status === "ok") break;
      wait(2000);
    }
    return r;
  };

  if (phase === "back") {
    // After the restart: the helicopter is in the hangar's listing, and comes out again on the pad.
    wait(2000);
    on({ verb: "stand", entityName: HANGAR });
    wait(2500);
    const list = heli("list");
    const d = kv(list.detail);
    step("9 after the restart the hangar lists the helicopter", list.status === "ok" && !!d.stored && d.stored !== "none", `${list.detail}`);
    const out = heli("takeout");
    step("10 it comes out on the pad again", /takeout done/.test(String(out.detail)) && /vehicle=\S+/.test(String(out.detail)), `${out.detail}`);
    wait(2500);
    const after = kv(heli("list").detail);
    step("10b one helicopter stands in the world, none stored", after.inworld === "1" && after.stored === "none", JSON.stringify(after));
    const seat = sitDown();
    step("11 the owner sits in the pilot seat of the helicopter taken out", seat.status === "ok", `${seat.status} ${seat.detail}`);
    shot("first_flight_after_restart");
    return k.finish();
  }

  if (phase === "store") {
    // The shortest road to `back`: hour 20, the $14,000 buy, the helicopter left stored in the hangar. No license
    // sheet, no flying and no pad leg (the pad leg is `--phase fly`), so a restart can follow at once.
    on({ verb: "checkpoint", words: ["20"] }, 20000);
    wait(3000);
    const s0 = state();
    step("s0 checkpoint 20 leaves the account the price", worth() >= PRICE, `cash=${s0.cash} bank=${s0.bank} org=${s0.org}`);
    // The license is a stand-in here (`licence PILOT`, the dev gate); `--phase fly` earns it at the desk.
    const lic = on({ verb: "licence", name: "PILOT" }, 15000);
    wait(2000);
    step("s0b the pilot license is held (dev grant)", lic.status === "ok", `${lic.status} ${lic.detail}`);
    on({ verb: "stand", entityName: HANGAR, words: ["e3"] });
    wait(2500);
    const before = worth();
    const buy = heli("buy");
    wait(2500);
    step("s1 the hangar sells the UH-1H for $14,000", /buy done/.test(String(buy.detail)) && before - worth() === PRICE, `${buy.detail}; account ${before} -> ${worth()}`);
    const stored = kv(heli("list").detail);
    step("s2 it is stored in the hangar, nothing in the world", !!stored.stored && stored.stored !== "none" && stored.inworld === "0", JSON.stringify(stored));
    console.log(`Now: node agent-box/session.mjs pull <dir>, then node agent-box/session.mjs restart, then first-flight --phase back (stored id ${stored.stored}).`);
    return k.finish();
  }

  // --- phase fly ---
  on({ verb: "checkpoint", words: ["20"] }, 20000);
  wait(3000);
  const start = state();
  const money0 = worth();
    step("0 the account holds the fee and the price", money0 >= FEE + PRICE, `cash=${start.cash} bank=${start.bank}`);

  // 1 the desk: the $750 booking and the written sheet, pressed the way a player does.
  on({ verb: "stand", entityName: DESK, words: ["n2"] });
  wait(2500);
  let mark = serverLog().length;
  const book = on({ verb: "use", className: "LF_FlightCheckDeskAction", entityName: DESK }, 15000);
  wait(2500);
  const moneyBooked = worth();
  step("1 the desk takes the $750 fee", book.status === "ok" && money0 - moneyBooked === FEE && countLog(logSince(mark), "License", "paid 750 and sits the written sheet") === 1, `${book.status}; cash plus bank ${money0} -> ${moneyBooked}`);
  const sheet = on({ verb: "flightsheet", words: ["state"] });
  step("1b the written sheet is on screen", /open:/.test(String(sheet.detail)), String(sheet.detail));
  shot("first_flight_sheet");
  for (const a of ANSWERS) {
    on({ verb: "click", widget: `FlightSheetChoice${a}` });
    wait(900);
  }
  wait(1500);
  step("1c all five answers are right: the check flight opens", countLog(logSince(mark), "License", "passed the written sheet and starts the flight") === 1, "[LFDebug:License] passed the written sheet");

  // 2 the check flight in the school trainer: the desk's "Take the trainer out", then the four gates.
  mark = serverLog().length;
  const lend = on({ verb: "use", className: "LF_FlightTrainerAction", entityName: DESK }, 15000);
  wait(3500);
  step("2 the desk lends the school trainer on the hangar pad", lend.status === "ok" && countLog(logSince(mark), "License", "trainer out:") === 1, `${lend.status} ${lend.detail}`);
  const trainerSeat = sitDown();
  const ts = kv(on({ verb: "vehicle", words: ["state"] }).detail);
  step("2a the student sits in the trainer's pilot seat", trainerSeat.status === "ok" && ts.seat === "pilot", `${trainerSeat.status} ${trainerSeat.detail} seat=${ts.seat}`);
  shot("first_flight_trainer");
  const gates = parseGates(heli("gates").detail);
  step("2b the four check-flight markers stand on the apron", gates.length === 4, JSON.stringify(gates));
  const pad = kv(heli("state").detail);
  const [px, , pz] = String(pad.pos ?? "0,0,0").split(",").map(Number);
  if (gates.length === 4) {
    mark = serverLog().length;
    heli("hover", String(px), String(pz), "10", "1500");
    wait(2000);
    step("2c gate 1: lift off", gateLog(logSince(mark), 0, "GATE_OK"), "flight check gate 0 ... GATE_OK");
    const [, g1x, g1z] = gates[1];
    mark = serverLog().length;
    heli("hover", String(g1x), String(g1z), "8", "4500");
    wait(5000);
    step("2d gate 2: hover 3 s at the marker", gateLog(logSince(mark), 1, "GATE_OK"), "flight check gate 1 ... GATE_OK");
    const [, g2x, g2z] = gates[2];
    mark = serverLog().length;
    heli("hover", String(g2x), String(g2z), "15", "1500");
    wait(2000);
    step("2e gate 3: cross the marker", gateLog(logSince(mark), 2, "GATE_OK"), "flight check gate 2 ... GATE_OK");
    const [, g3x, g3z] = gates[3];
    mark = serverLog().length;
    heli("fly", String(g3x), String(g3z), "0");
    wait(4000);
    const landed = logSince(mark);
    step("2f gate 4: land engine off, the pilot license is granted", gateLog(landed, 3, "PASSED") && countLog(landed, "License", "pilot license granted") === 1, "flight check gate 3 ... PASSED; pilot license granted");
    wait(6000);
    const back = kv(heli("trainer").detail);
    const afoot = on({ verb: "vehicle", words: ["state"] });
    step("2g the student is put out and the trainer goes back after the pass", back.out === "0" && countLog(logSince(mark), "License", "trainer is deleted") >= 1 && !/seat=pilot/.test(String(afoot.detail)), `${JSON.stringify(back)}; ${afoot.status} ${afoot.detail}`);
  }

  // 3 the hangar buy: the price leaves the account; the helicopter is owned.
  on({ verb: "stand", entityName: HANGAR, words: ["e3"] });
  wait(2500);
  const before = worth();
  mark = serverLog().length;
  const buy = heli("buy");
  wait(2500);
  const bought = kv(buy.detail);
  const after = worth();
  step("3 the hangar sells the UH-1H for $14,000", /buy done/.test(String(buy.detail)) && Number(bought.charged) === PRICE && before - after === PRICE, `${buy.detail}; account ${before} -> ${after}`);
  step("3b the buy is logged by the hangar", countLog(logSince(mark), "Hangar", "sold") === 1, "[LFDebug:Hangar] sold");
  const stored = kv(heli("list").detail);
  step("3c it is stored in the hangar, nothing in the world", !!stored.stored && stored.stored !== "none" && stored.inworld === "0", JSON.stringify(stored));

  // 4 take it out on the pad and sit in the pilot seat.
  const out = heli("takeout");
  wait(3500);
  step("4 take out puts it on the pad", /takeout done/.test(String(out.detail)), `${out.detail}`);
  const seat = sitDown();
  const st = kv(on({ verb: "vehicle", words: ["state"] }).detail);
  step("4b the owner sits in the pilot seat", seat.status === "ok" && st.seat === "pilot", `${seat.status} ${seat.detail} seat=${st.seat}`);
  shot("first_flight_on_the_pad");
  const home = kv(heli("state").detail);
  const [hx, , hz] = String(home.pos ?? "0,0,0").split(",").map(Number);

  // 5 the landing rule at the Saint-Philippe pads. A town landing off a pad is refused; on a pad it is allowed.
  const pads = parsePads(heli("pads").detail);
  let townPad = null;
  let offPad = null;
  for (const p of pads) {
    const here = heli("allow", String(p[0]), String(p[1]));
    if (!flag(here.detail, "town") || !flag(here.detail, "nearpad")) continue;
    for (const [dx, dz] of [[60, 0], [-60, 0], [0, 60], [0, -60], [90, 0], [-90, 0]]) {
      const there = heli("allow", String(p[0] + dx), String(p[1] + dz));
      if (flag(there.detail, "town") && !flag(there.detail, "nearpad")) {
        townPad = p;
        offPad = [p[0] + dx, p[1] + dz];
        break;
      }
    }
    if (townPad) break;
  }
  if (!townPad) {
    console.log(`SKIP  5 the town landing legs: no landing pad stands in a town zone (pads found: ${JSON.stringify(pads)}); the two Saint-Philippe pads (WW-16) are not in this build`);
  } else {
    mark = serverLog().length;
    climb(offPad[0], offPad[1]);
    wait(1800);
    setDown(offPad[0], offPad[1]);
    wait(2500);
    step("5 an off-pad town landing is refused", countLog(logSince(mark), "LandingRule", "refused: touchdown") >= 1, `${offPad}`);
    // The hold lives in the get-out ROWS (modded SCR_GetOutAction and SCR_JumpOutAction), so the proof asks the rows
    // (`heli exitrow`). The harness's `vehicle exit` is a script teleport out of the seat that never asks a row, and
    // `use SCR_GetOutAction` answers cannot_show to a seated pilot: neither says anything about the hold.
    wait(1000);
    const stuck = kv(heli("exitrow").detail);
    step("5b nobody gets out after the refused landing (every get-out row refuses)", Number(stuck.exitrows) >= 1 && stuck.refused === stuck.exitrows && Number(stuck.seatrows) >= 1 && stuck.mayexit === "0", JSON.stringify(stuck));
    mark = serverLog().length;
    climb(offPad[0], offPad[1]);
    wait(1800);
    climb(townPad[0], townPad[1]);
    wait(1800);
    setDown(townPad[0], townPad[1]);
    wait(2500);
    step("6 the pad landing is allowed and frees the helicopter", countLog(logSince(mark), "LandingRule", "released: helicopter landed at") >= 1 && countLog(logSince(mark), "LandingRule", "refused: touchdown") === 0, `pad ${townPad}`);
    const freed = kv(heli("exitrow").detail);
    // 6b judges the pilot's own seat rows (seatrows/seatrefused); the other seats' rows always refuse the pilot. On a
    // miss the detail carries what the vanilla get-out row also checks (speedsq over 17.36, agl over 3, switching):
    // with mayexit=1 the landing rule is not what holds the pilot (#5974).
    step("6b on the pad the pilot's get-out rows let them out again (other seats' rows stay out of reach)", Number(freed.seatrows) >= 1 && Number(freed.seatrefused) < Number(freed.seatrows) && freed.mayexit === "1", JSON.stringify(freed));
    shot("first_flight_town_pad");
    climb(townPad[0], townPad[1]);
    wait(1800);
  }

  // 7 back to the hangar pad (outside every town), set down, get out and put it away.
  climb(hx, hz);
  wait(1800);
  setDown(hx, hz);
  wait(2500);
  const gone = on({ verb: "vehicle", words: ["exit"] }, 15000);
  step("7 back at the hangar the pilot gets out", gone.status === "ok", `${gone.status} ${gone.detail}`);
  on({ verb: "stand", entityName: HANGAR, words: ["e3"] });
  wait(2500);
  mark = serverLog().length;
  const away = heli("putaway");
  wait(2500);
  step("8 the hangar stores it", /putaway done/.test(String(away.detail)) && countLog(logSince(mark), "Hangar", "put") >= 1, `${away.detail}`);
  const listed = kv(heli("list").detail);
  step("8b the listing names it", !!listed.stored && listed.stored !== "none" && listed.inworld === "0", JSON.stringify(listed));
  console.log(`Now: node agent-box/session.mjs pull <dir>, then node agent-box/session.mjs restart, then first-flight --phase back (stored id ${listed.stored}).`);
  return k.finish();
}

export default {
  name: "first-flight",
  usage: "first-flight --phase fly|store|back [--selftest]   (on `up --mission island --profile full`; `session.mjs restart` between the phases; `store` is checkpoint 20 plus the buy, without the check flight or the pad leg)",
  // A reset clears the pockets and the owned helicopter; phase back reads what phase fly left.
  noReset: true,
  run: (ctx) => run(ctx?.args ?? []),
};
