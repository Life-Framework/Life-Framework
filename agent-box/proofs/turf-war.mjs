import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";
import { allServerLogs } from "./_island-kit.mjs";
import { arrive, clientBox, parseState, sessionDir } from "../session.mjs";

// #5935 (plan hours 32 to 35, turf chapter #5645): the three beats of the turf week that only LOGIC tests covered,
// walked by two real clients on the island,
//   node agent-box/session.mjs up --mission island --clients 2 --profile full
//   node agent-box/session.mjs turf-war
// Gang A is client 1's, gang B client 2's (founded at the registry desk, $250 each). The `turfwar` verb
// (LF_TurfWarHarness.c) moves a clock or a starting position; every rule is the real code, read from a server log line.
//   1. A lapsed war: B holds Levie (held 5000 s) and Meaux (100 s, the newer). A declares war on B through the war desk
//      (rights, member minimum, the pack's $2,500 fee), nobody answers, `turfwar lapse` moves the war clock past the pack's
//      900 s window and the real sweep lapses it: `lapse forfeit: pole meaux moves from <B> to <A>`, A's radio hears
//      `kind=raised`, B's hears `kind=lost`, Levie, the older hold, stays B's.
//   2. Three villages: `turfwar hold` gives A Montignac and Chotain beside the Meaux pole it just won; the state line
//      lists the three, B keeps Levie. Pictures at the poles read "Turf: held by <gang>".
//   3. The tax pays the barn's rent: A leases the still barn at its board ($300 from the fund), the fund is set just short of
//      one day's rent, and A sells cartons at Chotain's pub (inside the radius of the pole A holds). Each sale pays
//      10% into A's fund: it now covers a day. `turfwar rentday` runs the real rent sweep one day on: `rent paid
//      hideout=still_barn ... amount=300`, the fund drops by the rent, the lease stays unpaid-free.
// Prints one `SUMMARY turf-war ok|fail ...` line and exits 0 on ok.
export const POLE_ENTITY = (id) => `Fit_${id.replace(/-/g, "_")}_turf_turf_pole`;
export const DESK = "Fit_saint_philippe_org_registry_desk";
export const BOARD = "Fit_stillbarn_1_source_still_barn_hideout_board";
export const BARKEEPER = "Fit_chotain_pub_bar_barkeeper";
export const CARTON = "{37C18698D9B51EAE}Prefabs/Items/Contraband/LF_CigaretteCarton.et";
export const RENT = 300;
const TAG = String(Date.now() % 1000).padStart(3, "0");
export const GANG_A = `WarAlpha${TAG}`;
export const GANG_B = `WarBravo${TAG}`;
const HERE = dirname(fileURLToPath(import.meta.url));
export const SHOTS = join(HERE, "..", "..", "tmp", "turf-war");

// `turfwar state` / `hnight state` answers: "org=org_1 fund=300 poles=levie,meaux".
export function parseWords(detail) {
  const out = {};
  for (const m of String(detail ?? "").matchAll(/(\w+)=(\S+)/g)) out[m[1]] = /^-?\d+$/.test(m[2]) ? Number(m[2]) : m[2];
  return out;
}

export const polesOf = (detail) => {
  const p = parseWords(detail).poles;
  return !p || p === "none" ? [] : String(p).split(",").sort();
};

// Pure: what the server log says about the war, the poles and the rent.
export function readWarLog(log) {
  const text = String(log ?? "");
  const all = (re) => [...text.matchAll(re)];
  return {
    declared: all(/\[LFDebug:OrgWars\][^\n]*(war-\d+) declared at the desk by (\S+) for (\S+): fee (\d+)/g).map((m) => ({ war: m[1], org: m[3], fee: Number(m[4]) })),
    forfeits: all(/\[LFDebug:OrgWars\][^\n]*lapse forfeit: pole (\S+) moves from (\S+) to (\S+)/g).map((m) => ({ pole: m[1], from: m[2], to: m[3] })),
    notices: all(/\[LFDebug:[A-Za-z]+\][^\n]*turf notice org=(\S+) kind=(\w+) pole=(\S+) heard=(\d+)/g).map((m) => ({ org: m[1], kind: m[2], pole: m[3] })),
    tax: all(/\[LFDebug:Turf\][^\n]*street tax pole=(\S+) org=(\S+) amount=(\d+)/g).map((m) => ({ pole: m[1], org: m[2], amount: Number(m[3]) })),
    rent: all(/\[LFDebug:HideoutRent\][^\n]*rent paid hideout=(\S+) org=(\S+) amount=(\d+) days=(\d+) fund=(\d+)/g).map((m) => ({ hideout: m[1], org: m[2], amount: Number(m[3]), days: Number(m[4]), fund: Number(m[5]) })),
    unpaid: all(/\[LFDebug:HideoutRent\][^\n]*rent unpaid[^\n]*/g).map((m) => m[0]),
  };
}

