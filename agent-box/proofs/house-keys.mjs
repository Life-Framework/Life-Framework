import { spawnSync } from "node:child_process";
import { readFileSync } from "node:fs";
import { join } from "node:path";
import { ROOT, arrive, clientBox, newestLog, parseState, readSession, sessionDir, sessionPaths } from "../session.mjs";

// #5318 (HO-16): the house-key loop as players play it, on the real island (two clients, a third joins late, one real restart):
//   node agent-box/session.mjs up --mission island --clients 2 --profile lowspec --hold 20 --wait
//   node agent-box/harness.mjs proof house-keys           (or: node agent-box/session.mjs house-keys)
//   node agent-box/session.mjs down
// A buys house sp-b01 at its sign and locks it there ("Lock house"), cuts a spare key at the sign ("Cut a spare key"),
// holds it and gives it to B with "Give item". B (a stranger before that) is refused the door; with the key B opens it.
// Client 3 (a stranger who joins after the give) is refused. Then `session restart` (the real shutdown save and a fresh
// boot): the lock still holds for the stranger, B's key still opens the door, and A (the owner) still does.
// Every verdict reads what the CLIENT draws (`seen`: the house sign, the house lock, the door state), not the server's word.
const SIGN = "HomeSign_saint_philippe_sp_b01";
const MARKER = "Home_saint_philippe_sp_b01";
const HOUSE_CASH = 20000; // the house costs 13000 (LF_Property_Homes_SaintPhilippe.conf), a spare key 50
const SPARE_FEE = 50;
const SIDES = { 1: "e", 2: "w", 3: "n" };

// One token's value from a `seen`/`state` line: the text up to the next space.
export function token(line, name) {
  const m = new RegExp(`(?:^|\\s)${name}=(\\S*)`).exec(String(line ?? ""));
  return m ? m[1] : null;
}

// The nearest door's state from a `seen` line (`doors=Prefab:d=0.6:state=0|...`), or null with no door in range.
export function nearestDoorState(line) {
  const first = String(token(line, "doors") ?? "none").split("|")[0];
  const m = /state=(-?[\d.]+)/.exec(first);
  return m ? Number(m[1]) : null;
}

// The `house=<id>:owned=O:locked=L` token as {owned, locked} (strings), or null.
export function houseOf(line) {
  const m = /:owned=(\d):locked=(\d)/.exec(String(token(line, "house") ?? ""));
  return m ? { owned: m[1], locked: m[2] } : null;
}

// A door counts as open once its state moved off shut.
export function isOpen(state) {
  return state !== null && Math.abs(state) > 0.1;
}

// A new character wakes in a first-spawn bed (LF_HospitalWake: a loiter of up to 20 s that starts about a second
// after the body spawns). While it loiters the vanilla door action is hidden from it (SCR_DoorUserAction
// CanBeShownScript), so a late joiner that knocks mid-wake reads `cannot_show`, not the lock (#5819).
// From the client's own log: "none" (no wake started), "waking", or "awake" (the last wake ended).
const WAKE_START = /\[LFDebug:Respawn\] waking in hospital/g;
const WAKE_END = /\[LFDebug:Respawn\] (got up on the floor|stepped from|the waking body was moved|the get-out-of-bed animation did not start)/g;
export function wakeState(text) {
  const last = (re) => {
    let at = -1;
    for (const m of String(text ?? "").matchAll(re)) at = m.index;
    return at;
  };
  const start = last(WAKE_START);
  if (start < 0) return "none";
  return last(WAKE_END) > start ? "awake" : "waking";
}

export function selftestHouseKeys() {
  const f = [];
  const woke = "[LFDebug:Respawn] waking in hospital: bill 0 (#0), animation 7\n[LFDebug:Respawn] lying in the hospital bed\n";
  if (wakeState("") !== "none") f.push("wakeState none");
  if (wakeState(woke) !== "waking") f.push("wakeState waking");
  if (wakeState(`${woke}[LFDebug:Respawn] got up on the floor beside the bed at <1,2,3> (floor 2)\n`) !== "awake") f.push("wakeState awake");
  if (wakeState(`${woke}[LFDebug:Respawn] the waking body was moved away from its bed; the wake ends there\n${woke}`) !== "waking") f.push("wakeState second wake");
  const line = "me=CIVILIAN/0/0 cash=9000 doors=Door_Village_E_A_LEFT_INT_ST_M1:d=0.6:state=0.98|Door_B:d=3:state=0 housesign=x:sold=1 house=saint-philippe.home.sp-b01:owned=1:locked=1";
  if (nearestDoorState(line) !== 0.98) f.push("nearestDoorState");
  if (nearestDoorState("doors=none") !== null) f.push("no door");
  if (JSON.stringify(houseOf(line)) !== JSON.stringify({ owned: "1", locked: "1" })) f.push("houseOf");
  if (houseOf("house=none") !== null) f.push("houseOf none");
  if (!isOpen(-0.41) || !isOpen(0.98) || isOpen(0) || isOpen(null)) f.push("isOpen");
  return f;
}

