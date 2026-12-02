// Proves a proof can keep its pictures across `session restart` (RC replay 2026-12-02, note 1: `prison-term --shots` takes 15
// pictures, the real restart in the middle clears each client's capture folder and only 2 survived to `session pull`):
//   1. saveClientCaptures copies each client's NEWEST el-captures folder (not an older run's) into <dest>/<client>/el-captures
//      and returns the number of pictures, so the proof can save them before `session restart`;
//   2. a client with no captures and a missing session dir copy nothing and do not throw;
//   3. a picture saved that way is still in <dest> after the client's capture folder is emptied (what the restart does).
// inputs: agent-box/session.mjs, agent-box/proofs/prison-term.mjs
// red-proof: 2026-12-02, on origin/main's agent-box/session.mjs `saveClientCaptures` did not exist (the import failed), so no
// proof had a way to keep a picture across the restart.
import { existsSync, mkdirSync, readFileSync, rmSync, utimesSync, writeFileSync } from "node:fs";
import { join } from "node:path";
import { scratchDir } from "../lib/scratch.mjs";
import { PROOF_CAPTURES, ROOT, saveClientCaptures } from "../../agent-box/session.mjs";

const failures = [];
const check = (ok, msg) => { if (!ok) failures.push(msg); };

const base = scratchDir("lf-proof-captures-");
const sdir = join(base, "session");
const mk = (rel, text, ageMin = 0) => {
  const p = join(sdir, rel);
  mkdirSync(join(p, ".."), { recursive: true });
  writeFileSync(p, text);
  if (ageMin) {
    const t = new Date(Date.now() - ageMin * 60000);
    utimesSync(join(p, ".."), t, t);
    utimesSync(join(p, "..", ".."), t, t);
  }
};
mk("client1/logs/old/el-captures/prison_old.png", "old run", 60);
mk("client1/logs/new/el-captures/prison_transfer_log.png", "log");
mk("client1/logs/new/el-captures/prison_van.png", "van");
mk("client2/logs/only/el-captures/prison_coverall.png", "coverall");
mk("client2/logs/only/console.log", "no captures here");
mk("client3/logs/empty/console.log", "a client that took no picture");

const dest = join(base, "kept");
const saved = saveClientCaptures(sdir, dest);
check(saved === 3, `three pictures reported (got ${saved})`);
check(readFileSync(join(dest, "client1", "el-captures", "prison_transfer_log.png"), "utf8") === "log", "client1's newest picture is kept");
check(existsSync(join(dest, "client1", "el-captures", "prison_van.png")), "client1's second picture is kept");
check(!existsSync(join(dest, "client1", "el-captures", "prison_old.png")), "an older run's picture is not mixed in");
check(readFileSync(join(dest, "client2", "el-captures", "prison_coverall.png"), "utf8") === "coverall", "client2's picture is kept");
check(!existsSync(join(dest, "client3")), "a client with no captures leaves no folder");
check(saveClientCaptures(join(base, "none"), join(base, "kept2")) === 0, "a missing session dir copies nothing and does not throw");

// The restart clears the capture folder; what was saved before it stays.
rmSync(join(sdir, "client1", "logs", "new", "el-captures"), { recursive: true, force: true });
check(readFileSync(join(dest, "client1", "el-captures", "prison_van.png"), "utf8") === "van", "a saved picture survives the capture folder being cleared");

check(PROOF_CAPTURES === join(ROOT, "tmp", "proof-captures"), "pull reads the kept pictures from tmp/proof-captures");

if (failures.length) {
  console.log("proof-captures-selftest: FAIL");
  for (const f of failures) console.log(`  - ${f}`);
  process.exit(1);
}
console.log("proof-captures-selftest: OK (newest captures kept, empty and missing sessions safe, survives a clear)");