// Pure: the log verdicts as { ok, what, got } rows. `ids` is { a, b } (the organisation ids).
export function judgeWarLog(parsed, ids) {
  const rows = [];
  const check = (ok, what, got) => rows.push({ ok: Boolean(ok), what, got });
  check(parsed.declared.length === 1 && parsed.declared[0].org === ids.a && parsed.declared[0].fee > 0, "A declared at the war desk and paid the fee", JSON.stringify(parsed.declared));
  check(parsed.forfeits.length === 1 && parsed.forfeits[0].pole === "meaux" && parsed.forfeits[0].from === ids.b && parsed.forfeits[0].to === ids.a, "the lapse moved B's newest pole (meaux) to A, not the older levie", JSON.stringify(parsed.forfeits));
  const raised = parsed.notices.filter((n) => n.kind === "raised" && n.pole === "meaux");
  const lost = parsed.notices.filter((n) => n.kind === "lost" && n.pole === "meaux");
  check(raised.length === 1 && raised[0].org === ids.a, "A's radio hears the pole raised (kind=raised)", JSON.stringify(raised));
  check(lost.length === 1 && lost[0].org === ids.b, "B's radio hears the pole lost (kind=lost)", JSON.stringify(lost));
  const tax = parsed.tax.filter((t) => t.pole === "chotain" && t.org === ids.a);
  check(tax.length >= 1 && tax.every((t) => t.amount > 0), "the pub's carton sales paid street tax into A's fund at the pole A holds", JSON.stringify(tax));
  const paid = parsed.rent.filter((r) => r.hideout === "still_barn" && r.org === ids.a);
  check(paid.length === 1 && paid[0].amount === RENT && paid[0].days === 1 && parsed.unpaid.length === 0, `the rent sweep took $${RENT} for one day from A's fund, nothing unpaid`, JSON.stringify(paid.length ? paid : parsed.unpaid));
  return rows;
}

export function selftest() {
  const f = [];
  const ids = { a: "org-a", b: "org-b" };
  const good = [
    "[LFDebug:OrgWars] war-1 declared at the desk by char-1 for org-a: fee 2500 from the fund, fund 0",
    "[LFDebug:OrgWars] lapse forfeit: pole meaux moves from org-b to org-a",
    "[LFDebug:Comms] turf notice org=org-a kind=raised pole=meaux heard=0",
    "[LFDebug:Comms] turf notice org=org-b kind=lost pole=meaux heard=0",
    "[LFDebug:Turf] street tax pole=chotain org=org-a amount=15 marked=0 fund+15 today=15/1500 fund=275",
    "[LFDebug:HideoutRent] rent paid hideout=still_barn org=org-a amount=300 days=1 fund=5",
  ].join("\n");
  for (const r of judgeWarLog(readWarLog(good), ids)) if (!r.ok) f.push(`a good log fails: ${r.what} (${r.got})`);
  const bad = (name, text) => {
    if (judgeWarLog(readWarLog(text), ids).every((r) => r.ok)) f.push(`${name} passes`);
  };
  bad("no declaration", good.replace(/\[LFDebug:OrgWars\] war-1[^\n]*\n/, ""));
  bad("the older pole moved", good.replace("pole meaux moves", "pole levie moves"));
  bad("a pole moved to the wrong gang", good.replace("moves from org-b to org-a", "moves from org-a to org-b"));
  bad("no raised notice", good.replace("kind=raised", "kind=tax"));
  bad("no lost notice", good.replace("org=org-b kind=lost", "org=org-a kind=lost"));
  bad("no street tax", good.replace(/\[LFDebug:Turf\] street tax[^\n]*\n/, ""));
  bad("tax at a pole of another gang", good.replace("street tax pole=chotain org=org-a", "street tax pole=chotain org=org-b"));
  bad("no rent paid", good.replace(/\[LFDebug:HideoutRent\] rent paid[^\n]*/, ""));
  bad("an unpaid day", `${good}\n[LFDebug:HideoutRent] rent unpaid hideout=still_barn org=org-a taken=0 fund=5 rent=300 owed=1 of 3 days`);
  if (polesOf("org=x fund=1 poles=meaux,chotain,montignac").length !== 3) f.push("the pole list reads three");
  if (polesOf("org=x fund=1 poles=none").length !== 0) f.push("none reads no poles");
  return f;
}

