// Proves the issue-state catch-up (tools/issue-state.mjs --sweep, release-gates sweepMerged) with a fake GitHub:
//   1. a merged PR that refs an issue still at `agent:working` (the issue-state run never started: every
//      pull_request_target run was a startup_failure on 2026-12-02) moves it to in-dev AND drops `agent:working`,
//      so `slice list --ready` stops counting it as running;
//   2. a PR with manual steps goes to needs-playtest; the sweep never touches a regression, verified or closed issue,
//      an issue that already has a state label, an unmerged PR, a PR for another base, or a "Reverts #P" PR's target;
//   3. a re-run changes nothing (idempotent), and the per-PR path (onPrMerged) also drops `agent:working`.
// inputs: tools/**
// red-proof: 2026-12-03, with isStuck() always true the sweep printed "sweep touched a non-stuck issue (regression
//   303)" and "sweep reported 6 updated issue(s), expected 4"; with the `sweep ? [] :` revert guard removed it printed
//   "sweep replayed a Reverts PR" and "301 still agent:working or no in-dev". Each restored.
import { onPrMerged, sweepMerged } from "../lib/release-gates.mjs";

let failed = 0;
const check = (ok, msg) => {
  if (!ok) {
    failed++;
    console.log(`FAIL  ${msg}`);
  }
};

function fakeGh(prs, issues) {
  return {
    async getPr(n) { return prs[n] ?? null; },
    async getIssue(n) { const i = issues[n]; return i ? { number: n, state: i.state, stateReason: i.stateReason ?? "", labels: [...i.labels] } : null; },
    async isPullRequest() { return false; },
    async addLabels(n, l) { for (const x of l) if (!issues[n].labels.includes(x)) issues[n].labels.push(x); },
    async removeLabels(n, l) { issues[n].labels = issues[n].labels.filter((x) => !l.includes(x)); },
    async reopen(n) { issues[n].state = "open"; },
  };
}

const manual = "\n\n## Manual testing\n\n**Steps**\n\n1. Host a server and dial 911\n\n**Expected**\n\nA dial tone\n";
const prs = {
  10: { number: 10, baseRefName: "main", mergedAt: "t", body: "Refs #301\n\nMerged, in-dev." },
  11: { number: 11, baseRefName: "main", mergedAt: "t", body: "Refs #302" + manual },
  12: { number: 12, baseRefName: "main", mergedAt: "t", body: "Refs #303, #304, #305, #306" },
  13: { number: 13, baseRefName: "main", mergedAt: null, body: "Refs #307" },
  14: { number: 14, baseRefName: "release-0.3.0", mergedAt: "t", body: "Refs #308" },
  15: { number: 15, baseRefName: "main", mergedAt: "t", body: "Reverts #10\n\nRefs #309" },
  16: { number: 16, baseRefName: "main", mergedAt: "t", body: "Refs #310" },
};
const issues = {
  301: { state: "open", labels: ["slice", "agent:working"] },            // stuck: must become in-dev, lose agent:working
  302: { state: "open", labels: ["slice", "agent:working"] },            // stuck + manual steps: needs-playtest
  303: { state: "open", labels: ["slice", "regression"] },               // earlier failed verification: left alone
  304: { state: "closed", labels: ["slice", "agent:working"] },          // a human closed it: left alone
  305: { state: "open", labels: ["slice", "verified"] },                 // verified: left alone
  306: { state: "open", labels: ["slice", "in-dev"] },                   // already moved: left alone
  307: { state: "open", labels: ["slice", "agent:working"] },            // its PR is not merged: left alone
  308: { state: "open", labels: ["slice", "agent:working"] },            // PR into a release branch: left alone
  309: { state: "open", labels: ["slice"] },                             // no state label at all: gets in-dev
  310: { state: "open", labels: ["slice", "needs-playtest", "agent:working"] }, // has a state label: not stuck? still working label
};
const gh = fakeGh(prs, issues);
const snapshot = () => JSON.stringify(issues);

const list = Object.values(prs);
const done = await sweepMerged(gh, list, () => {});

check(issues[301].labels.includes("in-dev") && !issues[301].labels.includes("agent:working"), `301 still agent:working or no in-dev: ${issues[301].labels}`);
check(issues[302].labels.includes("needs-playtest") && !issues[302].labels.includes("agent:working") && !issues[302].labels.includes("in-dev"), `302: ${issues[302].labels}`);
check(issues[303].labels.join() === "slice,regression", `sweep touched a non-stuck issue (regression 303): ${issues[303].labels}`);
check(issues[304].state === "closed" && issues[304].labels.includes("agent:working"), `sweep touched a closed issue 304: ${issues[304].state} ${issues[304].labels}`);
check(issues[305].labels.join() === "slice,verified", `sweep touched a verified issue: ${issues[305].labels}`);
check(issues[306].labels.join() === "slice,in-dev", `sweep touched a non-stuck issue (306): ${issues[306].labels}`);
check(issues[307].labels.includes("agent:working") && !issues[307].labels.includes("in-dev"), `sweep read an unmerged PR: ${issues[307].labels}`);
check(issues[308].labels.includes("agent:working") && !issues[308].labels.includes("in-dev"), `sweep read a PR into another base: ${issues[308].labels}`);
check(issues[309].labels.includes("in-dev"), `an open issue with no state label did not get in-dev: ${issues[309].labels}`);
check(issues[310].labels.includes("needs-playtest") && !issues[310].labels.includes("agent:working"), `310 kept agent:working beside a state label: ${issues[310].labels}`);
// PR 15 reverts #10: the sweep must not replay it (a replay would mark 301 regression).
check(!issues[301].labels.includes("regression"), "sweep replayed a Reverts PR");
check(done.length === 4, `sweep reported ${done.length} updated issue(s), expected 4 (301, 302, 309, 310)`);

const before = snapshot();
await sweepMerged(gh, list, () => {});
check(snapshot() === before, "a second sweep changed something");

// The per-PR path (the pull_request_target run) also drops agent:working.
const issues2 = { 401: { state: "open", labels: ["slice", "agent:working"] } };
await onPrMerged(fakeGh({ 20: { number: 20, mergedAt: "t", body: "Refs #401" } }, issues2), 20, () => {});
check(issues2[401].labels.join() === "slice,in-dev", `per-PR path: ${issues2[401].labels}`);

if (failed) {
  console.log(`issue-state-sweep-selftest FAIL (${failed})`);
  process.exit(1);
}
console.log("issue-state-sweep-selftest ok");
