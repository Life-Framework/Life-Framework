import { spawnSync } from "node:child_process";
import { ROOT, arrive, clientBox, parseState, sessionDir } from "../session.mjs";
import { allServerLogs } from "./_island-kit.mjs";

// #5320 (HO-17): one night at the still barn, two players, a real restart.
//   node tools/cli.mjs session up --mission island --clients 2 --profile full
//   node agent-box/harness.mjs proof hideout-night [--selftest]
// Client 1 (A) founds a gang, invites client 2 (B, a prospect for 48 h), and leases the still barn at its lease
// board ($300 leaves the fund). A puts an apple in the members' stash. B, still a prospect, is refused at the stash
// (open action and put); `hnight unprospect` ends the 48 h, then B takes the apple out and works the press (load,
// work, collect: dried leaves to a carton, perk PRESS). A puts one apple back, `session restart` saves and boots a
// fresh server, and the lease, the paid-until time, the fund and the stash item must still be there.
// Server stand-ins are the `hnight` verb (LF_HideoutNightHarness.c); everything else is the real action.
// Prints one `SUMMARY hideout-night ok|fail ...` line and exits 0 on ok.

const DESK = "Fit_saint_philippe_org_registry_desk";
const BOARD = "Fit_stillbarn_1_source_still_barn_hideout_board";
const STASH = "Fit_stillbarn_1_source_still_barn_hideout_stash";
const PRESS = "Fit_stillbarn_1_source_still_barn_hideout_press";
const GANG = "BarnNight";
const RENT = 300;
const LEAF = "{9A2D7F4E1B65C380}Prefabs/Items/Contraband/LF_TobaccoLeafDried.et"; // the pack's dried leaf (the press' input)
const CARTON = "{37C18698D9B51EAE}Prefabs/Items/Contraband/LF_CigaretteCarton.et";
const PRESS_CALLS = 14; // load, 8 work units, collect, with room

// `hnight state` answer: "org=a fund=1 holder=a paid=2 unpaid=0 prospect=0 stash=1 apples=0".
export function parseNight(detail) {
  const out = {};
  for (const m of String(detail ?? "").matchAll(/(\w+)=(\S+)/g)) out[m[1]] = /^-?\d+$/.test(m[2]) ? Number(m[2]) : m[2];
  return out;
}

export function selftest() {
  const f = [];
  const s = parseNight("org=org_1 fund=300 holder=org_1 paid=1800000000 unpaid=0 prospect=1 stash=2 apples=0");
  if (s.fund !== 300 || s.holder !== "org_1" || s.paid !== 1800000000 || s.prospect !== 1) f.push("state tokens are read");
  if (parseNight("").fund !== undefined) f.push("an empty answer reads nothing");
  return f;
}