async function runHouseKeys(args) {
  if (args.includes("--selftest")) {
    const f = selftestHouseKeys();
    console.log(f.length ? `house-keys selftest FAIL: ${f.join("; ")}` : "house-keys selftest ok");
    return f.length ? 1 : 0;
  }
  const h = await import("../harness.mjs");
  const dir = sessionDir();
  const on = (n, spec, timeout) => {
    h.setBoxes([clientBox(dir, n)]);
    const r = h.sendCommand(spec, timeout);
    console.log(`client ${n}: ${r.line.replace(/^\d+ /, "")} -> ${r.status} ${String(r.detail).slice(0, 220)}`);
    return r;
  };
  const wait = (ms) => Atomics.wait(new Int32Array(new SharedArrayBuffer(4)), 0, 0, ms);
  const fails = [];
  const step = (name, ok, detail) => {
    console.log(`${ok ? "PASS" : "FAIL"}  ${name}: ${detail}`);
    if (!ok) fails.push(`${name}: ${detail}`);
    return ok;
  };
  const stateOf = (n) => parseState(on(n, { verb: "state" }, 10000).detail);
  const seen = (n, radius = 12) => on(n, { verb: "seen", radius }, 10000).detail;
  const clientLog = (n) => {
    const f = newestLog(sessionPaths(dir, n).clients[n - 1].logs);
    return f ? readFileSync(f, "utf8") : "";
  };
  const isOk = (r) => r.status === "ok";
  // Polls a client until the judge is happy or the budget runs out.
  const until = (n, read, judge, budgetMs = 15000) => {
    const t0 = Date.now();
    let v = read(n);
    while (!judge(v) && Date.now() - t0 < budgetMs) {
      wait(1500);
      v = read(n);
    }
    return v;
  };
  // Beside the house's lockable exterior door, found by its lock component (`LockDoor_<name>`), not the interior door that
  // stands nearest the marker and that the house lock does not gate.
  const atMarker = (n) => {
    on(n, { verb: "stand", entityName: `LockDoor_${MARKER}`, side: SIDES[n] });
    wait(2500);
  };
  // Client n walks up to the house's nearest door and uses it. Returns { before, after, opened }; an opened door is shut
  // again, so the next player starts from the same door.
  const doorOf = (n) => nearestDoorState(seen(n));
  // Polls until the nearest door reads open (want true) or shut (want false); the swing takes a moment.
  const doorIs = (n, want, budgetMs = 6000) => {
    const t0 = Date.now();
    let s = doorOf(n);
    while (isOpen(s) !== want && Date.now() - t0 < budgetMs) {
      wait(1000);
      s = doorOf(n);
    }
    return s;
  };
  // The server's word on a refusal: the locked-door warnings in its newest log (a door state alone cannot tell a refused
  // door from one still swinging).
  const serverText = () => {
    const f = newestLog(join(readSession(dir).serverProfile, "logs"));
    return f ? readFileSync(f, "utf8") : "";
  };
  const refusals = () => (serverText().match(/locked door refused on the server|door of a locked building refused on the server/g) ?? []).length;
  const serverLogHas = (re) => re.test(serverText());
  const knock = (n) => {
    atMarker(n);
    let before = doorOf(n);
    for (let i = 0; i < 2 && isOpen(before); i++) {
      // A door left open by an earlier player: shut it first (a locked house refuses nobody who may already be inside).
      on(n, { verb: "use", className: "SCR_DoorUserAction" }, 10000);
      before = doorIs(n, false);
    }
    const refusedBefore = refusals();
    const use = on(n, { verb: "use", className: "SCR_DoorUserAction" }, 10000);
    const after = doorIs(n, true, 5000);
    // A refusal is the server's warning or the client's own (the prompt greys out with the lock's reason, so the
    // client never sends the open): both are what the player meets.
    const clientRefused = use.status !== "ok" && /cannot_perform/.test(String(use.detail)) ? 1 : 0;
    const refused = refusals() - refusedBefore + clientRefused;
    const opened = !isOpen(before) && isOpen(after);
    if (opened) {
      on(n, { verb: "use", className: "SCR_DoorUserAction" }, 10000);
      doorIs(n, false);
    }
    return { before, after, opened, refused, use: `${use.status} ${use.detail}` };
  };

  // 0. Both arrive; A carries the price of the house.
  for (const n of [1, 2]) arrive(on, n, wait);
  wait(8000);
  const a = stateOf(1);
  const b = stateOf(2);
  const idB = Number(b.player);
  if (!step("two players", Number.isFinite(idB) && idB > 0 && a.player !== b.player, `A player=${a.player}, B player=${b.player}`)) return summary(1);
  on(1, { verb: "resetplayer", cash: HOUSE_CASH, keepInventory: true }, 10000);
  wait(1500);

  // 1. A buys the house at its sign: the sign reads sold, the house reads owned and (still) open.
  on(1, { verb: "stand", entityName: SIGN });
  wait(2500);
  on(1, { verb: "use", className: "LF_HouseSaleBuyAction", entityName: SIGN }, 10000);
  const bought = until(1, (n) => seen(n, 30), (l) => token(l, "housesign")?.includes("sold=1") && houseOf(l)?.owned === "1");
  step("A bought the house", token(bought, "housesign")?.includes("sold=1") === true && houseOf(bought)?.owned === "1", `housesign=${token(bought, "housesign")} house=${token(bought, "house")}`);

  // 2. A locks it at the sign; B reads the lock on B's own copy.
  // A new owner's house may come locked or open; one press of the sign's lock action flips it, so read first.
  let lockUse = { status: "skipped" };
  let lockedA = seen(1, 30);
  console.log(`house after the purchase: ${token(lockedA, "house")}`);
  for (let i = 0; i < 2 && houseOf(lockedA)?.locked !== "1"; i++) {
    lockUse = on(1, { verb: "use", className: "LF_HouseSignLockAction", entityName: SIGN }, 10000);
    lockedA = until(1, (n) => seen(n, 30), (l) => houseOf(l)?.locked === "1", 6000);
  }
  step("A locked the house at the sign", houseOf(lockedA)?.locked === "1", `last use ${lockUse.status}; house=${token(lockedA, "house")}`);
  on(2, { verb: "stand", entityName: SIGN, side: "w" });
  wait(2500);
  const lockedB = until(2, (n) => seen(n, 30), (l) => houseOf(l)?.locked === "1");
  step("B's client reads the house locked", houseOf(lockedB)?.locked === "1", `house=${token(lockedB, "house")}`);

  // 3. B, a stranger, is refused the door.
  const strangerB = knock(2);
  step("B (no key) is refused the locked door", !strangerB.opened && strangerB.refused >= 1, `door state ${strangerB.before} -> ${strangerB.after}, ${strangerB.refused} server refusal(s)`);
  const noKeyB = on(2, { verb: "hold", item: "HouseKey" }, 10000);
  step("B carries no house key yet", noKeyB.status !== "ok", `hold ${noKeyB.status} ${noKeyB.detail}`);

  // 4. A cuts a spare key at the sign: the fee leaves A's pocket, the sign counts one out.
  on(1, { verb: "stand", entityName: SIGN });
  wait(2500);
  // The fee comes through the wallet: carried cash first, else the bank, so the proof watches the sum.
  const funds = (n) => {
    const s = stateOf(n);
    return Number(s.cash) + Number(s.bank);
  };
  const cashBefore = funds(1);
  const cut = on(1, { verb: "use", className: "LF_HouseSignSpareKeyAction", entityName: SIGN }, 10000);
  wait(2500);
  const cashAfter = funds(1);
  step("A cut a spare key", isOk(cut) && cashBefore - cashAfter === SPARE_FEE, `use ${cut.status}; cash ${cashBefore} -> ${cashAfter} (fee ${SPARE_FEE})`);

  // 5. A holds a house key and gives it to B with "Give item" (stand at B first).
  const held = on(1, { verb: "hold", item: "HouseKey" }, 10000);
  step("A holds a house key", isOk(held) && /held/.test(held.detail), held.detail);
  on(1, { verb: "stand", entityName: `Player${idB}` });
  wait(2500);
  // The teleport to B can put the gadget back in its slot: take the key in hand again where the give happens.
  on(1, { verb: "hold", item: "HouseKey" }, 10000);
  wait(1500);
  const give = on(1, { verb: "use", className: "LF_GiveItemAction", entityName: `Player${idB}` }, 10000);
  wait(3000);
  const gaveLine = /gave \S*HouseKeyItem\S* to player/;
  step("A gave the key to B", isOk(give) && serverLogHas(gaveLine), `use ${give.status}; server log 'gave ... HouseKeyItem ... to player': ${serverLogHas(gaveLine)}`);
  // B's client learns of the new key a moment after the server moved it: poll the hold until it finds the key.
  const giveAt = Date.now();
  let heldB = on(2, { verb: "hold", item: "HouseKey" }, 10000);
  for (let i = 0; i < 6 && !isOk(heldB); i++) {
    wait(2000);
    heldB = on(2, { verb: "hold", item: "HouseKey" }, 10000);
  }
  step("B carries the house key", isOk(heldB), `hold ${heldB.status} ${heldB.detail} after ${((Date.now() - giveAt) / 1000).toFixed(1)} s`);

  // 6. B (key holder) opens the door; A (owner) still does.
  const keyB = knock(2);
  step("B (with the key) opens the locked door", keyB.opened && keyB.refused === 0, `door state ${keyB.before} -> ${keyB.after}, ${keyB.refused} refusal(s)`);
  const ownerA = knock(1);
  step("A (owner) opens the locked door", ownerA.opened && ownerA.refused === 0, `door state ${ownerA.before} -> ${ownerA.after}, ${ownerA.refused} refusal(s)`);

  // 7. A third character joins and is refused.
  const joined = spawnSync(process.execPath, [join(ROOT, "tools", "cli.mjs"), "session", "join", "3"], { windowsHide: true, stdio: "inherit" });
  let strangerC = null;
  let wakeC = "";
  if (joined.status === 0) {
    // `session join` returns once the server logs the join; the new client's harness can still be loading and answer
    // `no_session`, which made `arrive` skip the quiz and the sign-up (#5819). Wait for the arrival screen first.
    until(3, (n) => on(n, { verb: "ui" }, 10000), (r) => r.status === "ok" && /QuizOption0Button|SignButton/.test(r.detail), 60000);
    arrive(on, 3, wait);
    // Knock once the new body is out of its first-spawn bed: a wake that has not started 8 s after signing never
    // will; one that has runs to its end (at most 20 s).
    const signedAt = Date.now();
    let woke = wakeState(clientLog(3));
    while ((woke === "waking" || (woke === "none" && Date.now() - signedAt < 8000)) && Date.now() - signedAt < 30000) {
      wait(1000);
      woke = wakeState(clientLog(3));
    }
    wakeC = `bed wake ${woke} after ${((Date.now() - signedAt) / 1000).toFixed(1)} s`;
    console.log(`client 3: ${wakeC}`);
    strangerC = knock(3);
  }
  step("a third character (no key) is refused", joined.status === 0 && strangerC && !strangerC.opened && strangerC.refused >= 1, joined.status === 0 ? `door state ${strangerC.before} -> ${strangerC.after}, ${strangerC.refused} refusal(s), use ${strangerC.use}; ${wakeC}` : `session join 3 exited ${joined.status}`);

  // 8. The real restart: the lock and B's key must hold.
  const boot = spawnSync(process.execPath, [join(ROOT, "tools", "cli.mjs"), "session", "restart"], { encoding: "utf8", windowsHide: true, env: { ...process.env, LF_SESSION_ROUTED: "1" }, timeout: 420000 });
  process.stdout.write(boot.stdout ?? "");
  if (!step("session restart", boot.status === 0, `exited ${boot.status}`)) return summary(1);
  wait(10000);
  on(2, { verb: "stand", entityName: SIGN, side: "w" });
  wait(2500);
  const afterLock = until(2, (n) => seen(n, 30), (l) => houseOf(l)?.owned === "1", 30000);
  step("after the restart the house is still A's and locked", houseOf(afterLock)?.owned === "1" && houseOf(afterLock)?.locked === "1", `house=${token(afterLock, "house")}`);
  const heldAfter = on(2, { verb: "hold", item: "HouseKey" }, 10000);
  step("after the restart B still carries the key", isOk(heldAfter), `hold ${heldAfter.status} ${heldAfter.detail}`);
  const keyBAfter = knock(2);
  step("after the restart B's key still opens the door", keyBAfter.opened && keyBAfter.refused === 0, `door state ${keyBAfter.before} -> ${keyBAfter.after}`);
  const ownerAAfter = knock(1);
  step("after the restart A (owner) still opens the door", ownerAAfter.opened, `door state ${ownerAAfter.before} -> ${ownerAAfter.after}`);
  const serverHouseLines = clientLog(1).split("\n").filter((l) => /\[LFDebug:(HouseKeys|Houses|HouseSale)\]/.test(l)).length;
  console.log(`client 1 log carries ${serverHouseLines} house debug line(s)`);
  return summary(fails.length ? 1 : 0);

  function summary(code) {
    console.log(`SUMMARY house-keys ${code === 0 ? "ok" : "fail"} ${fails.length} failure(s)${fails.length ? `: ${fails[0]}` : ""}`);
    return code;
  }
}

export default {
  name: "house-keys",
  usage: "house-keys [--selftest]   (up --mission island --clients 2 --profile lowspec --hold 20 --wait; it joins client 3 and runs one real restart)",
  run: ({ args = [] } = {}) => runHouseKeys(args),
};
