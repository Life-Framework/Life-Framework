import { mkdirSync, readFileSync } from "node:fs";
import { join } from "node:path";
import { ROOT, arrive, clientBox, parseState, sessionDir } from "../session.mjs";
import { graceOff } from "./_grace.mjs";
import { allServerLogs } from "./_island-kit.mjs";
import { armAndDraw } from "./fuel-robbery-proof.mjs";

// The Saint-Philippe bank vault robbery and the locker bank on the island (PR #3722, #3711), as the bank heist now plays
// (#5504 crew of 3 from one gang within 15 m, weapons in hand; #3748 two police on duty for the staff door; #5505 the
// $15,000 bag fills only at its home spot). Five clients on a dedicated server: 1, 2 and 3 are the crew, 4 and 5 are
// the officers (the police roster).
//   1. client 1 founds a gang at the registry desk, invites 2 and 3, who join; 4 and 5 clock in at the police desk;
//   2. the crew stands at the staff door with pistols drawn, but client 3 is sent away: a crew of 2 arms the door, the
//      server refuses ("crew of 2 from one organization, bank needs 3"), the door stays shut and no run starts;
//   3. client 3 comes back, drawn: client 1's charge on the staff door arms, the run starts, the door opens;
//   4. client 2 drills the vault (30 s): the vault swings open, the haul is ONE bag of 15,000 (marked notes) in the
//      vault room (not out of its room), and client 2 picks the bag up off the vault floor;
//   5. client 1 rents, opens and reopens the locker (storing an item is a UI drag the harness has no verb for;
//      LF_Test_LockerRoundtrip covers store and reopen).
//   tools\cli session up --mission island --profile full --clients 5 --roster 4,5
//   node agent-box/session.mjs island-vault-proof [--name <shot prefix>]
//   tools\cli session down
// Prints one `SUMMARY island-vault-proof ok|fail ...` line; `--selftest` checks the log reader without a session.
const BANK_ID = "bank_vault";
const HAUL = 15000;
const CREW_RADIUS = 15; // LF_CrewRob.JOIN_RADIUS

// Pure: what the bank heist wrote into a server log slice. Counts are of the matching lines.
export function readVaultLog(log) {
  const text = String(log ?? "");
  const crewRefusals = [...text.matchAll(/arm on bank_staff_door refused for \S+: crew of (\d+) from one organization, bank needs (\d+)/g)]
    .map((m) => ({ crew: Number(m[1]), needs: Number(m[2]) }));
  const policeRefusals = [...text.matchAll(/arm on bank_staff_door refused for \S+: too few police/g)].length;
  const runsStarted = [...text.matchAll(/saint_philippe_bank: run started by/g)].length;
  const spawned = [...text.matchAll(/spawned (\d+) bags of (\d+) at bank_vault/g)].map((m) => ({ bags: Number(m[1]), cash: Number(m[2]) }));
  const marked = [...text.matchAll(/money bag filled with (\d+) marked notes \(robbery\)/g)].map((m) => Number(m[1]));
  const outOfRoom = [...text.matchAll(/money bag of bank_vault is [\d.]+ m from the vault, out of its room/g)].length;
  const freshBag = [...text.matchAll(/fresh money bag of bank_vault placed in the vault/g)].length;
  const fillFailed = [...text.matchAll(/money bag fill (?:failed|refused)[^\n]*/g)].map((m) => m[0]);
  return { crewRefusals, policeRefusals, runsStarted, spawned, marked, outOfRoom, freshBag, fillFailed };
}