async function run(args) {
  if (args.includes("--selftest")) {
    const f = selftest();
    for (const x of f) console.log(`FAIL  ${x}`);
    console.log(`SUMMARY hideout-night selftest ${f.length ? "fail" : "ok"}`);
    return f.length ? 1 : 0;
  }

  const h = await import("../harness.mjs");
  const dir = sessionDir();
  const wait = (ms) => Atomics.wait(new Int32Array(new SharedArrayBuffer(4)), 0, 0, ms);
  const on = (n, spec, timeout) => {
    h.setBoxes([clientBox(dir, n)]);
    const r = h.sendCommand(spec, timeout ?? 10000);
    console.log(`client ${n}: ${r.line.replace(/^\d+ /, "")} -> ${r.status} ${String(r.detail ?? "").slice(0, 300)}`);
    return r;
  };
  const results = [];
  const step = (name, ok, detail) => {
    results.push({ name, ok });
    console.log(`${ok ? "PASS" : "FAIL"}  ${name}${detail ? `: ${detail}` : ""}`);
    return ok;
  };
  const night = (n, ...words) => on(n, { verb: "hnight", words });
  const carried = (n, prefab) => parseNight(night(n, "count", prefab).detail).count ?? -1;
  const stateOf = (n) => parseNight(night(n, "state").detail);
  const finish = (note = "") => {
    const failed = results.filter((r) => !r.ok).length;
    console.log(`SUMMARY hideout-night ${failed ? "fail" : "ok"} steps=${results.length - failed}/${results.length}${failed ? ` first=${JSON.stringify(results.find((r) => !r.ok).name)}` : ""}${note ? ` ${note}` : ""}`);
    return failed ? 1 : 0;
  };
  const idOf = (n) => `Player${parseState(on(n, { verb: "state" }).detail).player}`;
  const logHas = (re) => re.test(allServerLogs(dir));
  const count = (re) => (allServerLogs(dir).match(re) ?? []).length;

  // --- both players in, one gang, B a prospect.
  for (const n of [1, 2]) arrive(on, n, wait);
  for (const n of [1, 2]) {
    wait(3000);
    if (/WelcomeGuideDismissButton/.test(String(on(n, { verb: "ui" }).detail))) on(n, { verb: "click", widget: "WelcomeGuideDismissButton" });
    on(n, { verb: "guide", words: ["close"] });
  }
  wait(6000);
  const one = idOf(1);
  const two = idOf(2);
  step("both clients are in", one !== two && !one.endsWith("undefined") && !two.endsWith("undefined"), `${one} and ${two}`);

  on(1, { verb: "resetplayer", cash: 600, keepInventory: true }, 15000);
  wait(2500);
  on(1, { verb: "stand", entityName: DESK }, 20000);
  wait(2500);
  on(1, { verb: "use", className: "LF_OrganizationDeskAction", entityName: DESK });
  wait(1500);
  on(1, { verb: "type", widget: "OrgName", text: GANG });
  on(1, { verb: "click", widget: "FoundButton" });
  wait(3000);
  on(1, { verb: "click", widget: "CloseButton" });
  wait(1000);
  on(1, { verb: "stand", entityName: two }, 20000);
  wait(2500);
  on(1, { verb: "look" });
  on(1, { verb: "use", className: "LF_PlayerRoleAction", entityName: two });
  wait(2000);
  on(2, { verb: "look" });
  on(2, { verb: "use", className: "LF_PlayerRoleAction", entityName: one });
  wait(2500);
  const a0 = stateOf(1);
  const b0 = stateOf(2);
  step("B joined A's gang as a prospect", a0.org !== "none" && a0.org === b0.org && b0.prospect === 1 && a0.prospect === 0, `A org=${a0.org} prospect=${a0.prospect}, B org=${b0.org} prospect=${b0.prospect}`);
  if (a0.org === "none") return finish();

  // --- A leases the barn at its board.
  night(1, "fund", String(RENT * 2));
  const before = stateOf(1);
  on(1, { verb: "stand", entityName: BOARD }, 20000);
  wait(2500);
  on(1, { verb: "look" });
  on(1, { verb: "use", className: "LF_HideoutLeaseBoardLeaseAction", entityName: BOARD });
  wait(2500);
  const leased = stateOf(1);
  step("A leased the still barn at the board", leased.holder === a0.org, `holder=${leased.holder}`);
  step(`$${RENT} left the fund`, before.fund - leased.fund === RENT, `fund ${before.fund} -> ${leased.fund}`);
  step("the rent is paid a day ahead", leased.paid > 0 && leased.unpaid === 0, `paid=${leased.paid} unpaid=${leased.unpaid}`);

  // --- A fills the stash; the prospect is refused.
  on(1, { verb: "apples" });
  on(1, { verb: "stand", entityName: STASH }, 20000);
  wait(2500);
  const put = on(1, { verb: "stash" });
  wait(1500);
  const afterPut = stateOf(1);
  step("A put an apple in the stash", put.status === "ok" && /moved=1/.test(put.detail) && afterPut.stash === 1, `${put.detail}; stash=${afterPut.stash}`);
  const opens0 = count(/stash still_barn opened by player/g);
  on(1, { verb: "look" });
  on(1, { verb: "use", className: "LF_HideoutStashOpenAction", entityName: STASH });
  wait(2000);
  step("A opens the stash", count(/stash still_barn opened by player/g) > opens0, "log: stash still_barn opened by player");

  const refusals0 = count(/stash still_barn refused player/g);
  on(2, { verb: "stand", entityName: STASH }, 20000);
  wait(2500);
  on(2, { verb: "look" });
  on(2, { verb: "use", className: "LF_HideoutStashOpenAction", entityName: STASH });
  wait(2000);
  step("the prospect is refused at the stash", count(/stash still_barn refused player/g) > refusals0, "log: stash still_barn refused player");
  on(2, { verb: "apples" });
  const bPut = on(2, { verb: "stash" });
  wait(1500);
  step("the prospect cannot put in", /moved=0/.test(bPut.detail) && stateOf(2).stash === 1, `${bPut.detail}`);

  // --- B's prospect time ends; B takes the item out and works the press.
  night(2, "unprospect");
  wait(500);
  const opens1 = count(/stash still_barn opened by player/g);
  on(2, { verb: "look" });
  on(2, { verb: "use", className: "LF_HideoutStashOpenAction", entityName: STASH });
  wait(2000);
  step("B, a full member now, opens the stash", count(/stash still_barn opened by player/g) > opens1, "log: stash still_barn opened by player");
  const applesBefore = stateOf(2).apples;
  const took = night(2, "take");
  wait(1000);
  const bTook = stateOf(2);
  step("B took A's apple out", /took=1/.test(took.detail) && bTook.stash === 0, `${took.detail}; stash=${bTook.stash}; apples ${applesBefore} -> ${bTook.apples} (a stack merges)`);

  night(2, "give", LEAF, "4");
  on(2, { verb: "stand", entityName: PRESS }, 20000);
  wait(2500);
  on(2, { verb: "look" });
  const collected0 = count(/[LFDebug:Chains] stations+collected by/g);
  let cartons = 0;
  for (let i = 0; i < PRESS_CALLS && count(/[LFDebug:Chains] stations+collected by/g) <= collected0; i++) {
    on(2, { verb: "use", className: "LF_ChainStationAction", entityName: PRESS });
    wait(1800);
  }
  cartons = carried(2, CARTON);
  const collected = count(/[LFDebug:Chains] stations+collected by/g) - collected0;
  step("B pressed dried leaves into a carton (perk PRESS)", (cartons >= 1 || collected >= 1), `server log: ${collected} collect line(s); cartons carried=${cartons}`);

  // --- A puts one apple back, then the restart.
  on(1, { verb: "apples" });
  on(1, { verb: "stand", entityName: STASH }, 20000);
  wait(2500);
  on(1, { verb: "stash" });
  wait(1500);
  const pre = stateOf(1);
  step("one item waits in the stash before the restart", pre.stash === 1 && pre.holder === a0.org, `stash=${pre.stash} holder=${pre.holder}`);
  console.log(`before restart: fund=${pre.fund} paid=${pre.paid} unpaid=${pre.unpaid} stash=${pre.stash}`);

  const boot = spawnSync(process.execPath, [`${ROOT}/tools/cli.mjs`, "session", "restart"], { encoding: "utf8", windowsHide: true, env: { ...process.env, LF_SESSION_ROUTED: "1" }, timeout: 420000 });
  process.stdout.write(boot.stdout ?? "");
  if (!step("session restart", boot.status === 0, `exited ${boot.status}`)) return finish();

  // --- after the load.
  let post = {};
  for (let i = 0; i < 24; i++) {
    wait(5000);
    const r = night(1, "state");
    post = parseNight(r.detail);
    if (r.status === "ok" && post.holder !== undefined && post.org !== "none") break;
  }
  console.log(`after restart: ${JSON.stringify(post)}`);
  step("after the restart the barn is still leased", post.holder === a0.org && post.org === a0.org, `holder=${post.holder} org=${post.org}`);
  step("the paid-until time is the same", post.paid === pre.paid && post.unpaid === 0, `paid ${pre.paid} -> ${post.paid}, unpaid=${post.unpaid}`);
  step("the fund is the same", post.fund === pre.fund, `fund ${pre.fund} -> ${post.fund}`);
  step("the stash item is still there", post.stash === pre.stash, `stash ${pre.stash} -> ${post.stash}`);
  step("the stash did not empty on load", !logHas(/stash emptied hideout=still_barn/), "no `stash emptied hideout=still_barn` line");

  return finish();
}

export default {
  name: "hideout-night",
  usage: "hideout-night [--selftest]   (on `up --mission island --clients 2 --profile full`: lease, stash, prospect refusal, press, restart)",
  run: (ctx) => run(ctx?.args ?? []),
};