async function runTurfWar() {
  if (process.argv.includes("--selftest")) {
    const f = selftest();
    for (const x of f) console.log(`FAIL  ${x}`);
    console.log(`SUMMARY turf-war selftest ${f.length ? "fail" : "ok"}`);
    return f.length ? 1 : 0;
  }
  const h = await import("../harness.mjs");
  const dir = sessionDir();
  const on = (n, spec, timeout) => {
    h.setBoxes([clientBox(dir, n)]);
    const r = h.sendCommand(spec, timeout ?? 10000);
    console.log(`client ${n}: ${r.line.replace(/^\d+ /, "")} -> ${r.status} ${String(r.detail ?? "").slice(0, 260)}`);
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
  const war = (n, ...words) => on(n, { verb: "turfwar", words }, 15000);
  const night = (n, ...words) => on(n, { verb: "hnight", words }, 15000);
  const logStart = allServerLogs(dir).length;
  const log = () => allServerLogs(dir).slice(logStart);
  const waitFor = (re, seconds) => {
    for (let i = 0; i < seconds / 3; i++) {
      if (re.test(log())) return true;
      wait(3000);
    }
    return re.test(log());
  };
  const results = [];
  const step = (name, ok, detail) => {
    results.push({ name, ok: Boolean(ok) });
    console.log(`${ok ? "PASS" : "FAIL"}  ${name}${detail ? `: ${detail}` : ""}`);
    return Boolean(ok);
  };
  const shot = (n, name) => on(n, { verb: "capture", mode: "ui", name }, 30000);
  const atPole = (n, id) => {
    on(n, { verb: "stand", entityName: POLE_ENTITY(id) }, 20000);
    wait(7000); // one 5 s sweep publishes the pole's status to the clients
  };
  const finish = () => {
    const failed = results.filter((r) => !r.ok).length;
    console.log(`SUMMARY turf-war ${failed ? "fail" : "ok"} steps=${results.length - failed}/${results.length}${failed ? ` first=${JSON.stringify(results.find((r) => !r.ok).name)}` : ""}`);
    return failed ? 1 : 0;
  };

  for (const n of [1, 2]) arrive(on, n, wait);
  for (const n of [1, 2]) {
    wait(1500);
    if (/WelcomeGuideDismissButton/.test(String(on(n, { verb: "ui" }, 10000).detail))) on(n, { verb: "click", widget: "WelcomeGuideDismissButton" }, 10000);
    on(n, { verb: "guide", words: ["close"] }, 10000);
  }
  wait(6000);

  // Each founds a gang at the registry desk (the real ledger).
  for (const [n, name] of [[1, GANG_A], [2, GANG_B]]) {
    on(n, { verb: "cash", player: String(state(n).player), amount: "500" }, 10000);
    on(n, { verb: "stand", entityName: DESK }, 20000);
    wait(2500);
    on(n, { verb: "use", className: "LF_OrganizationDeskAction", entityName: DESK }, 10000);
    wait(1500);
    on(n, { verb: "type", widget: "OrgName", text: name });
    on(n, { verb: "click", widget: "FoundButton" });
    wait(3000);
    on(n, { verb: "click", widget: "CloseButton" });
    wait(1000);
  }
  const a0 = parseWords(war(1, "state").detail);
  const b0 = parseWords(war(2, "state").detail);
  step("both gangs are founded", a0.org && a0.org !== "none" && b0.org && b0.org !== "none" && a0.org !== b0.org, `A=${a0.org} B=${b0.org}`);
  if (!a0.org || a0.org === "none" || !b0.org || b0.org === "none") return finish();
  const ids = { a: String(a0.org), b: String(b0.org) };

  // 1. B holds Levie (old) and Meaux (new); A declares, nobody answers, the window lapses.
  const holdLevie = war(2, "hold", "levie", GANG_B, "5000");
  const holdMeaux = war(2, "hold", "meaux", GANG_B, "100");
  step("B holds Levie and Meaux", holdLevie.status === "ok" && holdMeaux.status === "ok" && polesOf(war(2, "state").detail).join() === "levie,meaux", `${holdMeaux.detail}`);
  atPole(2, "levie");
  shot(2, "turf_war_levie_held_by_b");
  war(1, "prep", GANG_A);
  war(1, "prep", GANG_B);
  const declare = war(1, "declare", GANG_B);
  step("A declares war on B at the war desk", declare.status === "ok" && /war=war-\d+/.test(declare.detail), declare.detail);
  const lapse = war(1, "lapse");
  step("the unanswered declaration lapses past the 900 s window", lapse.status === "ok" && /closed=1/.test(lapse.detail), lapse.detail);
  waitFor(/lapse forfeit: pole meaux/, 15);
  wait(3000);
  const aAfter = polesOf(war(1, "state").detail);
  const bAfter = polesOf(war(2, "state").detail);
  step("Meaux went to A, B kept Levie", aAfter.join() === "meaux" && bAfter.join() === "levie", `A=${aAfter.join()} B=${bAfter.join()}`);

  // 2. A holds three villages.
  war(1, "hold", "montignac", GANG_A, "700");
  war(1, "hold", "chotain", GANG_A, "400");
  const three = polesOf(war(1, "state").detail);
  step("A holds three villages", three.join() === "chotain,meaux,montignac", three.join());
  atPole(1, "meaux");
  shot(1, "turf_war_meaux_held_by_a");
  atPole(1, "chotain");
  shot(1, "turf_war_chotain_held_by_a");
  atPole(1, "montignac");
  shot(1, "turf_war_montignac_held_by_a");

  // 3. The tax pays the barn's rent.
  night(1, "fund", String(RENT));
  on(1, { verb: "stand", entityName: BOARD }, 20000);
  wait(2500);
  on(1, { verb: "look" });
  on(1, { verb: "use", className: "LF_HideoutLeaseBoardLeaseAction", entityName: BOARD });
  wait(2500);
  const leased = parseWords(night(1, "state").detail);
  step("A leased the still barn", leased.holder === ids.a, `holder=${leased.holder} fund=${leased.fund}`);
  // A counter sale takes every carton carried in one go, and the sale is in marked notes, so the fund gets the tax less the
  // laundering cut. One carton calibrates what a carton adds; the fund is then set so the last two cartons carry it over a day.
  const standAt = (name) => {
    for (let i = 0; i < 4; i++) {
      if (on(1, { verb: "stand", entityName: name }, 20000).status === "ok") break;
      wait(3000);
    }
    wait(2500);
  };
  const sellCartons = (count) => {
    night(1, "give", CARTON, String(count));
    standAt(BARKEEPER);
    on(1, { verb: "use", className: "LF_CounterOutletAction", entityName: BARKEEPER }, 10000);
    wait(2500);
    return parseWords(night(1, "state").detail);
  };
  const f0 = parseWords(night(1, "state").detail).fund;
  const one = sellCartons(1);
  const perCarton = one.fund - f0;
  step("one carton sold at Chotain pays tax into the fund of the gang that holds the pole", perCarton > 0, `fund ${f0} -> ${one.fund} (+${perCarton})`);
  const start = RENT - 2 * perCarton + 5;
  war(1, "fund", String(start));
  step(`the fund is short of a day of rent without the tax`, start < RENT && start > 0, `fund=${start}`);
  const taxed = sellCartons(2);
  step("the next two cartons pay the tax that covers a day of rent", taxed.fund >= RENT, `fund ${start} -> ${taxed.fund}`);
  const paidBefore = taxed.paid;
  const rentday = war(1, "rentday");
  step("the rent sweep ran a day on", rentday.status === "ok", rentday.detail);
  waitFor(/rent (paid|unpaid) hideout=still_barn/, 15);
  const after = parseWords(night(1, "state").detail);
  step("the rent came out of the fund and the lease is paid", after.unpaid === 0 && taxed.fund - after.fund === RENT && after.paid > paidBefore, `fund ${taxed.fund} -> ${after.fund}, unpaid=${after.unpaid}, paid ${paidBefore} -> ${after.paid}`);
  shot(1, "turf_war_barn_rent_paid");

  for (const r of judgeWarLog(readWarLog(log()), ids)) step(`log: ${r.what}`, r.ok, r.got);
  return finish();
}

export default {
  name: "turf-war",
  usage: "turf-war [--selftest]   (up --mission island --clients 2 --profile full)",
  run: () => runTurfWar(),
};
