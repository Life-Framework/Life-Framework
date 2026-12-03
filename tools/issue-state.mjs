// Run by .github/workflows/issue-state.yml:
//   node tools/issue-state.mjs <pr-number>   when a PR merges into main
//   node tools/issue-state.mjs --sweep       on a schedule, and by hand (`tools\cli`-free: needs only gh + node)
// Moves the issues the PR refs to in-dev / needs-playtest (removing `agent:working`) and reopens any an old
// `wt ship --closes` closed. --sweep re-reads the recent merged PRs and fixes only open issues still stuck at
// `agent:working` or with no state label: the catch-up for a run that never started (startup_failure,
// 2026-12-02). Safe to re-run.
import { onPrMerged, parseRefs, realGh, sweepMerged } from "./lib/release-gates.mjs";

const arg = process.argv[2];
try {
  const gh = realGh(process.cwd());
  if (arg === "--sweep") {
    const limit = Number(process.argv[3]) || 200;
    const prs = await gh.listMerged(limit);
    await gh.prime({ issues: prs.flatMap((p) => parseRefs(p.body)) }); // a few GraphQL calls, not one per ref
    const done = await sweepMerged(gh, prs, (s) => console.log(s));
    console.log(`issue-state sweep: ${prs.length} merged PR(s) read -> ${done.length} issue(s) updated`);
  } else {
    const n = Number(arg);
    if (!Number.isInteger(n) || n <= 0) {
      console.log("usage: node tools/issue-state.mjs <pr-number> | --sweep [merged-pr-count]");
      process.exit(1);
    }
    const done = await onPrMerged(gh, n, (s) => console.log(s));
    console.log(`issue-state: PR #${n} -> ${done.length} issue(s) updated`);
  }
} catch (err) {
  console.log(`FAIL  ${err.message}`);
  process.exit(1);
}
