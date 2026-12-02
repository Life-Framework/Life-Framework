import { spawnSync } from "node:child_process";
import { ROOT } from "../session.mjs";
import { openKit } from "./_island-kit.mjs";

// #5261 (round 5b): the second hideout. A crew that holds the still barn (PRESS) leases the bunker (BIG_STASH) at its
// board, a third lease (the farm compound) is refused at the cap of two, and both leases, the perks and the fund read
// the same after a real restart.
//   node agent-box/session.mjs up --mission island --profile full --wait
//   node agent-box/session.mjs hideout-two [--selftest]
// One client. `checkpoint 20` hands the character the gang `Everon Crew` with the still barn leased and a fund of
// $4,800; everything after is the real board action. The only stand-in is `hnight held` (LF_HideoutNightHarness.c),
// a read of what the gang holds: sites, perk and stash size.
const BUNKER_BOARD = "Fit_bunker_1_source_bunker_board";
const FARM_BOARD = "Fit_farmcompound_compound_barn_lease_board";
const RENT = 300;

// Pure: the `hnight held` answer "n=2 fund=4500 perkbig=1 still_barn:perkPRESS:cap40 bunker:perkBIG_STASH:cap120".
export function parseHeld(detail) {
  const text = String(detail ?? "");
  const head = /n=(\d+) fund=(-?\d+) perkbig=(\d+)/.exec(text);
  if (!head) return null;
  const sites = {};
  for (const m of text.matchAll(/(\w+):perk(\w+):cap(\d+)/g)) sites[m[1]] = { perk: m[2], cap: Number(m[3]) };
  return { n: Number(head[1]), fund: Number(head[2]), big: head[3] === "1", sites };
}

export function selftest() {
  const f = [];
  const h = parseHeld("n=2 fund=4500 perkbig=1 still_barn:perkPRESS:cap40 bunker:perkBIG_STASH:cap120");
  if (!h || h.n !== 2 || h.fund !== 4500 || !h.big) f.push("held head is read");
  if (!h || h.sites.bunker?.perk !== "BIG_STASH" || h.sites.bunker?.cap !== 120 || h.sites.still_barn?.cap !== 40) f.push("held sites are read");
  if (parseHeld("error no_gang") !== null) f.push("an error reads nothing");
  return f;
}

const count = (text, re) => (text.match(re) ?? []).length;

async function run(args) {
  if (args.includes("--selftest")) {
    const f = selftest();
    for (const x of f) console.log(`FAIL  ${x}`);
    console.log(`SUMMARY hideout-two selftest ${f.length ? "fail" : "ok"}`);
    return f.length ? 1 : 0;
  }
  const k = await openKit("hideout-two");
  const { on, wait, step, state, shot, serverLog } = k;
  const held = () => parseHeld(on({ verb: "hnight", words: ["held"] }).detail);
  const lease = (board) => {
    on({ verb: "stand", entityName: board }, 20000);
    wait(2500);
    on({ verb: "look" });
    on({ verb: "use", className: "LF_HideoutLeaseBoardLeaseAction", entityName: board });
    wait(2500);
  };

  // 0 hour 20: the gang, the still barn, $4,800 in the fund.
  on({ verb: "checkpoint", words: ["20"] }, 20000);
  wait(3000);
  const s0 = state();
  const h0 = held();
  step("0 checkpoint 20: the crew holds the still barn alone", !!h0 && h0.n === 1 && h0.sites.still_barn?.perk === "PRESS" && h0.sites.still_barn?.cap === 40, JSON.stringify(h0));
  console.log(`org=${s0.org} fund=${h0?.fund}`);

  // 1 the second hideout: the bunker's board.
  let mark = serverLog().length;
  lease(BUNKER_BOARD);
  const h1 = held();
  step("1 the bunker is leased at its board: two sites held", !!h1 && h1.n === 2 && !!h1.sites.bunker, JSON.stringify(h1));
  step("1b the bunker offers BIG_STASH, three times the base stash", !!h1 && h1.sites.bunker?.perk === "BIG_STASH" && h1.sites.bunker?.cap === 120 && h1.big, JSON.stringify(h1?.sites));
  step("1c the still barn keeps its own perk and stash", !!h1 && h1.sites.still_barn?.perk === "PRESS" && h1.sites.still_barn?.cap === 40, JSON.stringify(h1?.sites?.still_barn));
  step(`1d the first day's $${RENT} left the fund`, !!h0 && !!h1 && h0.fund - h1.fund === RENT, `fund ${h0?.fund} -> ${h1?.fund}`);
  step("1e the lease is logged", count(serverLog().slice(mark), /\[LFDebug:Hideout\] assigned hideout=bunker /g) === 1, "[LFDebug:Hideout] assigned hideout=bunker");
  shot("hideout_two_bunker_leased");

  // 2 the third: the farm compound is refused at the cap of two.
  mark = serverLog().length;
  lease(FARM_BOARD);
  const h2 = held();
  const log2 = serverLog().slice(mark);
  step("2 a third hideout is refused: still two sites, the fund untouched", !!h2 && h2.n === 2 && !h2.sites.farm_compound && h2.fund === h1?.fund, JSON.stringify(h2));
  step("2b the refusal says the cap", /assign refused: organization already leases 2 hideouts, the cap/.test(log2) && /board lease refused hideout=farm_compound/.test(log2), "assign refused ... the cap; board lease refused hideout=farm_compound");
  const said = k.toast();
  step("2c the toast is the cap line, not the generic rank-fund-free one", said === "#LF-HideoutLease_AtCap", `toast=${said} (the picture shows: "Your gang already holds 2 hideouts ... Give one up first.")`);
  shot("hideout_two_third_refused");

  // 3 a real restart: nothing moves.
  const boot = spawnSync(process.execPath, [`${ROOT}/tools/cli.mjs`, "session", "restart"], { encoding: "utf8", windowsHide: true, env: { ...process.env, LF_SESSION_ROUTED: "1" }, timeout: 420000 });
  process.stdout.write(boot.stdout ?? "");
  if (!step("3 session restart", boot.status === 0, `exited ${boot.status}`)) return k.finish();
  let post = null;
  for (let i = 0; i < 24; i++) {
    wait(5000);
    post = held();
    if (post) break;
  }
  step("3b after the load both leases, both perks and the fund are the same", !!post && !!h2 && post.n === 2 && post.fund === h2.fund && post.sites.bunker?.perk === "BIG_STASH" && post.sites.bunker?.cap === 120 && post.sites.still_barn?.perk === "PRESS", JSON.stringify(post));
  return k.finish();
}

export default {
  name: "hideout-two",
  usage: "hideout-two [--selftest]   (on `up --mission island --profile full`: the second hideout, the cap of two, a restart)",
  noReset: true,
  run: (ctx) => run(ctx?.args ?? []),
};