export function selftest() {
  const f = [];
  const good = [
    "[LFDebug:Heist] arm on bank_staff_door refused for u3: crew of 2 from one organization, bank needs 3",
    "[LFDebug:Heist] saint_philippe_bank: run started by u1 at the door bank_staff_door; alarm raised",
    "[LFDebug:Bank] spawned 1 bags of 15000 at bank_vault",
    "[LFDebug:Bank] money bag filled with 15000 marked notes (robbery)",
  ].join("\n");
  const r = readVaultLog(good);
  if (r.crewRefusals.length !== 1 || r.crewRefusals[0].crew !== 2 || r.crewRefusals[0].needs !== 3) f.push("the crew refusal is not read");
  if (r.runsStarted !== 1) f.push("the run start is not read");
  if (r.spawned.length !== 1 || r.spawned[0].cash !== HAUL) f.push("the haul is not read");
  if (r.marked.length !== 1 || r.marked[0] !== HAUL) f.push("the marked-note fill is not read");
  const bad = readVaultLog("[LFDebug:Bank] money bag of bank_vault is 41.2 m from the vault, out of its room: not filled\n[LFDebug:Bank] money bag fill failed for bank_vault");
  if (bad.outOfRoom !== 1 || bad.fillFailed.length !== 1) f.push("a bag out of its room or a failed fill is not read");
  if (readVaultLog("").runsStarted !== 0) f.push("an empty log starts a run");
  return f;
}

async function runIslandVaultProof() {
  if (process.argv.includes("--selftest")) {
    const f = selftest();
    for (const x of f) console.log(`FAIL  ${x}`);
    console.log(`SUMMARY island-vault-proof selftest ${f.length ? "fail" : "ok"}`);
    return f.length ? 1 : 0;
  }
  const h = await import("../harness.mjs");
  const { bmpFileToPng } = await import("../bmp.mjs");
  const DOOR = "Fit_saint_philippe_bank_bank_staff_door";
  const VAULT = "Fit_saint_philippe_bank_lf_bank_vault";
  const LOCKER = "Fit_saint_philippe_bank_lf_locker_bank";
  const LAYER = join(ROOT, "addons", "LF_Everon1989", "Worlds", "MainWorld", "MainWorld_Layers", "Place_saint-philippe_bank.layer");
  // Where the pack layer places the vault's bag and the vault door: { bag: [x, y, z], vault: [x, y, z] } or null.
  const bagSpot = () => {
    const text = readFileSync(LAYER, "utf8");
    const at = (name) => {
      const m = new RegExp(`GenericEntity ${name} :[\\s\\S]*?coords (-?[\\d.]+) (-?[\\d.]+) (-?[\\d.]+)`).exec(text);
      return m ? [Number(m[1]), Number(m[2]), Number(m[3])] : null;
    };
    const bag = at("Fit_saint_philippe_bank_lf_money_bag");
    const vault = at("Fit_saint_philippe_bank_lf_bank_vault");
    return bag && vault ? { bag, vault } : null;
  };
  const REGISTRY = "Fit_saint_philippe_org_registry_desk";
  const POLICE_DESK = "Fit_saint_philippe_police_police_kit_duty_desk";
  const GANG = "VaultCrew";
  // The cameras of a proof stay where the last verb left them (a wall, a vault wheel, an inventory screen), so the shots are
  // kept in tmp/ for a human to look at, not committed as PR pictures (docs/style-guide.md: PR pictures come from `look`).
  const OUT = "tmp/vault-proof-shots";
  const at = process.argv.indexOf("--name");
  const prefix = at >= 0 && process.argv[at + 1] ? process.argv[at + 1] : "vault_island";
  const dir = sessionDir();
  const on = (n, spec, timeout) => {
    h.setBoxes([clientBox(dir, n)]);
    const r = h.sendCommand(spec, timeout);
    console.log(`client ${n}: ${r.line.replace(/^\d+ /, "")} -> ${r.status} ${String(r.detail ?? "").slice(0, 300)}`);
    return r;
  };
  const wait = (ms) => Atomics.wait(new Int32Array(new SharedArrayBuffer(4)), 0, 0, ms);
  const serverLog = () => allServerLogs(dir);
  const state = (n) => {
    let r = on(n, { verb: "state" }, 10000);
    for (let i = 0; i < 6 && r.status !== "ok"; i++) {
      wait(2000);
      r = on(n, { verb: "state" }, 10000);
    }
    return parseState(r.detail);
  };
  const posOf = (n) => String(state(n).pos).split(",").map(Number);
  const dist = (a, b) => Math.hypot(a[0] - b[0], a[2] - b[2]);
  const results = [];
  const check = (name, pass, detail) => { results.push({ name, pass }); console.log(`${pass ? "PASS" : "FAIL"}  ${name}: ${detail}`); };
  const shot = (n, name) => {
    mkdirSync(OUT, { recursive: true });
    const label = `${prefix}_${name}`;
    const r = on(n, { verb: "capture", mode: "ui", name: label }, 30000);
    const bmp = r.status === "ok" ? h.resolveCapture(r.detail) : null;
    console.log(bmp ? `picture ${bmpFileToPng(bmp, `${OUT}/${label}.png`)}` : `picture not written: ${r.detail}`);
  };
  const waitLog = (re, from, ms) => {
    const t0 = Date.now();
    while (Date.now() - t0 < ms) {
      if (re.test(serverLog().slice(from))) return true;
      wait(3000);
    }
    return re.test(serverLog().slice(from));
  };
  const breachOf = (n, key) => {
    const entry = (parseState(on(n, { verb: "seen", radius: 25 }, 10000).detail).breach ?? "").split("|").find((e) => e.includes(key));
    const m = /open=(\d)/.exec(entry ?? "");
    return m ? m[1] : "none";
  };
  const doorOpen = (n) => breachOf(n, "bank_staff_door");
  const vaultOpen = (n) => breachOf(n, BANK_ID);
  const idOf = (n) => `Player${state(n).player}`;
  // Clock in at the duty desk; a press answered `no_session` (the client not ready yet) is pressed again. The server's
  // `duty` in the state is the verdict.
  const clockIn = (n) => {
    on(n, { verb: "stand", entityName: POLICE_DESK }, 20000);
    wait(2500);
    for (let i = 0; i < 3 && String(state(n).duty) !== "1"; i++) {
      on(n, { verb: "use", className: "LF_DutyAction", entityName: POLICE_DESK }, 10000);
      wait(2500);
    }
    return state(n).duty;
  };
  const inGang = (n) => String(state(n).org).includes(GANG);
  // Face to face, as in `org`: the inviter invites, the invitee joins. The look has to land on the other player before
  // the role action shows (`cannot_show` otherwise), so a miss is retried from the other side of them.
  const invite = (from, to) => {
    const sides = [undefined, "n", "s", "e", "w"];
    for (let i = 0; i < sides.length && !inGang(to); i++) {
      on(from, { verb: "stand", entityName: idOf(to), side: sides[i] }, 20000);
      wait(2500);
      on(from, { verb: "look" }, 10000);
      const sent = on(from, { verb: "use", className: "LF_PlayerRoleAction", entityName: idOf(to) }, 10000);
      wait(2000);
      on(to, { verb: "look" }, 10000);
      const took = on(to, { verb: "use", className: "LF_PlayerRoleAction", entityName: idOf(from) }, 10000);
      wait(2500);
      if (sent.status === "ok" && took.status === "ok") break;
    }
  };
  // A pistol in the sidearm slot, drawn. `pistol` answers added=0 when the client already holds one; the draw is what counts.
  const draw = (n) => {
    for (let i = 0; i < 4; i++) {
      const give = armAndDraw(on, n, wait); // gives, then `hold weapon` draws it; the first call after a move may answer no_session
      if (give.status === "ok" && /pistol added=/.test(String(give.detail))) return give;
      wait(4000);
    }
    return { status: "fail", detail: "no pistol" };
  };

  // Arrival, the grace period off, the welcome guide closed.
  for (const n of [1, 2, 3, 4, 5]) arrive(on, n, wait);
  graceOff(on, dir, wait); // a fresh account is in its robbery grace: the vault rob would be refused
  for (const n of [1, 2, 3, 4, 5]) {
    wait(1500);
    if (/WelcomeGuideDismissButton/.test(String(on(n, { verb: "ui" }, 10000).detail))) on(n, { verb: "click", widget: "WelcomeGuideDismissButton" }, 10000);
    on(n, { verb: "guide", words: ["close"] }, 10000);
  }
  wait(8000);
  for (const n of [1, 2, 3]) on(n, { verb: "resetcrime" }, 10000);
  const logStart = serverLog().length; // a rerun on the same session reads only its own lines

  // 1. The crew: client 1 founds a gang, invites 2 and 3; the officers clock in.
  if (!inGang(1)) { // a rerun on the same session finds the gang founded
    on(1, { verb: "resetplayer", cash: 600, keepInventory: true }, 15000);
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
  // The new clients spawn on one spot: an invite's look lands on whoever stands in front, so the other recruit waits at the police desk.
  for (const [to, other] of [[3, 2], [2, 3]]) {
    on(other, { verb: "stand", entityName: POLICE_DESK, side: "s" }, 20000);
    wait(1500);
    invite(1, to);
  }
  const orgs = [1, 2, 3].map((n) => String(state(n).org));
  check("clients 1, 2 and 3 are in one gang", orgs.every((o) => o.includes(GANG)), JSON.stringify(orgs));
  const cop1 = clockIn(4);
  const cop2 = clockIn(5);
  check("two officers on duty", cop1 === "1" && cop2 === "1", `duty ${cop1}/${cop2}`);

  // 2. A crew of 2: the crew stands at the staff door drawn, client 3 is far away.
  on(1, { verb: "stand", entityName: DOOR }, 20000);
  on(2, { verb: "stand", entityName: DOOR, side: "w" }, 20000);
  on(3, { verb: "stand", entityName: POLICE_DESK, side: "w" }, 20000);
  wait(3000);
  for (const n of [1, 2, 3]) {
    const give = draw(n);
    check(`client ${n} has a pistol drawn`, give.status === "ok", `${give.status} ${String(give.detail).slice(0, 80)}`);
  }
  const p = { 1: posOf(1), 2: posOf(2), 3: posOf(3) };
  check("clients 1 and 2 stand within the crew radius, 3 does not", dist(p[1], p[2]) <= CREW_RADIUS && dist(p[1], p[3]) > CREW_RADIUS, `1-2 ${dist(p[1], p[2]).toFixed(1)} m, 1-3 ${dist(p[1], p[3]).toFixed(1)} m (radius ${CREW_RADIUS})`);
  shot(1, "0_crew_of_2_at_door");
  on(1, { verb: "charge" }, 10000);
  const refusalFrom = serverLog().length;
  const refused = on(1, { verb: "use", className: "LF_BreachArmAction", entityName: DOOR }, 10000);
  wait(3000);
  const afterRefusal = readVaultLog(serverLog().slice(refusalFrom));
  check("a crew of 2: the server refuses the staff door (bank needs 3)", afterRefusal.crewRefusals.some((c) => c.crew === 2 && c.needs === 3), `status=${refused.status} refusals=${JSON.stringify(afterRefusal.crewRefusals)}`);
  check("a crew of 2: the staff door stays shut and no run starts", doorOpen(1) !== "1" && readVaultLog(serverLog().slice(logStart)).runsStarted === 0, `open=${doorOpen(1)} runs=${readVaultLog(serverLog().slice(logStart)).runsStarted}`);

  // 3. A crew of 3: client 3 comes back to the door, its pistol still drawn.
  on(3, { verb: "stand", entityName: DOOR, side: "e" }, 20000);
  wait(3000);
  const q = { 1: posOf(1), 2: posOf(2), 3: posOf(3) };
  check("all three stand within the crew radius", dist(q[1], q[2]) <= CREW_RADIUS && dist(q[1], q[3]) <= CREW_RADIUS, `1-2 ${dist(q[1], q[2]).toFixed(1)} m, 1-3 ${dist(q[1], q[3]).toFixed(1)} m`);
  shot(1, "1_crew_of_3_at_door");
  const armFrom = serverLog().length;
  const armed = on(1, { verb: "use", className: "LF_BreachArmAction", entityName: DOOR }, 10000);
  check("a crew of 3 with two officers on duty: the staff door arms", armed.status === "ok", `${armed.status} ${String(armed.detail).slice(0, 120)}`);
  check("the run starts", waitLog(/saint_philippe_bank: run started by/, armFrom, 25000), "server 'run started by'");
  check("the staff door opens", (() => { for (let i = 0; i < 6; i++) { if (doorOpen(1) === "1") return true; wait(3000); } return false; })(), `open=${doorOpen(1)}`);
  shot(1, "2_staff_door_open");

  // 4. The vault: client 2 drills it with the drill in the hands.
  on(2, { verb: "stand", entityName: VAULT, side: "w" }, 20000);
  wait(2500);
  check("vault closed before the drill", vaultOpen(2) === "0", `open=${vaultOpen(2)}`);
  shot(2, "3_vault_before");
  const give = on(2, { verb: "drill" }, 10000);
  check("drill given", give.status === "ok", `${give.status} ${String(give.detail).slice(0, 100)}`);
  wait(1500);
  // The rob row wants the drill in the hands: a quick-slot press, repeated until `held=1` (a press toggles, so one that
  // finds it held leaves it be).
  for (let slotTry = 0; slotTry < 3; slotTry++) {
    if (/held=1/.test(String(on(2, { verb: "quickslot", words: ["drill"] }, 10000).detail))) break;
    on(2, { verb: "quickslot", words: ["drill", "press"] }, 10000);
    wait(3000);
  }
  wait(1500);
  const robFrom = serverLog().length;
  const rob = on(2, { verb: "use", className: "LF_BankRobAction", entityName: VAULT }, 10000);
  check("vault drill action ok", rob.status === "ok", `${rob.status} ${String(rob.detail).slice(0, 120)}`);
  { const t0 = Date.now(); while (Date.now() - t0 < 90000) { if (vaultOpen(1) === "1") break; wait(4000); } }
  check("vault open on both crew clients", [1, 2].every((n) => vaultOpen(n) === "1"), `1:${vaultOpen(1)} 2:${vaultOpen(2)}`);
  shot(2, "4_vault_open");
  const haul = readVaultLog(serverLog().slice(robFrom));
  check("the vault spawns one $15,000 bag", haul.spawned.length >= 1 && haul.spawned.every((s) => s.bags === 1 && s.cash === HAUL), JSON.stringify(haul.spawned));
  check("the bag fills with 15,000 marked notes in the vault room", haul.marked.includes(HAUL) && haul.outOfRoom === 0 && haul.fillFailed.length === 0, `marked=${JSON.stringify(haul.marked)} outOfRoom=${haul.outOfRoom} freshBag=${haul.freshBag} failed=${JSON.stringify(haul.fillFailed)}`);

  // The bag lies on the vault floor: a fresh bag takes the placed one's spot once that is gone, and has no name, so the
  // client walks to the spot the pack layer places it at (LF_Bank.BAG_HOME_M of it, VAULT_ROOM_M of the vault), then picks it up.
  const bags = Number(/bags=(\d+)/.exec(String(on(2, { verb: "seen", radius: 15 }, 10000).detail))?.[1] ?? 0);
  const spot = bagSpot();
  check("the layer places the bag in the vault room", spot !== null && dist(spot.bag, spot.vault) <= 6, spot ? `${dist(spot.bag, spot.vault).toFixed(1)} m from the vault, loose bags in sight=${bags}` : "no bag or vault entry in the pack layer");
  if (spot) {
    on(2, { verb: "walk", words: ["to", `${spot.bag[0]},${spot.bag[2]}`, "25", "1.2"] }, 10000);
    for (let i = 0; i < 8; i++) {
      wait(3000);
      if (/walk=(arrived|timeout)/.test(String(on(2, { verb: "walk", words: ["state"] }, 10000).detail))) break;
    }
  }
  shot(2, "5_bag_on_vault_floor");
  const pick = on(2, { verb: "pickup", item: "LF_MoneyBag" }, 15000);
  wait(2000);
  check("money bag picked up off the vault floor", pick.status === "ok" && /took item/.test(String(pick.detail)), `${pick.status} ${String(pick.detail).slice(0, 160)}`);
  console.log("state after pickup: " + JSON.stringify(state(2)).slice(0, 400));
  shot(2, "6_bag_picked_up");
  const newServer = serverLog().slice(armFrom);
  console.log("server lines:\n" + newServer.split("\n").filter((l) => /alarm|Bank\]|Heist\]|Police|dispatch/i.test(l)).slice(0, 25).join("\n"));
  check("server logged alarm for the bank", /alarm sounding at .*bank/i.test(newServer) || /dispatch.*bank|bank.*dispatch/i.test(newServer), "see server lines above");
  for (const n of [1, 2]) {
    const lines = serverLog();
    console.log(`client ${n} alarm lines: ` + lines.split("\n").filter((l) => /site alarm|dispatch/i.test(l)).slice(-4).join(" || "));
  }

  // 5. The locker (client 1).
  on(1, { verb: "stand", entityName: LOCKER }, 20000);
  wait(2500);
  shot(1, "7_locker");
  const rent = on(1, { verb: "use", className: "LF_LockerRentAction", entityName: LOCKER }, 10000);
  wait(2000);
  check("locker rented", rent.status === "ok" && (/rented a locker at/.test(serverLog().slice(logStart)) || /already rents a locker/.test(serverLog().slice(logStart))), `${rent.status} ${String(rent.detail).slice(0, 120)}`);
  const openCount = () => (serverLog().slice(logStart).match(/opened (the|an empty) locker at/g) || []).length;
  const open1 = on(1, { verb: "use", className: "LF_LockerOpenAction", entityName: LOCKER }, 10000);
  wait(2500);
  const opened1 = openCount();
  check("locker opened (1st)", open1.status === "ok" && opened1 >= 1, `${open1.status} opened-lines=${opened1}`);
  shot(1, "8_locker_open");
  const open2 = on(1, { verb: "use", className: "LF_LockerOpenAction", entityName: LOCKER }, 10000);
  wait(2500);
  check("locker reopened", open2.status === "ok" && openCount() > opened1, `${open2.status} opened-lines=${openCount()}`);

  const failed = results.filter((r) => !r.pass);
  for (const x of failed) console.log(`FAIL  ${x.name}`);
  const run = readVaultLog(serverLog().slice(logStart));
  console.log(`SUMMARY island-vault-proof ${failed.length ? "fail" : "ok"} crew-of-2 refusals ${run.crewRefusals.length} (${run.crewRefusals.map((c) => `${c.crew}/${c.needs}`).join(",") || "none"}), runs started ${run.runsStarted}, haul ${JSON.stringify(run.spawned)}, marked ${JSON.stringify(run.marked)}, bag out of room ${run.outOfRoom}, steps ${results.length - failed.length}/${results.length} fails=${failed.length}`);
  return failed.length ? 1 : 0;
}

export default {
  name: "island-vault-proof",
  usage: "island-vault-proof [--selftest] [--name <shot prefix>]   (up --mission island --profile full --clients 5 --roster 4,5)",
  run: () => runIslandVaultProof(),
};
