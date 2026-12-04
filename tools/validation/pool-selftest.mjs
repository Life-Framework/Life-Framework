// Proves the test pool's reclaim and re-plan rules without booting a game or
// inputs: tools/**, agent-box/**, .githooks/**
// an ssh session (tools/remote/pool.mjs, docs/worktrees.md "Test pool"):
//   1. a remote slot whose owner pid on this PC is dead is reclaimed;
//   2. a waiting ticket re-reads lf.local.json, so a re-enabled machine counts;
//   3. a slot held past the hang limit with no server alive is reclaimed,
//      logged in runs.jsonl, and the owner gets a notice;
//   4. lanes (test lanes on 2002.., session lane on 2001), priority order and
//      aging through the real queue, the RAM gate, the self-deadlock fail-fast,
//      the idle-session reaper (also end to end with a short timeout);
//   4b. the session hold cap (warn once, close after the grace, per-session --hold, no stamp = no cap), the session
//      record in runs.jsonl, and a retried request keeping its queue age;
//   5. runtime budgets: learned 3x p95 with a 30 s floor, seeded defaults,
//      machine multiplier, self-raise after timeouts, --budget.
//   6. throughput (pool-throughput): a session of any size takes whichever machine has the lane, the RAM
//      and the heat headroom; a machine down at the start is used when it comes back; live RAM per
//      machine (never over-committed); backfill until a RAM head starves, then it drains; remote tests
//      use every lane behind the holder's RAM and heat gate; a machine that goes away requeues the run.
//   7. burst starts (#1195): N queued runs start together on N free lanes, in queue order, behind the RAM of the
//      starts in flight; a granted ticket stops blocking; atomic lane locks across racing holders; one snapshot per burst.
// Sections (2026-11-27): nine parallel processes, each with the isolation below and the guard check at its end. red-proof: the
// session-folder guard check inverted and the holder-config lane list changed printed their FAIL lines in two sections; restored.
// red-proof 2026-11-17 (pool VRAM end to end, #2634), on main before the change: "pool settings do not carry the VRAM reserves (undefined, floor undefined)"; "the remote state read does not carry free and total VRAM"; "a 2-client full session went to a PC whose card has 1000 MB free (local) while the laptop had 6000 MB"; "a session started on a laptop with 1000 MB of VRAM free (lf-testbox)"; after it the file passes.
// red-proof 2026-11-17 (pool-budget-lanes, #1700 #1699), each broken alone: with the boot budget flat 30 s (the old budgetsFor) "CoreOnEveron still gets the 30 s boot budget that killed it (#1700)"; with LF_POOL_THIS_LANES ignored (the old loadMachines) "the leg on lf-cloud still sees 2 session lane(s), the router counted 9 (#1699; this PC: 2)"; with withoutAvoided returning every machine "an avoided machine was still ranked"; with a flat 3 s retry "the lane refusal backoff is 3000,3000,3000,3000,3000,3000".
// red-proof 2026-11-16 (place-probe-pool): with `local: true` back in place.mjs serverRun "probe: the server run goes through the pool and is not hard-local" (place-tool-selftest); with preferRoomy unused "a probe does not take this PC while it has room".
// red-proof 2026-11-14 (run-overhead rdb): with rdbPlan ignoring staleness (the old syncToSlot) "a stale rdb is sent to a machine that refreshes its own".
// red-proof 2026-11-14 (run-overhead lane folders), each broken alone: psCheckout without the shared clean "only a shared folder is cleaned after the checkout"; holderConfig with shared = false "remote test lanes do not run in the lane's shared folder".
// red-proof 2026-11-14 (pool-rt-gc), each broken alone: with the rt gc sort reversed (newest idle first) "rt gc removes the wrong folders or in the wrong order: Life-Framework-rt-b,Life-Framework-rt-a,Life-Framework-rt-oldest"; with the live-lock keep rule off "rt gc removes the wrong folders or in the wrong order: ...oldest,Life-Framework-rt-locked,..." (a locked folder was chosen).
// red-proof 2026-11-17 (#2594), against the old sharedSnapshot (30 s lock wait, empty lock file, window from the end of a take), each broken alone: "a run that asked before a snapshot finished took its own after the share window passed (N takes)"; "a lock held by a live process was removed as stale".
// red-proof 2026-11-14 (pool-parallel-start), each broken alone: burstAdmit always refusing (strict FIFO) "a burst of 14 test runs on a box with 16 free lanes and the RAM did not all start together (1 of 14)"; without the in-flight RAM term "a burst start ignored the RAM of the starts in flight ahead of it (14 admitted, 4 fit)"; the holder gate without aheadMb "the holder's gate let a burst start overshoot the floor"; blocks() without the granted check "a ticket that already holds its lane still blocks the queue"; sharedSnapshot never reusing "six runs asked together did not share one snapshot (6 takes, 6 shas)".
// red-proof 2026-11-14 (pool-lane-caps), each broken alone: with the old Math.min(4, ...) on session lanes back in
// laneSetting "session lanes are capped below the port range (asked 8, got 4)"; with test lanes on 2001 + k past lane 9
// "lane ports collide: 2011 session 2 / test 10"; with the escape-less /sfrees*$/ of main back "pool status does not fold free and
// stale lanes (one row per lane on a big machine)".
// red-proof 2026-11-14 (pool-ram-select), each rule broken alone: with the rank sort disabled "a starved local was still tried before a roomy remote (local,lf-testbox)"; with the old first-server rule "the first test server on a starved machine (0.4 GB free) was admitted"; without the budgetMultiplier weight "a local machine with ample RAM lost to the slower laptop"; without the pinned hint "pool status does not say the other machine has room"; with rewriteTicket writing a dropped ticket "a replaced request came back when its waiter rewrote the ticket (one worktree queued twice)"; with pool.json sessionIdleMaxMin 30 "a session idle 6 min with nobody waiting was kept (limit 5)"; with acquireSlot in cmdCi "a lane is taken outside the suite run in: cmdCi"; with --local in auditTestArgs "the placement audit pins its test run to this PC"; without the cache "the remote RAM read was not cached for its ttl (3 reads for 3 decisions over 9 s)"; with pinWarning off "no queue-time warning for a pin onto a starved machine (null)"; without the upload step "a remote audit run does not carry its input and output".
// red-proof 2026-11-15 (pool-selftest-load, #1439): 5 copies at once beside 16 CPU hogs and 2 processes churning 1 GB of
// RAM each: the file before this change failed 1 of 5 with "the holder's gate let a burst start overshoot the floor"
// (free RAM read in one PowerShell process, the gate run in the next, seconds apart); after it 10 of 10 passed (67-97 s).
// The two other load failures seen in gate logs are fixed on the same reasoning but not provoked here: "EBUSY ... lf-lockrace-b-*\result-*"
// (the racer's result file was read while still open; it now renames into place and the read retries) and the fixed
// 400/1500/1800 ms sleeps of the priority/promotion checks (they now wait on the queue tickets).
// red-proof 2026-11-14 (pool-throughput), each rule broken alone: with the old early return
// (machines.length < 2) in chooseSessionMachine "a 2-client request that started while the laptop was
// down did not move to it when it came back (local after 80 ms)"; with a starved RAM head always
// passable "a starved RAM head was still passed by smaller jobs (it would starve)"; with the first
// server always admitted "the first session on a machine started without the RAM it needs"; with
// slots = m.slots "remote tests do not try every test lane (server-test-1)"; with machineGone always
// false "the machine that went away was not marked down"; with remoteSessionVerdict ignoring RAM "the
// laptop was over-committed by a second 2-client session"; without the heat check "a session started
// on a laptop at 93 °C"; without maxClients "a 3-client session went to the laptop past its
// maxClients (heat)"; with the holder gate disabled "the holder's RAM gate let a test start under the
// floor beside a running server"; without the disk-floor skip "a request went to this PC while its
// disk floor refuses sessions (local)"; with the remote reaper always on the 30 min limit "the laptop's
// idle session was not closed while a job here waits for it"; with the local reaper skipping sessions
// nobody waits for "a session idle past sessionIdleMaxMin was kept with nobody waiting".
// red-proof 2026-11-12 (#542, #675): with supersededTickets returning no drops it printed "3 stacked requests from one worktree are not one queue entry"; with the age test removed from planSessionGc it printed "gc plan removes the wrong folders"; with diskVerdict always null "hygiene gate does not refuse a start under the disk floor".
// red-proof 2026-11-10 (bundle heal): with the retry fetch removed from psCheckout it printed "bundle fetch failure does not fetch origin and retry once".
// red-proof 2026-11-10: dropping the hostname branch in loadMachines printed "an entry whose hostname is this machine is not the local machine with its own lanes".
// red-proof: with remoteOwnerGone returning null it printed "dead owner pid on
// this PC: no reclaim verdict"; with the mtime key removed from localConfig it
// printed "config flip: local still disabled after re-enable"; with the hang
// branch removed from tryLocal it printed "hung local holder: slot not reclaimed".
// red-proof (hold cap, queue age): with queuedSince returning now it printed "a retried session request did not keep its
// first age"; with the grace phase treated as close it printed "hold cap closed a session inside the 5 min grace".
// red-proof (lanes): with the priority comparison disabled it printed "a queued
// low job was not overtaken by a normal one"; with promotion disabled "a low job
// waiting past the promote limit was not promoted"; without the queue check in
// reapIdleSessions "reaper closed a session nobody waits for"; with selfDeadlock
// returning null "own session on the only slot: no fail-fast"; without the 30 s
// floor "3x p95 of 9 s runs is under the 30 s floor but was not floored"; with the
// RAM verdict always ok "RAM gate: a second server started with 0.9 GB free".
import { spawn, spawnSync } from "node:child_process";
import { gitSync } from "../lib/git-retry.mjs";
import { copyFileSync, existsSync, mkdirSync, readdirSync, readFileSync, rmSync, symlinkSync, utimesSync, writeFileSync } from "node:fs";
import { dirname, join, resolve } from "node:path";
import { fileURLToPath } from "node:url";
import * as q from "../lib/pool-queue.mjs";
import * as gc from "../lib/session-gc.mjs";
import * as rt from "../lib/rt-gc.mjs";
import { takeHoldWarning } from "../lib/session-lease.mjs";
import * as pool from "../remote/pool.mjs";
import * as tb from "../remote/testbox.mjs";
import { trimScript } from "../lib/ws-trim.mjs";
import { safeRemoveTree } from "../link-safety.mjs";
import { isolatePool } from "../lib/pool-isolation.mjs";
import { sessionBase } from "../lib/session-lease.mjs";
import * as wtLib from "../wt.mjs";
import { useHermeticGit } from "../lib/selftest-git.mjs";
import { scratchDir } from "../lib/scratch.mjs";
import { createWatchdog } from "../lib/check-budget.mjs";
import { spawnWithBudget } from "../lib/spawn-budget.mjs";

useHermeticGit(); // no machine git config or identity, no auto-gc beside the scratch repos (tools/lib/selftest-git.mjs)

// ---- Isolation: this selftest never touches the real pool (2026-11-15: an agent reported it "closed live
// sessions mid-run"). Every acquire runs hygieneGate, which ran the session GC on the REAL
// %LOCALAPPDATA%\LifeFramework\session with a fixture root: the orphan rule (`*-ws-*` folder whose worktree is not
// beside the root) then classed every live session folder as orphaned, and the GC removed any whose session.json
// had no live pid yet. Now the session base, the home dir and pool.json are a temp copy, the working directory is
// a fixture repo (nothing resolves the real hub from cwd), and a guard throws (and records, for code that swallows
// the throw) on any access to the real hub (tmp/wt: locks, queue, state), the real session base, or a process
// this selftest did not start (taskkill, process.kill, `session.mjs down`). tools/lib/pool-isolation.mjs.
const REAL_REPO = resolve(import.meta.dirname, "..", "..");
const REAL_HUB = wtLib.hubDirOf(REAL_REPO);
const REAL_SESSION_BASE = sessionBase();
const ISO = scratchDir("lf-pool-iso-");
mkdirSync(join(ISO, "home", "AppData", "Local"), { recursive: true });
mkdirSync(join(ISO, "cwd"), { recursive: true });
gitSync(["init", "-q", join(ISO, "cwd")], { windowsHide: true });
copyFileSync(join(REAL_REPO, "tools", "pool.json"), join(ISO, "pool.json"));
process.env.LF_POOL_JSON = join(ISO, "pool.json");
process.env.LOCALAPPDATA = join(ISO, "home", "AppData", "Local");
process.env.USERPROFILE = join(ISO, "home");
delete process.env.LF_SESSION_DIR;
process.chdir(join(ISO, "cwd"));
// This PC's real RAM and processes (a Workbench, the user's world editor) must not decide a selftest (pool-ram.mjs).
process.env.LF_POOL_TEST_FREE_MB = process.env.LF_POOL_TEST_FREE_MB || "12000";
const guard = isolatePool({ deny: [REAL_HUB, join(REAL_REPO, "tmp", "wt"), REAL_SESSION_BASE], label: "pool-selftest" });

// This PC may really be short of disk; the gate under test is exercised with explicit numbers below.
process.env.LF_POOL_MIN_FREE_DISK_GB = "0.001";
process.env.LF_POOL_POLL_MS = "100"; // read by tools/remote/pool.mjs on each poll
process.env.LF_POOL_RT_GC = "0"; // no run-folder cleanup over ssh from this suite (rtGcMachine is driven with a fake ssh below)
// Hermetic: not this PC's hostname (tools/pool.json gives lf-testbox "hostname": "PC1", which on the laptop would make
// that entry the local machine and drop it from the ssh list) and not its LF_TESTBOX env. A real lf.local.json is never
// read: every root below is a fresh temp repo. The "laptop view" block below replays hostname PC1 on purpose.
for (const k of ["LF_TESTBOX", "LF_TESTBOX_ROOT"]) delete process.env[k];
const hostname = () => "lf-selftest-pc";
pool.setHostnameForTest(hostname());
const failures = [];
const check = (ok, msg) => {
  if (!ok) failures.push(msg);
};

// A PowerShell probe (the holder's RAM gate, the thermal reader, the box-side clean). Never `spawnSync(..., { timeout })`:
// that is a wall-clock timer, and on a runner that froze for minutes (CI 2026-12-04: "plus 334 s this process was frozen")
// it expired on a healthy probe and returned empty output, which read as "the gate refused a test with RAM to spare".
// spawnWithBudget counts only the probe's own time, minus every freeze (tools/lib/spawn-budget.mjs).
const runPs = async (ps) => {
  const r = await spawnWithBudget("powershell", ["-NoProfile", "-NonInteractive", "-Command", ps], { budgetMs: 120000 });
  return { ...r, out: `${r.stdout ?? ""}${r.stderr ?? ""}` };
};
// The OS's RAM numbers the holder's gate reads (Get-CimInstance Win32_OperatingSystem, in KB): a function of the same
// name shadows the cmdlet in the probe, so the gate runs its real code against 16 GB free of 32 GB, not this machine's
// RAM and load at that moment (a CI runner or a busy PC moves several GB between two reads).
const FAKE_FREE_MB = 16384;
const FAKE_RAM_PS = `function Get-CimInstance { param($ClassName) [pscustomobject]@{ FreePhysicalMemory = ${FAKE_FREE_MB * 1024}; TotalVisibleMemorySize = ${2 * FAKE_FREE_MB * 1024}; FreeVirtualMemory = ${FAKE_FREE_MB * 1024} } }`;
// A wait that does not count a freeze of this process (a Date.now() deadline would fire on a runner that stalled for minutes).
const ownDeadline = (ms) => {
  let over = false;
  const dog = createWatchdog({ onTimeout: () => { over = true; } });
  dog.start("wait", ms);
  return { get over() { return over; }, stop: () => dog.stop() };
};

// Speed (2026-11-27): the pool selftest was one 1,500-line story of about 50 s. Its parts share no state beyond the isolation above, which every
// process sets up, so they are sections run in parallel child processes (tools/lib/selftest-sections.mjs). Every section ends with the
// guard check (nothing touched the real pool) and prints its failures; the parent adds them up.
import { sections } from "../lib/selftest-sections.mjs";
const S = sections(import.meta.url);
const section = (name, fn) => S.add(name, async () => {
  try {
    await fn();
  } catch (e) {
    failures.push(`section '${name}' threw: ${e.stack || e.message}`);
  }
  const touched = guard.violations();
  check(touched.length === 0, `the selftest touched the real pool (${touched.length}): ${[...new Set(touched)].slice(0, 5).join(' | ')}`);
  for (const m of failures) console.log(`FAIL  ${m}`);
});

const deadPid = spawnSync(process.execPath, ["-e", ""]).pid;
const ago = (min) => new Date(Date.now() - min * 60000).toISOString();

section("isolation guard and remote verdicts", () => {
check(guard.expectViolation(() => readdirSync(join(REAL_HUB, "locks"))), "the guard does not stop a read of the real tmp/wt/locks");
check(guard.expectViolation(() => writeFileSync(join(REAL_HUB, "locks", "server-2001.lock"), "{}")), "the guard does not stop a write of the real server-2001 lock");
check(guard.expectViolation(() => readdirSync(REAL_SESSION_BASE)), "the guard does not stop a listing of the real session folders");
check(guard.expectViolation(() => spawnSync("taskkill", ["/T", "/F", "/PID", "4"])), "the guard does not stop a taskkill of a process this selftest did not start");
check(!existsSync(join(ISO, "home", "AppData", "Local", "LifeFramework", "session", "x")) && pool.poolSettings(join(ISO, "cwd")) !== null, "the pool does not run on the fixture pool.json and session base");
// 1. dead owner of a remote slot
const remote = { name: "server-2001", pid: 4242, token: "t", rDir: "C:/LF/x", slug: "s", purpose: "test only", origin: hostname(), at: ago(1), serverAlive: true };
check(pool.remoteBusyVerdict({ ...remote, originPid: deadPid }, [])?.kind === "dead-owner", "dead owner pid on this PC: no reclaim verdict");
check(pool.remoteBusyVerdict({ ...remote, originPid: process.pid }, []) === null, "live owner pid: reclaim verdict anyway");
check(pool.remoteBusyVerdict({ ...remote, origin: "some-other-pc", originPid: deadPid }, []) === null, "owner on another PC: judged by this PC's pids");

// 3a. hang verdicts (remote)
const hung = { ...remote, originPid: process.pid, at: ago(30), serverAlive: false };
check(pool.remoteBusyVerdict(hung, [])?.kind === "hang", "hung remote holder (30 min, no server): no hang verdict");
check(pool.remoteBusyVerdict({ ...hung, serverAlive: true }, []) === null, "remote holder with a live server: hang verdict anyway");
check(pool.remoteBusyVerdict({ ...hung, serverAlive: undefined }, []) === null, "holder that did not report its server: hang verdict on a guess");
check(pool.remoteBusyVerdict({ ...hung, at: ago(3) }, []) === null, "3 min hold: under the 5 min floor but judged hung");
const slowRuns = Array.from({ length: 5 }, () => ({ purpose: "test only", result: "pass", durS: 240 }));
check(pool.hangLimitMs(slowRuns, "test only") === 2400000, "hang limit is not 10x the median run");
check(pool.remoteBusyVerdict(hung, slowRuns) === null, "30 min hold under a 40 min limit judged hung");

// The holder script still fits one ssh command line.
try {
  tb.sshPsArgs("h", pool.holderScript({ main: "C:/LF/Life-Framework", token: "0123456789abcdef", slots: [{ lock: "server-2001", dir: "C:/LF/Life-Framework-rt-x" }], dir: "C:/LF/Life-Framework-rt-x", candidates: [] }));
} catch (e) {
  failures.push(`holder script: ${e.message}`);
}
});

const dir = scratchDir("lf-pool-selftest-");
section("config flip, hung holder, lanes, queue, reaper, hold cap", async () => {
try {
  gitSync(["init", "-q", dir], { windowsHide: true });

  // 2. config flip while waiting
  const cfg = (disabled) => writeFileSync(join(dir, "lf.local.json"), JSON.stringify({ pool: { machines: [{ name: "local", disabled }] } }));
  cfg(true);
  check(!pool.resolveMachines(dir, { mode: "any" }).some((m) => m.name === "local"), "config flip: local enabled while disabled");
  cfg(false);
  check(pool.resolveMachines(dir, { mode: "any" }).some((m) => m.name === "local"), "config flip: local still disabled after re-enable");

  // 3b. hung local holder: alive pid (this process), 30 min, no server
  const local = { name: "local", via: "local", slots: 1 };
  const lockDir = join(dir, "tmp", "wt", "locks");
  const lock = join(lockDir, "server-2001.lock");
  const holdLock = (minAgo) => {
    mkdirSync(lockDir, { recursive: true });
    writeFileSync(lock, JSON.stringify({ slug: "victim", purpose: "test only", root: dir, pid: process.pid, at: ago(minAgo), name: "server-2001" }));
  };
  holdLock(30);
  check(pool.tryLocal(dir, local, 1, {}, { runs: [], serverAlive: () => true }) === null, "local holder with a live server: reclaimed anyway");
  holdLock(2);
  let scanned = false;
  check(pool.tryLocal(dir, local, 1, {}, { runs: [], serverAlive: () => (scanned = true) }) === null && !scanned, "young local holder: reclaimed or scanned");
  holdLock(30);
  // (freeMb is explicit: this PC may really be short of RAM, and the first start now needs the floor too)
  const s = pool.tryLocal(dir, local, 1, { slug: "next", purpose: "test only", root: dir }, { runs: [], serverAlive: () => false, freeMb: 9000 });
  check(!!s, "hung local holder: slot not reclaimed");
  const runsFile = join(dir, "tmp", "wt", "pool", "runs.jsonl");
  const logged = existsSync(runsFile) && readFileSync(runsFile, "utf8").includes('"kind":"hang"');
  check(logged, "hung local holder: reclaim not logged in runs.jsonl");
  const notice = join(dir, "tmp", "wt", "pool", "reclaimed", `${process.pid}-server-2001.json`);
  check(existsSync(notice), "hung local holder: no notice for its owner");
  if (s) s.release();
  check(!existsSync(notice), "owner release: notice not shown");

  // 4. lanes, priority order, aging, RAM gate, self-deadlock, lease reaper.
  const lanes = { name: "local", via: "local", slots: 1, lanes: { test: 2, session: 1 } };
  check(q.lanesFor(lanes, "test").map((l) => `${l.lock}:${l.port}`).join() === "server-test-1:2002,server-test-2:2003", "test lanes are not server-test-k on 2002..");
  check(q.lanesFor(lanes, "session").map((l) => `${l.lock}:${l.port}`).join() === "server-2001:2001", "session lane is not server-2001 on 2001");
  check(q.lanesFor({ name: "x", via: "ssh", slots: 2 }, "test").map((l) => l.lock).join() === "server-2001,server-2001-s2", "a machine without lanes lost its shared slots");
  check(q.portForLock("server-test-2") === 2003 && q.portForLock("server-2001") === 2001, "portForLock");
  // Two session lanes: the old lane keeps its name and port, lane 2 is server-2011 on 2011 (A2S 17877).
  const lanes2 = { ...lanes, lanes: { test: 2, session: 2 } };
  check(q.lanesFor(lanes2, "session").map((l) => `${l.lock}:${l.port}`).join() === "server-2001:2001,server-2011:2011", "two session lanes are not server-2001:2001 and server-2011:2011");
  check(q.portForLock("server-2011") === 2011 && q.sessionA2sPort(2001) === null && q.sessionA2sPort(2011) === 17877, "session lane 2 port / A2S port");
  check(!q.lanesFor(lanes2, "test").some((l) => l.port === 2011) && q.allLaneLocks(lanes2).length === 4, "a test lane shares a port with a session lane");
  // Lane ports (pool-queue.mjs "Lane ports"): no lane ceiling in code but the port range, every port
  // distinct, today's lanes unchanged, and older code that sees only a lock name gets the same port.
  {
    const big = { name: "big", via: "ssh", slots: 1, lanes: pool.laneSetting({ lanes: { test: 9, session: 4 }, lanesV2: { test: q.MAX_TEST_LANES, session: q.MAX_SESSION_LANES } }) };
    check(q.MAX_TEST_LANES >= 32 && q.MAX_SESSION_LANES >= 16, `the lane port range is too small (${q.MAX_TEST_LANES} test, ${q.MAX_SESSION_LANES} session)`);
    check(pool.laneSetting({ lanes: { test: 2, session: 8 } })?.session === 8, `session lanes are capped below the port range (asked 8, got ${pool.laneSetting({ lanes: { test: 2, session: 8 } })?.session})`);
    check(pool.laneSetting({ lanes: { test: 40, session: 1 } })?.test === 40, "test lanes are capped below the port range");
    check(pool.laneSetting({ lanes: { test: 9, session: 4 }, lanesV2: { test: 12, session: 6 } }).test === 12, "lanesV2 does not win over lanes");
    check(pool.laneSetting({ lanes: { test: 999, session: 999 } }).test === q.MAX_TEST_LANES, "a count past the port range is not cut to it");
    check(pool.laneNotes({ lanes: { test: 12, session: 4 } }).some((n) => /older than/.test(n)) && !pool.laneNotes({ lanes: { test: 9, session: 4 }, lanesV2: { test: 12, session: 6 } }).length, "pool status does not warn about lanes.test > 9 (older code puts test lane 10 on 2011)");
    const ses = q.lanesFor(big, "session");
    const tst = q.lanesFor(big, "test");
    check(ses.length === q.MAX_SESSION_LANES && tst.length === q.MAX_TEST_LANES, `lanesFor does not give every configured lane (${ses.length} session, ${tst.length} test)`);
    check(ses.slice(0, 4).map((l) => `${l.lock}:${l.port}`).join() === "server-2001:2001,server-2011:2011,server-2021:2021,server-2031:2031", "session lanes 1-4 changed name or port");
    check(tst.slice(0, 9).map((l) => `${l.lock}:${l.port}`).join() === Array.from({ length: 9 }, (_, i) => `server-test-${i + 1}:${2002 + i}`).join(), "test lanes 1-9 changed name or port");
    // Pool code of before 2026-11-14 (a remote run of an older snapshot) reads the port from the lock name only.
    const oldPortForLock = (n) => (/^server-test-(\d+)$/.test(n) ? 2001 + Number(/\d+$/.exec(n)[0]) : /^server-(\d+)$/.test(n) ? Number(/\d+$/.exec(n)[0]) : 2001);
    const wrongOld = [...ses, ...tst].filter((l) => oldPortForLock(l.lock) !== l.port || q.portForLock(l.lock) !== l.port);
    check(!wrongOld.length, `a lane lock names another port than the lane listens on (${wrongOld.map((l) => `${l.lock}:${l.port}`).join()})`);
    const owners = new Map();
    const dupes = [];
    const claim = (port, who) => {
      if (port === null || port === undefined) return;
      if (owners.has(port)) dupes.push(`${port} ${owners.get(port)} / ${who}`);
      else owners.set(port, who);
    };
    for (const l of ses) {
      claim(l.port, `session ${l.index}`);
      claim(q.sessionA2sPort(l.port), `session ${l.index} A2S`);
    }
    for (const l of tst) {
      claim(l.port, `test ${l.index}`);
      if (l.index > q.LEGACY_TEST_LANES) claim(l.port + 1, `test ${l.index} A2S reserve`);
    }
    claim(17777, "the engine default A2S (session lane 1, remote test runs)");
    check(new Set([...ses, ...tst].map((l) => l.lock)).size === ses.length + tst.length, "two lanes share a lock name");
    // Worktree ports (wt.mjs allocatePorts): 2001 + 10 i and 17777 + 10 i for indices 0..2000. -server ignores
    // -bindPort, so the game ports are never bound; lanes 1-4 of before sit on worktree 0-3's game port and lanes
    // 2-4's A2S on worktree 10/20/30's (both as before). A block lane may meet none of them.
    const known = new Set([2001, 2011, 2021, 2031, 17877, 17977, 18077]);
    for (let i = 0; i <= 2000; i++) {
      for (const p of [2001 + 10 * i, 17777 + 10 * i]) {
        if (known.has(p) || p === 17777) continue;
        claim(p, `worktree ${i}`);
      }
    }
    check(!dupes.length, `lane ports collide: ${dupes.slice(0, 4).join("; ")}`);
    // Ports other tools bind on 127.0.0.1 (agent-box/listen-host.mjs) stay outside the lane blocks.
    check(pool.isIdleLaneRow("    test     server-2403     free") && pool.isIdleLaneRow("    test     server-test-1   stale (pid 1 gone; the next acquirer reclaims it)") && !pool.isIdleLaneRow("    session  server-2001     wt-a session    age 3m"), "pool status does not fold free and stale lanes (one row per lane on a big machine)");
    check(![...ses, ...tst].some((l) => l.port >= 2302 && l.port <= 2306), "a lane sits on 2302-2306 (listen-host and the Reforger default range)");
  }
  const ses = { sessionReserveServerMb: 800, sessionReserveClientMb: 1200 };
  check(q.sessionReserveMb(ses, 1) === 2000 && q.sessionReserveMb(ses, 2) === 3200, "session reserve per client count");
  // The working-set trim touches only live pids a session recorded.
  check(pool.sessionPids({ serverPid: process.pid, clients: [{ pid: 2147483000 }, { pid: 0 }] }).join() === String(process.pid), "sessionPids kept a dead or empty pid");
  check(pool.sessionPids({ serverPid: process.pid, clients: [], stoppedAt: "x" }).length === 0 && pool.sessionPids(null).length === 0, "sessionPids listed a stopped session");
  check(trimScript([4242, 0, -1]).includes("@(4242)") && !trimScript([4242, 0]).includes("@(4242,"), "trimScript passed a bad pid to EmptyWorkingSet");
  check(trimScript([]) === "", "trimScript of nothing is not empty");
  const sesLow = { ...ses, sessionReserve: { lowspec: { serverMb: 500, clientMb: 600 } } };
  check(q.sessionReserveMb(sesLow, 2, "lowspec") === 1700 && q.sessionReserveMb(sesLow, 2) === 3200 && q.sessionReserveMb(sesLow, 2, "full") === 3200 && q.sessionReserveMb(ses, 1, "lowspec") === 2000, "session reserve per profile (a profile without numbers uses the full ones)");
  check(q.ramVerdict({ running: 1, freeMb: 3200, minFreeMb: 1500, reserveMb: q.sessionReserveMb(sesLow, 1, "lowspec") }).ok && !q.ramVerdict({ running: 1, freeMb: 3200, minFreeMb: 1500, reserveMb: q.sessionReserveMb(sesLow, 1, "full") }).ok, "a lowspec session does not fit sooner than a full one under the same free RAM");
  check(q.ramVerdict({ running: 1, freeMb: 3600, minFreeMb: 1500, reserveMb: 2000 }).ok && !q.ramVerdict({ running: 1, freeMb: 3400, minFreeMb: 1500, reserveMb: 2000, pendingMb: 2000 }).ok, "RAM gate ignores the reserve or the sessions still booting");
  check(!q.ramVerdict({ running: 1, freeMb: 3400, minFreeMb: 1500, reserveMb: 2000, pendingMb: 2000 }).ok && /for the session/.test(q.ramVerdict({ running: 1, freeMb: 3000, minFreeMb: 1500, reserveMb: 2000 }).reason), "RAM wait reason lacks the session reserve");
  const T0 = Date.parse("2026-01-01T00:00:00Z");
  const tk = (file, priority, minAgo, lane = "test") => ({ file, priority, lane, at: new Date(T0 - minAgo * 60000).toISOString(), machines: ["local"] });
  const min20 = 20 * 60000;
  check(q.blocks(tk("s", "normal", 9, "session"), tk("t", "normal", 1, "session"), lanes2, Date.parse("2026-01-01T00:00:00Z"), 20 * 60000) === true, "an older session ticket does not count toward the lane queue");
  const lowOld = tk("1-low", "low", 5);
  const normalNew = tk("2-normal", "normal", 1);
  check(q.queueOrder([lowOld, normalNew], T0, min20).map((t) => t.file).join() === "2-normal,1-low", "a queued low job was not overtaken by a normal one");
  check(q.queueOrder([normalNew, tk("3-high", "high", 0)], T0, min20)[0].file === "3-high", "high does not go first");
  check(q.queueOrder([tk("b", "normal", 2), tk("a", "normal", 3)], T0, min20)[0].file === "a", "equal priority is not FIFO");
  const lowAged = tk("1-low", "low", 25);
  check(q.queueOrder([lowAged, normalNew], T0, min20).map((t) => t.file).join() === "1-low,2-normal", "a low job waiting past the promote limit was not promoted");
  check(q.effectiveRank(tk("x", "low", 45), T0, min20) === 2 && q.effectiveRank(tk("x", "high", 99), T0, min20) === 2, "promotion is not one level per period, capped at high");
  check(q.blocks(tk("s", "normal", 9, "session"), tk("t", "normal", 1, "test"), lanes, T0, min20) === false, "a session ticket blocks a test on separate lanes");
  check(q.blocks(tk("s", "normal", 9, "session"), tk("t", "normal", 1, "test"), { ...lanes, lanes: null }, T0, min20) === true, "a session ticket does not block a test on a shared lane");
  check(q.blocks({ ...tk("old", "normal", 9), lane: undefined }, tk("z", "normal", 1, "session"), lanes, T0, min20) === true, "a ticket from a CLI without lanes is not a server-2001 contender");
  // Backfill: a head job stuck on RAM (3-client session) does not block a small job behind it.
  const bigHead = { ...tk("1-big", "normal", 5, "session"), stuck: "ram", needMb: 5100, clients: 3 };
  const small = tk("2-small", "normal", 1, "session");
  check(q.blocks(bigHead, small, lanes, T0, min20, { starveMs: min20, freeMb: 3400 }) === false, "a RAM-stuck head still blocks a small job behind it");
  check(q.blocks({ ...bigHead, stuck: undefined }, small, lanes, T0, min20) === true, "a head that has not tried must still block (plain FIFO)");
  check(q.blocks({ ...bigHead, stuck: "lane" }, small, lanes, T0, min20, { starveMs: min20, freeMb: 3400 }) === true, "a lane-stuck head loses its turn to a job wanting the same lane");
  check(q.blocks({ ...bigHead, lane: "session", stuck: "lane" }, tk("3-t", "normal", 1, "test"), { ...lanes, lanes: null }, T0, min20, { starveMs: min20, freeMb: 3400 }) === true, "shared-lane head lost its turn");
  // Starvation: after 20 min the head holds its place once the RAM it needs is there, not before.
  const oldHead = { ...bigHead, at: new Date(T0 - 25 * 60000).toISOString() };
  // Backfill keeps going only until the head starves: then it drains its machine (no job that
  // would eat the RAM it waits for starts, tests on their own lanes included) as long as draining
  // can help it, that is its need fits in free RAM plus what the pool's jobs there hold.
  check(q.blocks(oldHead, small, lanes, T0, min20, { starveMs: min20, freeMb: 3400, heldMb: 3000 }) === true, "a starved RAM head was still passed by smaller jobs (it would starve)");
  check(q.blocks(oldHead, small, lanes, T0, min20, { starveMs: min20, freeMb: 5200 }) === true, "a starved head with its RAM does not reserve the lane");
  check(q.blocks(oldHead, small, lanes, T0, min20, { starveMs: min20, freeMb: 1000, heldMb: 500 }) === false, "a starved head that cannot fit even on an empty machine drains it anyway");
  check(q.blocks(oldHead, tk("3-t", "normal", 1, "test"), lanes, T0, min20, { starveMs: min20, freeMb: 3400, heldMb: 3000 }) === true, "a starved RAM head does not hold back a test on its own lane (tests eat the same RAM)");
  check(q.blocks(bigHead, tk("3-t", "normal", 1, "test"), lanes, T0, min20, { starveMs: min20, freeMb: 3400, heldMb: 3000 }) === false, "a RAM head that has not starved holds back tests on their own lanes");
  check(q.waitReason(bigHead, 0, { now: T0, starveMs: min20 }) === "ram 3-client: needs 5.0 GB free" && q.waitReason({ stuck: "lane" }) === "lane" && q.waitReason({}, 2) === "behind 2", `waitReason text (${q.waitReason(bigHead, 0, { now: T0, starveMs: min20 })})`);
  check(q.waitReason({ ...bigHead, profile: "full", machines: ["local", "lf-testbox"] }, 0, { now: T0, starveMs: min20, freeMbOf: (n) => ({ local: 1126, "lf-testbox": 2867 })[n] }) === "ram 3-client full: needs 5.0 GB free, local has 1.1, lf-testbox has 2.8", "waitReason does not name the RAM each machine has");
  check(q.waitReason({ ...bigHead, profile: "lowspec", clients: 2, needMb: 3700, machines: ["local", "lf-testbox"], busyOn: ["lf-testbox"] }, 0, { now: T0, starveMs: min20, freeMbOf: (n) => ({ local: 1126, "lf-testbox": 6300 })[n] }) === "ram 2-client lowspec: needs 3.6 GB free, local has 1.1; every session lane taken on lf-testbox", "waitReason blames RAM on a machine whose lanes are all taken");
  check(/starved, so it holds its place/.test(q.waitReason(oldHead, 0, { now: T0, starveMs: min20 })), "waitReason does not say a starved head holds its place");
  // A machine is never over-committed: even the first server there must fit in what is free.
  // 2026-11-14: the floor gated only a second server; this PC at 0.4 GB free kept taking its first run.
  check(!q.ramVerdict({ running: 0, freeMb: 2000, minFreeMb: 1500, reserveMb: 2300 }).ok && !q.ramVerdict({ running: 0, freeMb: 2400, minFreeMb: 1500, reserveMb: 2300 }).ok && q.ramVerdict({ running: 0, freeMb: 3800, minFreeMb: 1500, reserveMb: 2300 }).ok, "the first session on a machine started without the RAM it needs plus the floor");
  check(!q.ramVerdict({ running: 0, freeMb: 3800, minFreeMb: 1500, reserveMb: 2300, pendingMb: 600 }).ok, "the first-server check ignores sessions still booting");
  check(!q.ramVerdict({ running: 0, freeMb: 400, minFreeMb: 1500 }).ok && q.ramVerdict({ running: 0, freeMb: 1500, minFreeMb: 1500 }).ok, "the first test server on a starved machine (0.4 GB free) was admitted");
  // Estimated start: the (ahead+1)-th lane release, then rounds of a typical hold.
  check(q.estimateStart([T0 + 5000, T0, T0 + 3000], 0) === T0 && q.estimateStart([T0 + 5000, T0, T0 + 3000], 2) === T0 + 5000 && q.estimateStart([T0, T0 + 1000], 3, 60000) === T0 + 61000 && q.estimateStart([], 0) === null, "estimateStart");
  check(q.projectedRelease({ atMs: T0 - 60000, now: T0, typicalMs: 300000 }) === T0 + 240000, "projectedRelease: start plus the typical hold");
  check(q.projectedRelease({ atMs: T0 - 600000, now: T0, typicalMs: 300000, capMs: 1500000 }) === T0 + 150000, "projectedRelease: an overrunning job gets half a hold more");
  check(q.projectedRelease({ atMs: T0 - 1400000, now: T0, typicalMs: 300000, capMs: 1500000 }) === T0 + 100000, "projectedRelease ignores the hold cap");
  {
    // #563: a late join is RAM-gated like `up`: trim first, refuse (one line) when still under the floor.
    const jroot = scratchDir("lf-join-");
    const run = (freeSeq, trimGain) => {
      let free = freeSeq, trims = 0;
      return { r: pool.gateJoin(jroot, 800, { freeMb: () => free, trim: () => { trims++; free += trimGain; return 3; } }), trims };
    };
    const min = pool.poolSettings(jroot).minFreeMb;
    const fits = run(min + 900, 0);
    const trimmedFits = run(min + 100, 1500);
    const refused = run(165, 100);
    check(fits.r.ok && fits.trims === 0, "a join with room trims anyway or is refused");
    check(trimmedFits.r.ok && trimmedFits.trims === 1 && trimmedFits.r.trimmed === 3, "a short join does not trim idle sessions then pass");
    check(!refused.r.ok && refused.trims === 1 && /would be under/.test(refused.r.reason) && !refused.r.reason.includes(String.fromCharCode(10)), "a join that cannot fit after the trim is not refused with a one-line reason");
    rmSync(jroot, { recursive: true, force: true });
  }
  check(q.ramVerdict({ running: 1, freeMb: 1000, minFreeMb: 1500, reserveMb: 3600 }).needMb === 5100, "ramVerdict does not report needMb");
  check(!q.ramVerdict({ running: 0, freeMb: 100, minFreeMb: 1500 }).ok && !q.ramVerdict({ running: 1, freeMb: 1000, minFreeMb: 1500 }).ok && q.ramVerdict({ running: 1, freeMb: 2000, minFreeMb: 1500 }).ok, "RAM gate verdicts");

  // Aging is the fair share: a low job that waited 40 min is "high" and, arriving first, goes ahead of new
  // normal and new high jobs; at 61 min it still does. (The film job's real starvation was the wait cap and the
  // restart of its age on every retry: see queuedSince.)
  check(q.queueOrder([tk("2-high", "high", 0), tk("1-low", "low", 61)], T0, min20)[0].file === "1-low", "a low job waiting 61 min did not go ahead of a new high one");
  check(q.queueOrder([tk("2-normal", "normal", 1), tk("1-low", "low", 61)], T0, min20)[0].file === "1-low", "a low job waiting 61 min did not go ahead of a new normal one");
  check(q.queueOrder([tk("2-high", "high", 0), tk("1-low", "low", 30)], T0, min20)[0].file === "2-high", "a low job waiting 30 min already went ahead of a new high one");
  // Hold verdicts and the --hold clamp.
  const hv = (o) => q.holdVerdict({ heldSinceMs: T0 - 25 * 60000, capMin: 20, graceMin: 5, warnedAtMs: NaN, waiting: true, now: T0, ...o }).phase;
  check(hv({}) === "warn" && hv({ waiting: false }) === "ok" && hv({ capped: false }) === "ok" && hv({ capMin: 30 }) === "ok", "holdVerdict: warn / no waiter / no stamp / under cap");
  check(hv({ warnedAtMs: T0 - 2 * 60000 }) === "grace" && hv({ warnedAtMs: T0 - 5 * 60000 }) === "close", "holdVerdict: grace and close");
  const lim = { holdMin: 20, maxMin: 45 };
  check(q.clampHoldMin(undefined, lim) === 20 && q.clampHoldMin(30, lim) === 30 && q.clampHoldMin(90, lim) === 45 && q.clampHoldMin(5, lim) === 20, "clampHoldMin");
  const st = q.sessionStats([{ waitS: 60, heldS: 600, boots: 1, closedBy: "owner" }, { waitS: 180, heldS: 1800, boots: 3, closedBy: "hold-cap" }]);
  check(st.avgWaitS === 120 && st.avgHeldS === 1200 && st.avgBoots === 2 && st.closed.owner === 1 && st.closed["hold-cap"] === 1, "sessionStats averages");

  const rdir = scratchDir("lf-pool-lanes-");
  const live = spawn(process.execPath, ["-e", "setTimeout(()=>{},120000)"], { stdio: "ignore", windowsHide: true });
  const rLockDir = join(rdir, "tmp", "wt", "locks");
  mkdirSync(rLockDir, { recursive: true });
  gitSync(["init", "-q", rdir], { windowsHide: true });
  writeFileSync(join(rdir, "lf.local.json"), JSON.stringify({ pool: { machines: [{ name: "lf-testbox", disabled: true }, { name: "local", lanes: { test: 1 } }] } }));
  const hold = (name, extra = {}) => writeFileSync(join(rLockDir, `${name}.lock`), JSON.stringify({ pid: live.pid, at: new Date().toISOString(), name, root: rdir, slug: "holder", ...extra }));
  const envKeys = ["LF_POOL_MIN_FREE_MB", "LF_POOL_PROMOTE_MIN", "LF_POOL_SESSION_IDLE_MIN", "LF_POOL_SESSION_RESERVE_SERVER_MB", "LF_POOL_SESSION_RESERVE_CLIENT_MB"];
  // The queue tests below take session lanes on this PC: its real free RAM must not decide them.
  process.env.LF_POOL_SESSION_RESERVE_SERVER_MB = "1";
  process.env.LF_POOL_SESSION_RESERVE_CLIENT_MB = "1";
  try {
    // RAM gate on a real lane: a second concurrent server waits under the floor.
    hold("server-2001", { purpose: "session" });
    const lane1 = q.lanesFor(lanes, "test")[0];
    const blocked = {};
    check(pool.tryLocal(rdir, lanes, lane1, {}, { freeMb: 900, blocked }) === null && !!blocked.ram, "RAM gate: a second server started with 0.9 GB free");
    // the young session lock above counts by its peak (server 0.7 + client 1.2 GB), not the 1 MB the env reserve overrides name
    const t1 = pool.tryLocal(rdir, lanes, lane1, { slug: "t" }, { freeMb: 6000 });
    check(!!t1 && pool.heldLocalSlot() === t1 && t1.port === 2002, "test lane slot: wrong lock, port, or not recorded as held");
    if (t1) t1.release();
    check(pool.heldLocalSlot() === null, "release did not clear the held slot");

    // Self-deadlock: the only slot held by the caller's own session fails fast; lanes and other worktrees do not.
    const shared = { name: "local", via: "local", slots: 1, lanes: null };
    check(/own session/.test(pool.selfDeadlock(rdir, [shared], "test") ?? ""), "own session on the only slot: no fail-fast");
    check(pool.selfDeadlock(rdir, [lanes], "test") === null, "own session with free test lanes: fail-fast anyway");
    hold("server-2001", { purpose: "session", root: join(rdir, "other") });
    check(pool.selfDeadlock(rdir, [shared], "test") === null, "another worktree's session: fail-fast anyway");
    rmSync(join(rLockDir, "server-2001.lock"), { force: true });

    // Priority order through the real queue (one test lane): low queued first, normal second.
    process.env.LF_POOL_MIN_FREE_MB = "1";
    process.env.LF_POOL_PROMOTE_MIN = "60";
    hold("server-test-1", { purpose: "test only" });
    const order = [];
    const run = async (label, priority, extra = {}) => {
      const slot = await pool.acquireSlot(rdir, { mode: "local", purpose: "test only", priority, waitMs: 60000, ...extra });
      order.push(label);
      await new Promise((r) => setTimeout(r, 300));
      slot.release();
    };
    // Wait on the queue tickets, not on fixed sleeps: under load a request can take longer than any fixed delay to
    // write its ticket, and the order assertions assume the tickets are there (and, below, how old they are).
    const ticketsAtLeast = async (n) => {
      const wait = ownDeadline(60000);
      try {
        while (pool.liveTickets(rdir).length < n) {
          if (wait.over) throw new Error(`queue: ${n} ticket(s) never appeared`);
          await new Promise((r) => setTimeout(r, 25));
        }
      } finally {
        wait.stop();
      }
    };
    const pLow = run("low", "low");
    await ticketsAtLeast(1);
    const pNormal = run("normal", "normal");
    await ticketsAtLeast(2);
    rmSync(join(rLockDir, "server-test-1.lock"), { force: true });
    await Promise.all([pLow, pNormal]);
    check(order.join() === "normal,low", `priority: a queued low went before a later normal (${order.join()})`);

    // Promotion: the low job waited past the limit, so a later normal does not overtake it.
    process.env.LF_POOL_PROMOTE_MIN = "0.02";
    hold("server-test-1", { purpose: "test only" });
    order.length = 0;
    const pLow2 = run("low", "low", { queuedAt: Date.now() - 10 * 60000 }); // a ticket 10 min old against a 1.2 s limit: no sleeping to age it
    await ticketsAtLeast(1);
    const pNormal2 = run("normal", "normal");
    await ticketsAtLeast(2);
    rmSync(join(rLockDir, "server-test-1.lock"), { force: true });
    await Promise.all([pLow2, pNormal2]);
    check(order.join() === "low,normal", `promotion: a low job past the promote limit was overtaken (${order.join()})`);

    // Lease reaper: idle past the limit while a job waits is closed; driven or leased is not.
    const sdir = join(rdir, "session");
    mkdirSync(sdir, { recursive: true });
    const oldIso = new Date(Date.now() - 20 * 60000).toISOString();
    writeFileSync(join(sdir, "session.json"), JSON.stringify({ startedAt: oldIso, readyAt: oldIso }));
    hold("server-2001", { purpose: "session", at: oldIso });
    const waiting = [{ pid: process.pid, lane: "session", waitingOn: ["server-2001"] }];
    const closed = [];
    const reap = (tickets, extra = {}) => pool.reapIdleSessions(rdir, [lanes], tickets, { sessionIdleMin: 15, promoteMin: 20, minFreeMb: 1 }, { sessionDir: sdir, close: (i) => closed.push(i.pid), ...extra });
    check(reap([]).length === 0, "reaper closed a session nobody waits for");
    check(pool.reapIdleSessions(rdir, [lanes], [], { sessionIdleMin: 15, sessionIdleMaxMin: 18, promoteMin: 20, minFreeMb: 1 }, { sessionDir: sdir, close: () => {}, now: Date.now() + 60000 }).length === 1, "a session idle past sessionIdleMaxMin was kept with nobody waiting");
    writeFileSync(join(sdir, "lease.json"), JSON.stringify({ lastCommandAt: new Date().toISOString() }));
    check(reap(waiting).length === 0, "reaper closed a session that just ran a command");
    writeFileSync(join(sdir, "lease.json"), JSON.stringify({ lastCommandAt: oldIso, leaseUntil: new Date(Date.now() + 600000).toISOString() }));
    check(reap(waiting).length === 0, "reaper closed a session under an explicit lease");
    writeFileSync(join(sdir, "lease.json"), JSON.stringify({ lastCommandAt: oldIso }));
    check(reap(waiting, { now: Date.now() - 19 * 60000 }).length === 0, "reaper closed a session under the idle limit");
    check(reap(waiting).length === 1 && closed.length === 1, "reaper did not close a session idle 20 min (limit 15) with a job waiting");
    check(existsSync(join(sdir, "reaped.json")), "reaper left no note for the session's agent");

    // Sessions flow like a river (defaults 3 min idle with a waiter, 5 min with nobody; a command resets the clock).
    {
      const ds = pool.poolSettings(rdir);
      check(ds.sessionIdleMin === 3 && ds.sessionIdleMaxMin === 5 && ds.sessionHoldMin === 10 && ds.sessionGraceMin === 2 && ds.sessionHoldMaxMin === 20, `river defaults are wrong (${ds.sessionIdleMin}/${ds.sessionIdleMaxMin} idle, ${ds.sessionHoldMin}/${ds.sessionGraceMin}/${ds.sessionHoldMaxMin} hold)`);
      const closedD = [];
      const lastCmd = (min) => writeFileSync(join(sdir, "lease.json"), JSON.stringify({ lastCommandAt: new Date(Date.now() - min * 60000).toISOString() }));
      const reapD = (tickets) => pool.reapIdleSessions(rdir, [lanes], tickets, ds, { sessionDir: sdir, close: (i) => closedD.push(i.pid) }).length;
      lastCmd(4);
      check(reapD([]) === 0, "a session idle 4 min with nobody waiting was closed (limit 5)");
      lastCmd(6);
      check(reapD([]) === 1, "a session idle 6 min with nobody waiting was kept (limit 5)");
      lastCmd(2);
      check(reapD(waiting) === 0, "a session idle 2 min with a job waiting was closed (limit 3)");
      lastCmd(4);
      check(reapD(waiting) === 1, "a session idle 4 min with a job waiting was kept (limit 3)");
      lastCmd(0);
      check(reapD(waiting) === 0, "a harness command did not reset the idle clock");
    }

    // Hold cap: a driven (not idle) session past its cap with a session request waiting is warned once,
    // then closed after the grace; no waiter, no holdCap stamp, or a raised --hold means no close.
    {
      const lease = () => JSON.parse(readFileSync(join(sdir, "lease.json"), "utf8"));
      const heldIso = new Date(Date.now() - 25 * 60000).toISOString();
      const setSession = (extra = {}) => writeFileSync(join(sdir, "session.json"), JSON.stringify({ startedAt: heldIso, readyAt: heldIso, heldSince: heldIso, holdCap: true, holdMin: 20, waitS: 12.5, priority: "normal", boots: 2, bootS: [23, 22], expectClients: 1, mission: "playtest", ...extra }));
      const driven = () => writeFileSync(join(sdir, "lease.json"), JSON.stringify({ lastCommandAt: new Date().toISOString() }));
      const sessWait = [{ pid: process.pid, lane: "session", waitingOn: ["server-2001"] }];
      const settings = { sessionIdleMin: 15, promoteMin: 20, minFreeMb: 1, sessionHoldMin: 20, sessionGraceMin: 5, sessionHoldMaxMin: 45 };
      const reapHold = (tickets, extra = {}) => pool.reapIdleSessions(rdir, [lanes], tickets, settings, { sessionDir: sdir, close: (i) => closed.push(i.pid), ...extra });
      hold("server-2001", { purpose: "session", at: heldIso, slug: "holder" });
      closed.length = 0;
      rmSync(join(sdir, "reaped.json"), { force: true });
      setSession();
      driven();
      check(reapHold([]).length === 0 && !existsSync(join(sdir, "reaped.json")), "hold cap closed a session nobody waits for");
      check(reapHold([{ pid: process.pid, lane: "test", waitingOn: ["server-2001"] }]).length === 0 && !lease().holdWarnedAt, "hold cap warned for a test job (only a session request counts)");
      check(reapHold(sessWait).length === 0 && closed.length === 0, "hold cap closed a session on the first pass (it must warn first)");
      check(!!lease().holdWarnedAt, "hold cap did not stamp the warning");
      const w1 = takeHoldWarning(sdir);
      check(/^session: 1 waiting; finish and run .*session.mjs down.* within 5 min/.test(w1), `warning line is wrong: '${w1}'`);
      check(takeHoldWarning(sdir) === "", "the hold warning showed twice");
      // The waiter polls every ~10 s; simulate polls 50 s apart. Not closed inside the grace, closed at 5 min.
      const t0 = Date.now();
      let early = 0;
      for (let k = 1; k <= 5; k++) early += reapHold(sessWait, { now: t0 + k * 50000 }).length;
      check(early === 0 && closed.length === 0, "hold cap closed a session inside the 5 min grace");
      const late = reapHold(sessWait, { now: t0 + 6 * 50000 });
      check(late.length === 1 && late[0].kind === "hold-cap" && closed.length === 1, "hold cap did not close a session 6 min after the warning");
      check(JSON.parse(readFileSync(join(sdir, "reaped.json"), "utf8")).kind === "hold-cap", "reaped.json does not say hold-cap");
      const runsText = readFileSync(join(rdir, "tmp", "wt", "pool", "runs.jsonl"), "utf8");
      const rec = runsText.split(String.fromCharCode(10)).filter(Boolean).map((l) => JSON.parse(l)).filter((r) => r.kind === "session").at(-1);
      check(rec && rec.closedBy === "hold-cap" && rec.boots === 2 && rec.waitS === 12.5 && rec.heldS >= 1490 && rec.slug === "holder", `session record is wrong: ${JSON.stringify(rec)}`);
      check(runsText.includes('"kind":"hold-cap"'), "hold-cap close not logged as a reclaim");
      // No stamp (a session started before the cap): never warned or closed.
      rmSync(join(sdir, "reaped.json"), { force: true });
      setSession({ holdCap: undefined });
      driven();
      check(reapHold(sessWait, { now: Date.now() + 10 * 60000 }).length === 0 && !lease().holdWarnedAt, "hold cap judged a session started before the cap existed");
      // --hold 45: not past its cap at 25 min.
      setSession({ holdMin: 45 });
      driven();
      check(reapHold(sessWait).length === 0 && !lease().holdWarnedAt, "hold cap ignored the session's raised --hold");
      // Waiters left for over a minute: the warning is void and the grace starts again.
      setSession();
      driven();
      reapHold(sessWait);
      const old = lease();
      writeFileSync(join(sdir, "lease.json"), JSON.stringify({ ...old, lastCommandAt: new Date().toISOString(), holdSeenAt: new Date(Date.now() - 5 * 60000).toISOString(), holdWarnedAt: new Date(Date.now() - 10 * 60000).toISOString() }));
      check(reapHold(sessWait).length === 0, "a warning whose waiters left closed the session at once");

      // A proof or restart in progress (a fresh heartbeat, tools/lib/session-heartbeat.mjs) is never closed under it:
      // not as idle, not by the hold cap once the grace is over; a stale heartbeat or a hung proof past the extra window is.
      // 2026-11-27: two sessions were closed as idle 5-6 min after `ready` while their agent's command waited.
      {
        const busySettings = { ...settings, sessionBusyExtraMin: 20 };
        const reapBusy = (lease, held = 25) => {
          const at = new Date(Date.now() - held * 60000).toISOString();
          writeFileSync(join(sdir, "session.json"), JSON.stringify({ startedAt: at, readyAt: at, heldSince: at, holdCap: true, holdMin: 20 }));
          writeFileSync(join(sdir, "lease.json"), JSON.stringify(lease));
          rmSync(join(sdir, "reaped.json"), { force: true });
          return pool.reapIdleSessions(rdir, [lanes], sessWait, busySettings, { sessionDir: sdir, close: (i) => closed.push(i.pid) }).length;
        };
        const iso = (offMs) => new Date(Date.now() + offMs).toISOString();
        const warned = { holdSeenAt: iso(0), holdWarnedAt: iso(-10 * 60000) };
        check(reapBusy({ lastCommandAt: iso(-30 * 60000), busyUntil: iso(60000), ...warned }) === 0, "a session with a fresh heartbeat was closed (idle or hold cap) under its running proof");
        check(reapBusy({ lastCommandAt: iso(-30 * 60000) }) === 1, "a session idle 30 min with no heartbeat was kept");
        check(reapBusy({ lastCommandAt: iso(-30 * 60000), busyUntil: iso(-20 * 60000) }) === 1, "a session whose heartbeat stopped 20 min ago was kept as busy");
        check(reapBusy({ lastCommandAt: iso(0), busyUntil: iso(-1000), ...warned }) === 1, "a driven session past its hold cap and grace, heartbeat gone, was kept");
        check(reapBusy({ lastCommandAt: iso(0), busyUntil: iso(60000), ...warned }, 50) === 1, "a hung proof (heartbeat on, 50 min held, cap 20 + 5 + 20) kept its lane for ever");
      }
    }

    // Short timeout end to end: a queued session request closes an idle session and takes the slot.
    process.env.LF_POOL_SESSION_IDLE_MIN = "0.03";
    process.env.LF_POOL_REAP_MS = "300"; // the queued request sweeps for idle sessions every 10 s by default
    const idleIso = new Date().toISOString();
    writeFileSync(join(sdir, "session.json"), JSON.stringify({ startedAt: idleIso, readyAt: idleIso }));
    rmSync(join(sdir, "lease.json"), { force: true });
    hold("server-2001", { purpose: "session", at: idleIso, root: join(rdir, "nosuch") });
    const t0 = Date.now();
    // No tight upper bound: spawn latency under a loaded gate stretched this to 40 s. The proof that the short limit
    // applied is that the request got the lane at all: the default idle limit is 5 min, past the wait budget below.
    const got = pool.acquireSessionLaneSync(rdir, { waitMs: 240000, meta: { slug: "next" } });
    const waited = Date.now() - t0;
    delete process.env.LF_POOL_REAP_MS;
    check(!!got && waited > 1500 && waited < 200000, `idle session reaped after ${waited} ms (the 0.03 min limit, not the 5 min default)`);
    if (got) {
      const lockInfo = JSON.parse(readFileSync(join(rLockDir, "server-2001.lock"), "utf8"));
      check(lockInfo.pid === process.pid && lockInfo.purpose === "session", "the session slot is not held by the new request");
      rmSync(join(rLockDir, "server-2001.lock"), { force: true });
    }
    // Backfill, end to end: a 3-client head waiting on RAM does not hold up a small request, and once it
    // has waited past the starvation limit (with its RAM there) it does.
    {
      const qd = join(rdir, "tmp", "wt", "pool", "queue");
      mkdirSync(qd, { recursive: true });
      const headFile = join(qd, "000000000000001-0000001-aaaaaa.json");
      const head = (ageMin) => ({ pid: process.pid, at: new Date(Date.now() - ageMin * 60000).toISOString(), slug: "big", purpose: "session", root: rdir, pinned: true, lane: "session", priority: "normal", waitingOn: ["server-2001", "ram"], machines: ["local"], clients: 3, stuck: "ram", needMb: 1 });
      writeFileSync(headFile, JSON.stringify(head(2)));
      let small = null;
      try {
        small = pool.acquireSessionLaneSync(rdir, { waitMs: 5000, meta: { slug: "small" } });
      } catch {}
      check(!!small, "backfill: a small session request waited behind a RAM-stuck head");
      rmSync(join(rLockDir, "server-2001.lock"), { force: true });
      writeFileSync(headFile, JSON.stringify(head(25)));
      let late = null;
      try {
        late = pool.acquireSessionLaneSync(rdir, { waitMs: 1500, meta: { slug: "small2" } });
      } catch {}
      check(!late, "starvation: a starved head's lane was taken by a small request");
      if (late) rmSync(join(rLockDir, "server-2001.lock"), { force: true });
      rmSync(headFile, { force: true });
    }
    // A retried request keeps the age of the one it replaces (a timed-out `up --wait` used to start over), and a
    // request that gets the slot forgets it.
    delete process.env.LF_POOL_SESSION_IDLE_MIN;
    // (the reap above taskkilled `live`; this holder is a fresh process)
    const live2 = spawn(process.execPath, ["-e", "setTimeout(()=>{},60000)"], { stdio: "ignore", windowsHide: true });
    // Wait until the holder really runs: a loaded runner can take seconds to start it, and a lock whose pid is
    // not yet (or no longer) a live process is, by the pool's own rule, a stale lock the next acquirer takes.
    await new Promise((resolveSpawn, rejectSpawn) => {
      live2.once("spawn", resolveSpawn);
      live2.once("error", rejectSpawn);
    });
    writeFileSync(join(rLockDir, "server-2001.lock"), JSON.stringify({ pid: live2.pid, at: new Date().toISOString(), name: "server-2001", root: join(rdir, "nosuch"), slug: "other", purpose: "session" }));
    const qfile = join(rdir, "tmp", "wt", "pool", "queued.json");
    const tryUp = () => {
      try {
        pool.acquireSessionLaneSync(rdir, { waitMs: 1200, meta: { slug: "retry" } });
        return "got";
      } catch {
        return "timeout";
      }
    };
    const heldLock = () => {
      try {
        return readFileSync(join(rLockDir, "server-2001.lock"), "utf8");
      } catch (e) {
        return `unreadable (${e.code})`;
      }
    };
    // The message names the holder and its lock so a failure on a loaded runner says why the lane was free.
    const lockBefore = heldLock();
    const firstTry = tryUp();
    check(firstTry === "timeout", `a session request got a held lane (holder pid ${live2.pid}, alive ${wtLib.pidAlive(live2.pid)}; lock before: ${lockBefore}; after: ${heldLock()})`);
    const first = JSON.parse(readFileSync(qfile, "utf8")).retry?.at;
    await new Promise((r) => setTimeout(r, 1100));
    check(tryUp() === "timeout" && JSON.parse(readFileSync(qfile, "utf8")).retry.at === first, "a retried session request did not keep its first age");
    const stale = JSON.parse(readFileSync(qfile, "utf8"));
    stale.retry.seenAt = new Date(Date.now() - 20 * 60000).toISOString();
    writeFileSync(qfile, JSON.stringify(stale));
    tryUp();
    check(JSON.parse(readFileSync(qfile, "utf8")).retry.at !== first, "a request last seen 20 min ago kept its old age");
    live2.kill();
    rmSync(join(rLockDir, "server-2001.lock"), { force: true });
    check(tryUp() === "got" && !JSON.parse(readFileSync(qfile, "utf8")).retry, "a request that got the slot kept its queue age");
    rmSync(join(rLockDir, "server-2001.lock"), { force: true });
    check(readFileSync(join(rdir, "tmp", "wt", "pool", "runs.jsonl"), "utf8").includes('"kind":"idle-session"'), "idle-session reap not logged in runs.jsonl");
  } catch (e) {
    failures.push(`lanes section threw: ${e.message}`);
  } finally {
    for (const k of envKeys) delete process.env[k];
    try {
      live.kill();
    } catch {}
    rmSync(rdir, { recursive: true, force: true });
  }
} finally {
  rmSync(dir, { recursive: true, force: true });
}
});

section("run folders, retention, budgets, lane env, bundle checkout", async () => {
try {
  gitSync(["init", "-q", dir], { windowsHide: true });
  // what the earlier part of this story declared and the rest still reads
  const local = { name: "local", via: "local", slots: 1 };
  const lanes = { name: "local", via: "local", slots: 1, lanes: { test: 2, session: 1 } };
  const T0 = Date.parse("2026-01-01T00:00:00Z");
  // #542: three stacked requests from one worktree are one queue entry; the older ones are dropped.
  {
    const sk = (file, slug, pid, lane = "session") => ({ file, slug, pid, lane, at: new Date(T0).toISOString() });
    const three = [sk("1", "shots-pick", 11), sk("2", "shots-pick", 12), sk("3", "shots-pick", 13), sk("4", "other", 14)];
    const sup = q.supersededTickets(three, three[2]);
    check(sup.drop.join() === "1,2", "3 requests from one worktree do not collapse to the newest (drops " + sup.drop.join() + ")");
    check(q.supersededTickets(three, three[3]).drop.length === 0, "another worktree's request was dropped as a duplicate");
    check(q.supersededTickets([sk("1", "a", 1, "test"), sk("2", "a", 2, "test")], sk("2", "a", 2, "test")).drop.length === 0, "test-lane tickets were collapsed");
    check([...q.duplicateSessionTickets(three)].join() === "2,3", "pool status does not mark the duplicate session tickets");
    // end to end through the real queue dir: 3 live tickets from one worktree collapse to the newest
    const kids = [0, 1].map(() => spawn(process.execPath, ["-e", "setTimeout(()=>{},30000)"], { stdio: "ignore", windowsHide: true }));
    try {
      const body = (pid) => ({ pid, at: new Date().toISOString(), slug: "dedupe-wt", purpose: "session", lane: "session", machines: ["local"], waitingOn: [] });
      const f1 = pool.writeTicket(dir, body(kids[0].pid), Date.now() - 2000);
      const f2 = pool.writeTicket(dir, body(kids[1].pid), Date.now() - 1000);
      const f3 = pool.writeTicket(dir, body(process.pid));
      const n = pool.collapseRetries(dir, f3, "dedupe-wt");
      const left = pool.liveTickets(dir).filter((t) => t.slug === "dedupe-wt").map((t) => t.file);
      check(n === 2 && left.length === 1 && left[0] === f3 && ![f1, f2].includes(left[0]), "3 stacked requests from one worktree are not one queue entry (left " + left.length + ")");
      pool.dropTicket(dir, f3);
    } finally {
      for (const k of kids) k.kill();
    }
  }
  // #675: old session folders are removed (never in use, film, or this checkout's), and a low disk refuses.
  {
    const base = scratchDir("lf-gc-");
    try {
      const nowMs = Date.now();
      const mk = (name, ageH, session) => {
        const d = join(base, name);
        mkdirSync(join(d, "client1"), { recursive: true });
        writeFileSync(join(d, "up.log"), "x");
        if (session) writeFileSync(join(d, "session.json"), JSON.stringify(session));
        const t = new Date(nowMs - ageH * 3600000);
        utimesSync(join(d, "up.log"), t, t);
        if (session) utimesSync(join(d, "session.json"), t, t);
        utimesSync(join(d, "client1"), t, t);
        utimesSync(d, t, t);
      };
      mk("wt-old", 30);
      mk("wt-new", 2);
      mk("wt-live", 30, { serverPid: 777, clients: [] });
      mk("wt-stopped", 30, { serverPid: 777, clients: [], stoppedAt: "x" });
      mk("wt-film-take", 30);
      mk("wt-mine", 30);
      // a junction inside an old folder must not be followed: its target survives
      const target = scratchDir("lf-gc-target-");
      writeFileSync(join(target, "keep.txt"), "keep");
      mk("wt-linked", 30);
      symlinkSync(target, join(base, "wt-linked", "link"), "junction");
      const t30 = new Date(nowMs - 30 * 3600000);
      utimesSync(join(base, "wt-linked"), t30, t30);
      const alive = (pid) => pid === 777;
      const plan = gc.planSessionGc(base, { now: nowMs, keepHours: 24, alive, skip: [join(base, "wt-mine")] });
      check(plan.remove.map((r) => r.name).sort().join() === "wt-linked,wt-old,wt-stopped", "gc plan removes the wrong folders: " + plan.remove.map((r) => r.name).sort().join());
      const orph = gc.planSessionGc(base, { now: nowMs, keepHours: 24, alive, skip: [join(base, "wt-mine")], orphan: (n) => n === "wt-new" || n === "wt-live" || n === "wt-film-take" });
      check(orph.remove.some((r) => r.name === "wt-new") && !orph.remove.some((r) => r.name === "wt-live" || r.name === "wt-film-take"), "gc orphan rule must remove a recent folder whose worktree is gone, never a live or film one");
      check(plan.keep.find((k) => k.name === "wt-live")?.why === "in use" && plan.keep.find((k) => k.name === "wt-film-take")?.why === "film" && plan.keep.find((k) => k.name === "wt-new")?.why === "recent", "gc kept reasons are wrong");
      const run = gc.runSessionGc(base, { now: nowMs, keepHours: 24, alive, skip: [join(base, "wt-mine")] });
      check(run.removed.length === 3 && !existsSync(join(base, "wt-old")) && existsSync(join(base, "wt-live")) && existsSync(join(base, "wt-film-take")) && existsSync(join(base, "wt-mine")) && existsSync(join(base, "wt-new")), "gc run did not remove exactly the old idle folders");
      check(existsSync(join(target, "keep.txt")), "gc followed a junction and deleted its target");
      rmSync(target, { recursive: true, force: true });
      check(gc.diskVerdict(3, 10) !== null && /free disk 3\.0 GB is under the 10 GB floor/.test(gc.diskVerdict(3, 10)) && gc.diskVerdict(50, 10) === null && gc.diskVerdict(null, 10) === null, "disk verdict does not refuse under the floor");
      const savedFloor = process.env.LF_POOL_MIN_FREE_DISK_GB;
      delete process.env.LF_POOL_MIN_FREE_DISK_GB;
      let refused = null;
      try {
        pool.hygieneGate(base, { log: () => {}, base, freeGb: 1 });
      } catch (e) {
        refused = e;
      }
      check(refused?.poolHeld && refused.refusal && /free disk/.test(refused.message), "hygiene gate does not refuse a start under the disk floor");
      let passed = true;
      try {
        pool.hygieneGate(base, { log: () => {}, base, freeGb: 500 });
      } catch {
        passed = false;
      }
      check(passed, "hygiene gate refused a start with plenty of disk");
      process.env.LF_POOL_MIN_FREE_DISK_GB = savedFloor;
      process.env.LF_POOL_MIN_FREE_DISK_GB = "600";
      process.env.LF_POOL_SESSION_KEEP_H = "7";
      check(pool.poolSettings(base).minFreeDiskGb === 600 && pool.poolSettings(base).sessionKeepHours === 7, "disk floor / keep hours are not configurable");
      delete process.env.LF_POOL_MIN_FREE_DISK_GB;
      delete process.env.LF_POOL_SESSION_KEEP_H;
      process.env.LF_POOL_MIN_FREE_DISK_GB = "0.001";
      delete process.env.LF_POOL_MIN_FREE_DISK_GB;
      check(pool.poolSettings(base).minFreeDiskGb === 5 && pool.poolSettings(base).sessionKeepHours === 24, "disk defaults are not 5 GB / 24 h");
      process.env.LF_POOL_MIN_FREE_DISK_GB = "0.001";
    } finally {
      rmSync(base, { recursive: true, force: true });
    }
  }
  // 4b2. runRoot: a machine's run and lane folders go under its "runRoot" (a second drive), else its clone's parent;
  // the GC scripts then find the clone by its own path, not as <parent>\Life-Framework.
  // red-proof 2026-11-17: with runParent ignoring runRoot "runRoot is not honoured: C:/LF/Life-Framework-rt-x".
  {
    const base = scratchDir("lf-runroot-");
    try {
      writeFileSync(join(base, "lf.local.json"), JSON.stringify({ pool: { machines: [{ name: "bx", via: "ssh", host: "bx", root: "C:/LF/Life-Framework", runRoot: "D:\\LF\\" }, { name: "by", via: "ssh", host: "by", root: "C:/LF/Life-Framework" }] } }));
      const ms = pool.loadMachines(base);
      const bx = ms.find((m) => m.name === "bx");
      const by = ms.find((m) => m.name === "by");
      check(bx && by && pool.remoteRunDir(bx, "x") === "D:/LF/Life-Framework-rt-x", `runRoot is not honoured: ${bx && pool.remoteRunDir(bx, "x")}`);
      check(pool.laneRunDir(bx, "server-test-1") === "D:/LF/Life-Framework-lane-server-test-1", "runRoot is not honoured by lane folders");
      check(pool.remoteRunDir(by, "x") === "C:/LF/Life-Framework-rt-x", "no runRoot: run folders left the clone's parent");
      const scan = rt.rtScanScript("D:/LF", 0, "C:/LF/Life-Framework");
      check(/\$parent = 'D:\\LF'/.test(scan) && /\$main = 'C:\\LF\\Life-Framework'/.test(scan), "rt scan does not use the clone path beside runRoot");
      check(/\$main = Join-Path \$parent 'Life-Framework'/.test(rt.rtRemoveScript("C:/LF", [])), "rt remove lost its default clone path");
    } finally {
      rmSync(base, { recursive: true, force: true });
    }
  }
  // 4c. remote run-folder GC (tools/lib/rt-gc.mjs): which folders, in which order, busy ones kept.
  {
    const base0 = scratchDir("lf-rtgc-");
    const NOW = 10_000_000_000;
    const ago = (min) => NOW - min * 60000;
    const ent = (name, idleMin, busy = null) => ({ dir: `C:\\LF\\${name}`, busy, lastMs: idleMin === null ? 0 : ago(idleMin) });
    const entries = [
      ent("Life-Framework-rt-recent", 30),
      ent("Life-Framework-rt-a", 300),
      ent("Life-Framework-rt-b", 120),
      ent("Life-Framework-rt-locked", 700, "lock"),
      ent("Life-Framework-rt-running", 900, "proc"),
      ent("Life-Framework-rt-next-s2", 800),
      ent("Life-Framework-rt-oldest", 1200),
      ent("Life-Framework-rt-unknown", null),
      ent("Life-Framework", 5000),
      ent("Life-Framework-ws-other", 5000),
    ];
    const plan = rt.planRtGc(entries, { now: NOW, idleMin: 60, keep: ["c:/lf/LIFE-FRAMEWORK-RT-NEXT-S2/"] });
    check(plan.remove.map((r) => r.name).join() === "Life-Framework-rt-oldest,Life-Framework-rt-a,Life-Framework-rt-b", `rt gc removes the wrong folders or in the wrong order: ${plan.remove.map((r) => r.name).join()}`);
    const why = (n) => plan.kept.find((k) => k.name === n)?.why;
    check(why("Life-Framework-rt-locked") === "live lock" && why("Life-Framework-rt-running") === "process running in it" && why("Life-Framework-rt-recent") === "written recently" && why("Life-Framework-rt-next-s2") === "about to be used" && why("Life-Framework-rt-unknown") === "age unknown", `rt gc kept reasons are wrong: ${JSON.stringify(plan.kept)}`);
    check(!plan.remove.concat(plan.kept).some((r) => r.name === "Life-Framework" || r.name === "Life-Framework-ws-other"), "rt gc considered a folder that is not a Life-Framework-rt-* run folder");
    check(plan.remove[0].idleMin === 1200 && rt.planRtGc(entries, { now: NOW, idleMin: 10 }).remove.some((r) => r.name === "Life-Framework-rt-recent"), "rt gc idle limit is not the idle minutes asked for");
    // what the box says round-trips
    const scan = rt.parseRtScan(["lf-pool: disk 3.5", "lf-pool: rt - 1000 C:\\LF\\Life-Framework-rt-a", "lf-pool: rt lock 2000 C:\\LF\\Life-Framework-rt-b c", "noise"].join("\n"));
    check(scan.freeGb === 3.5 && scan.entries.length === 2 && scan.entries[1].busy === "lock" && scan.entries[1].dir === "C:\\LF\\Life-Framework-rt-b c" && scan.entries[0].lastMs === 1000, `rt scan lines are not parsed: ${JSON.stringify(scan)}`);
    const rm = rt.parseRtRemove(["lf-pool: gc removed 6.25 C:\\LF\\Life-Framework-rt-a", "lf-pool: gc kept lock C:\\LF\\Life-Framework-rt-b", "lf-pool: gc fail C:\\LF\\Life-Framework-rt-c", "lf-pool: gc free 6.25"].join("\n"));
    check(rm.removed[0].freeGb === 6.25 && rm.kept[0].why === "lock" && rm.failed.length === 1 && rm.freeGb === 6.25, `rt remove lines are not parsed: ${JSON.stringify(rm)}`);
    // the threshold: 3x the disk floor, configurable
    const savedFloor = process.env.LF_POOL_MIN_FREE_DISK_GB;
    process.env.LF_POOL_MIN_FREE_DISK_GB = "5";
    check(rt.rtGcTargetGb(pool.poolSettings(base0)) === 15, `rt gc threshold is not 3x the disk floor (${rt.rtGcTargetGb(pool.poolSettings(base0))})`);
    process.env.LF_POOL_RT_GC_FREE_FACTOR = "4";
    process.env.LF_POOL_RT_IDLE_MIN = "90";
    check(rt.rtGcTargetGb(pool.poolSettings(base0)) === 20 && pool.poolSettings(base0).rtIdleMin === 90, "rt gc threshold / idle minutes are not configurable");
    delete process.env.LF_POOL_RT_GC_FREE_FACTOR;
    delete process.env.LF_POOL_RT_IDLE_MIN;
    check(pool.poolSettings(base0).rtIdleMin === 60 && pool.poolSettings(base0).rtGcFreeFactor === 3, "rt gc defaults are not 60 min / 3x");
    process.env.LF_POOL_MIN_FREE_DISK_GB = savedFloor;
    // the pass itself, against a fake box: low disk removes the oldest idle ones in order and logs one line each;
    // a box above the threshold costs one scan and removes nothing; the folder about to be used is never sent
    const box = { name: "cloud", host: "cloud", root: "C:/LF/Life-Framework", via: "ssh" };
    const scanText = ["lf-pool: disk 3", ...entries.filter((e) => e.dir.includes("-rt-")).map((e) => `lf-pool: rt ${e.busy ?? "-"} ${e.lastMs} ${e.dir}`)].join("\n");
    const sent = [];
    const lines = [];
    const fake = (disk) => async (host, script) => {
      sent.push(script);
      if (sent.length % 2 === 1) return { stdout: disk >= 15 ? `lf-pool: disk ${disk}\n` : scanText.replace("disk 3", `disk ${disk}`) };
      return { stdout: ["lf-pool: gc removed 4.5 C:\\LF\\Life-Framework-rt-oldest", "lf-pool: gc removed 6 C:\\LF\\Life-Framework-rt-a", "lf-pool: gc free 6"].join("\n") };
    };
    const r1 = await pool.rtGcMachine(base0, box, { keep: ["C:/LF/Life-Framework-rt-next-s2"], idleMin: 60, targetGb: 15, log: (l) => lines.push(l), ssh: fake(3), now: () => NOW });
    const rmScript = sent[1] ?? "";
    const at = (n) => rmScript.indexOf(n);
    check(sent.length === 2 && at("rt-oldest") > 0 && at("rt-oldest") < at("rt-a") && at("rt-a") < at("rt-b") && !/rt-(next-s2|locked|running|recent|unknown)/.test(rmScript.replace(/\$\w+ -like 'Life-Framework-rt-\*'/g, "")) && /safe-rm\.mjs/.test(rmScript) && /\$target = 15/.test(rmScript), "the removal sent to the box does not carry the idle folders oldest first (or carries a busy or kept one)");
    check(lines.filter((l) => /gc cloud: removed/.test(l)).length === 2 && r1.removed.length === 2 && /rt-oldest.*idle 20 h.*freed 1\.5 GB/.test(lines.join("\n")), `rt gc did not log one line per folder removed: ${lines.join(" | ")}`);
    sent.length = 0;
    const r2 = await pool.rtGcMachine(base0, box, { keep: [], idleMin: 60, targetGb: 15, log: (l) => lines.push(l), ssh: fake(80), now: () => NOW });
    check(sent.length === 1 && r2.removed.length === 0 && r2.freeGb === 80, "a box above the disk threshold was cleaned or scanned twice");
    sent.length = 0;
    const r3 = await pool.rtGcMachine(base0, box, { keep: [], idleMin: 60, targetGb: 0, dry: true, log: (l) => lines.push(l), ssh: fake(3), now: () => NOW });
    check(sent.length === 1 && r3.removed.length === 0 && lines.filter((l) => /would remove/.test(l)).length === 4, "a dry run removed folders or did not list the idle ones");
    rmSync(base0, { recursive: true, force: true });
  }
  // 5. runtime budgets: learned from history, floor, seeded default, self-correcting.
  const passRuns = (kind, durS, n, machine = "local") => Array.from({ length: n }, () => ({ purpose: kind, machine, result: "pass", durS }));
  check(q.budgetSeconds([], "test only", "local").runS === 30 && q.budgetSeconds([], "test all", "local").runS === 90 && q.budgetSeconds([], "test persistence", "local").runS === 120 && q.budgetSeconds([], "test perf", "local").runS === 120, "seeded budgets are not 30/90/120 s (perf 120)");
  check(q.testPurpose({ tier: "perf" }) === "test perf", "a perf run is not its own pool run kind `test perf`");
  check(q.budgetSeconds([], "test only", "lf-testbox", { multiplier: 2 }).runS === 60, "machine multiplier does not scale the seeded budget");
  check(q.budgetSeconds(passRuns("test only", 9, 20), "test only", "local").runS === 30, "3x p95 of 9 s runs is under the 30 s floor but was not floored");
  check(q.budgetSeconds(passRuns("test all", 20, 20), "test all", "local").runS === 60, "budget is not 3x the p95");
  check(q.budgetSeconds(passRuns("test only", 9, 4), "test only", "local").source === "default", "4 passes already count as history");
  check(q.budgetSeconds(passRuns("e2e", 40, 6), "e2e", "local").runS === 60, "e2e budget is not per pass");
  // 5b. the core-only suite is its own run kind: label, budget, counts, stamp tier.
  check(q.testPurpose({ tier: "all" }) === "test all" && q.testPurpose({ tier: "all", coreOnly: true }) === "test all core-only", "ci core-only run is not labelled `test all core-only`");
  check(q.testPurpose({ tier: "fast", only: ["LF_Test_X"] }) === "test only" && q.testPurpose({ tier: "all", only: ["A"], coreOnly: true }) === "test only core-only", "--only label wrong");
  check(q.budgetSeconds([], "test all core-only", "local").runS === 90, "core-only has no seeded budget");
  check(q.budgetSeconds(passRuns("test all", 20, 20), "test all core-only", "local").source === "default", "core-only budget borrowed the full run history");
  const kindRuns = [
    { purpose: "test all", result: "pass", durS: 30, passed: 531, total: 531 },
    { purpose: "test all core-only", result: "pass", durS: 20, passed: 480, total: 480 },
    { purpose: "test all", result: "fail", durS: 10, passed: 530, total: 531 },
    { purpose: "session", kind: "session" }, { purpose: "reclaim" }, { purpose: "e2e", result: "pass", durS: 5 },
  ];
  const kinds = q.runsByPurpose(kindRuns);
  check(kinds.length === 2 && kinds[0].purpose === "test all" && kinds[0].n === 2 && kinds[0].pass === 1 && kinds[0].lastTotal === 531, "runsByPurpose does not group the full run");
  check(kinds[1].purpose === "test all core-only" && kinds[1].n === 1 && kinds[1].lastTotal === 480 && kinds[1].avgDurS === 20, "runsByPurpose mixes the core-only count into the full run");
  check(/test all core-only +runs +1/.test(q.formatRunsByPurpose(kinds)) && q.formatRunsByPurpose(kinds).includes("last 480/480"), "formatRunsByPurpose omits the core-only row");
  check(tb.stampTierOf("all", true) === "all-core" && tb.stampTierOf("all", false) === "all", "a remote core-only summary is not stamped all-core");
  check(q.budgetSeconds(passRuns("test only", 9, 20, "lf-testbox"), "test only", "local").source === "default", "another machine's history was used");
  const flaky = [...passRuns("test only", 9, 40), ...Array.from({ length: 3 }, () => ({ purpose: "test only", machine: "local", result: "timeout", durS: 30 }))];
  check(q.budgetSeconds(flaky, "test only", "local").runS === 60, "a 7% timeout rate did not raise the budget");
  check(q.budgetSeconds(passRuns("test only", 9, 20), "test only", "local", { override: 200 }).runS === 200, "--budget does not override");
  // priority resolution: flag, then LF_PRIORITY, then the worktree marker, then normal
  mkdirSync(join(dir, "tmp"), { recursive: true });
  writeFileSync(join(dir, "tmp", "wt.json"), JSON.stringify({ slug: "x", priority: "low" }));
  delete process.env.LF_PRIORITY;
  check(pool.resolvePriority(dir) === "low", "worktree marker priority ignored");
  process.env.LF_PRIORITY = "high";
  check(pool.resolvePriority(dir) === "high" && pool.resolvePriority(dir, "normal") === "normal", "LF_PRIORITY / --priority order wrong");
  delete process.env.LF_PRIORITY;
  rmSync(join(dir, "tmp", "wt.json"));
  check(pool.resolvePriority(dir) === "normal", "default priority is not normal");
  check(pool.budgetsFor(dir, { name: "local", budgetMultiplier: 1 }, "test only").bootS === 30, "boot budget is not 30 s");
  // 5c. boot budget by world (#1700): DebugWorld keeps 30 s, a big world (CoreOnEveron streams 1.1M entities) gets room,
  // a world that timed out gets double, --boot-budget wins, and the pool machine works it out from --world alone.
  const lm = { name: "local", budgetMultiplier: 1 };
  check(pool.budgetsFor(dir, lm, "test fast", undefined, { world: "Worlds/DebugWorld/DebugWorld.ent" }).bootS === 30, "DebugWorld lost its small 30 s boot budget");
  check(pool.budgetsFor(dir, lm, "test fast", undefined, { world: "Worlds/TestLogic/TestLogic.ent" }).bootS === 30 && pool.budgetsFor(dir, lm, "test fast", undefined, { world: "Worlds/GridWorld/GridWorld.ent" }).bootS === 30, "the small test worlds lost their 30 s boot budget");
  check(pool.budgetsFor(dir, lm, "test fast", undefined, { world: "Worlds/CoreOnEveron/CoreOnEveron.ent" }).bootS >= 150, "CoreOnEveron still gets the 30 s boot budget that killed it (#1700)");
  check(pool.budgetsFor(dir, { name: "lf-testbox", budgetMultiplier: 2 }, "test fast", undefined, { world: "Worlds/CoreOnEveron/CoreOnEveron.ent" }).bootS === 300, "the machine multiplier does not scale the big-world boot budget");
  check(q.bootBudgetSeconds([], { world: "Worlds/SomeNewMap/SomeNewMap.ent", machine: "local" }).bootS === q.BIG_WORLD_BOOT_S, "an unknown --world did not get the big-world boot budget");
  check(q.bootBudgetSeconds([], { world: "{3626CFA069A75D46}Missions/LF_Everon1989_Test.conf", machine: "local" }).world === "LF_Everon1989_Test", "a {GUID}path mission header was not reduced to its name");
  check(q.bootBudgetSeconds([], { world: "Worlds/CoreOnEveron/CoreOnEveron.ent", machine: "local", override: 400 }).bootS === 400, "--boot-budget does not override");
  const eveTimeout = [{ purpose: "test fast", machine: "local", world: "Worlds/CoreOnEveron/CoreOnEveron.ent", result: "timeout" }];
  check(q.bootBudgetSeconds(eveTimeout, { world: "Worlds/CoreOnEveron/CoreOnEveron.ent", machine: "local" }).bootS === 300, "a world that timed out did not get a doubled boot budget");
  check(q.bootBudgetSeconds(eveTimeout, { world: "Worlds/DebugWorld/DebugWorld.ent", machine: "local" }).bootS === 30 && q.bootBudgetSeconds(eveTimeout, { world: "Worlds/CoreOnEveron/CoreOnEveron.ent", machine: "other" }).bootS === 150, "a timeout loosened another world's or machine's boot budget");
  check(q.bootBudgetSeconds([{ machine: "local", world: "Worlds/CoreOnEveron/CoreOnEveron.ent", result: "timeout" }, ...Array.from({ length: 5 }, () => ({ machine: "local", world: "Worlds/CoreOnEveron/CoreOnEveron.ent", result: "timeout" }))], { world: "Worlds/CoreOnEveron/CoreOnEveron.ent", machine: "local", base: 400 }).bootS === q.BOOT_CAP_S, "the boot budget has no cap");
  // 5d. a session leg on a pool machine uses that machine's lanes (#1699): the router sends LF_POOL_THIS_LANES.
  {
    const legMachine = { name: "lf-cloud", via: "ssh", lanes: { test: 6, session: 9 } };
    const env = pool.lanesEnvFor(pool.loadMachines(dir).find((x) => x.via === "local") ? { ...legMachine, lanes: { test: 6, session: 9 } } : legMachine);
    check(JSON.parse(env).session === 9, "lanesEnvFor does not carry the session lane count");
    const before = pool.lanesFor(pool.loadMachines(dir).find((x) => x.via === "local"), "session").length;
    process.env[pool.LANES_ENV] = env;
    try {
      const mine = pool.loadMachines(dir).find((x) => x.via === "local");
      check(pool.lanesFor(mine, "session").length === 9 && pool.lanesFor(mine, "test").length === 6, `the leg on lf-cloud still sees ${pool.lanesFor(mine, "session").length} session lane(s), the router counted 9 (#1699; this PC: ${before})`);
      check(pool.lanesFor(mine, "session").map((l) => l.port).join() !== pool.lanesFor(mine, "session").slice(0, 2).map((l) => l.port).join(), "the nine session lanes have no ports of their own");
      process.env[pool.LANES_ENV] = "not json";
      check(pool.lanesFor(pool.loadMachines(dir).find((x) => x.via === "local"), "session").length === before, "a broken LF_POOL_THIS_LANES changed the lane count");
    } finally {
      delete process.env[pool.LANES_ENV];
    }
    check(pool.lanesFor(pool.loadMachines(dir).find((x) => x.via === "local"), "session").length === before, "LF_POOL_THIS_LANES leaked past its test");
  }
  // 5e. a machine that refused the request is not asked again at once, and the refusals back off (#1699).
  {
    const ms = [{ name: "local" }, { name: "lf-cloud" }];
    check(q.withoutAvoided(ms, new Set(["lf-cloud"])).map((m) => m.name).join() === "local", "an avoided machine was still ranked");
    check(q.withoutAvoided(ms, new Set(["lf-cloud", "local"])).length === 2 && q.withoutAvoided(ms, undefined).length === 2, "avoiding every machine left none to ask");
    const steps = [1, 2, 3, 4, 5, 9].map((n) => q.laneRefusalBackoffMs(n));
    check(steps.join() === "3000,6000,12000,24000,48000,60000", `the lane refusal backoff is ${steps.join()}`);
  }
  // A pool entry whose "hostname" is this machine's is the local machine there (the box's own lanes), the PC's entry is dropped.
  writeFileSync(join(dir, "lf.local.json"), JSON.stringify({ pool: { machines: [{ name: "lf-testbox", hostname: hostname() }] } }));
  const selfView = pool.loadMachines(dir);
  check(selfView[0]?.name === "lf-testbox" && selfView[0].via === "local" && selfView[0].lanes?.session === 4 && !selfView.some((m) => m.name === "local"), "an entry whose hostname is this machine is not the local machine with its own lanes");
  // Laptop view: on the box itself (hostname PC1, the committed pool.json entry) the machines are lf-testbox as local and nothing
  // else, with no TypeError ranking them; a PC (any other hostname) keeps local plus an ssh lf-testbox.
  writeFileSync(join(dir, "lf.local.json"), "{}");
  pool.setHostnameForTest("PC1");
  try {
    const lapView = pool.loadMachines(dir);
    check(lapView.length === 1 && lapView[0].name === "lf-testbox" && lapView[0].via === "local" && !lapView.some((m) => m.via === "ssh"), "on hostname PC1 the committed pool.json entry is not the only local machine");
    const lapLocal = lapView.find((m) => m.via === "local");
    check(pool.orderMachines(dir, [lapLocal], pool.poolSettings(dir)).length === 1 && pool.rankedMachines(dir, [lapLocal], pool.poolSettings(dir), { localFreeMb: 6000 })[0]?.name === "lf-testbox", "ranking the laptop's own local machine failed");
    const lapPc = pool.loadMachines(dir).find((m) => m.via === "ssh");
    check(lapPc === undefined, "the laptop kept an ssh entry for itself");
  } finally {
    pool.setHostnameForTest(hostname());
  }
  check(pool.loadMachines(dir).some((m) => m.name === "local") && pool.loadMachines(dir).find((m) => m.name === "lf-testbox")?.via === "ssh", "this PC lost its local entry");
  check(pool.sessionMachineCandidates(dir, 1).map((m) => m.name).join() === "local,lf-testbox" && pool.sessionMachineCandidates(dir, 2).length === 2, "session candidates are not this PC first, then the laptop");
  check(pool.sessionMachineCandidates(dir, 3).map((m) => m.name).join() === "local", "a 3-client session went to the laptop past its maxClients (heat)");
  // The box-side checkout shows git's stderr, fetches origin and retries once, then exits BUNDLE_FAILED so the caller resends a full bundle.
  const co = tb.psCheckoutOnly({ rDir: "C:/x/Life-Framework-rt-a", snap: { sha: "a".repeat(40) } }, "run-1.bundle");
  check(/bundle failed: \$LfGitOut/.test(co) && !/Out-Null/.test(co.split("git checkout")[0]), "bundle fetch failure does not carry git's stderr");
  check(/LfGit fetch -q origin/.test(co) && (co.match(/LfGit fetch -q \$bundle/g) || []).length === 2, "bundle fetch failure does not fetch origin and retry once");
  check(/corrupt ref file/.test(co) && co.includes("Remove-Item -LiteralPath $rf.FullName"), "bundle fetch failure does not delete NUL-filled ref files");
  check(new RegExp("exit " + tb.BUNDLE_FAILED + " }").test(co), "bundle fetch failure after the retry does not exit with BUNDLE_FAILED");
} finally {
  rmSync(dir, { recursive: true, force: true });
}
});

const dir0 = () => {
  const d = scratchDir("lf-holdercfg2-");
  gitSync(["init", "-q", d], { windowsHide: true });
  return d;
};
section("throughput: laptop verdicts, holder config and its RAM gate", async () => {
{
  const laptop = { name: "lf-testbox", via: "ssh", host: "lf-testbox", root: "C:/LF/Life-Framework", slots: 1, lanes: { test: 3, session: 3 }, caps: ["server", "clients"] };
  const settings = { minFreeMb: 1500, sessionReserveServerMb: 600, sessionReserveClientMb: 850, sessionReserve: { lowspec: { serverMb: 600, clientMb: 800 } } };
  // The remote read gives the locks and the RAM.
  const st = pool.parseRemoteState(['lf-pool: lock server-2001 True {"pid":5,"purpose":"session","clients":2,"profile":"full","at":"2026-01-01T00:00:00Z"}', "lf-pool: lock server-2011 free", 'lf-pool: lock server-2021 False {"pid":6}', "lf-pool: ram 2867 15606"].join(String.fromCharCode(13, 10)));
  check(st.freeMb === 2867 && st.totalMb === 15606 && st.locks["server-2011"] === null && st.locks["server-2001"].alive && st.locks["server-2021"].alive === false, "parseRemoteState");
  // The 15 GB laptop with one 2-client session up and 2.8 GB free: a second full 2-client session would
  // breach the floor; a lowspec 1-client one fits once 4.5 GB is free.
  const v2 = pool.remoteSessionVerdict(laptop, st, settings, { clients: 2, profile: "full" });
  check(!v2.ok && v2.lane && /would be under/.test(v2.ram) && v2.needMb === 4600, `the laptop was over-committed by a second 2-client session (${JSON.stringify(v2)})`);
  check(pool.remoteSessionVerdict(laptop, { ...st, freeMb: 4500 }, settings, { clients: 1, profile: "lowspec" }).ok, "a lowspec 1-client session that fits the laptop was refused");
  check(pool.remoteSessionVerdict(laptop, null, settings).down === true, "an unreadable laptop is not reported down");
  const allBusy = { ...st, locks: { "server-2001": { pid: 1, alive: true }, "server-2011": { pid: 2, alive: true }, "server-2021": { pid: 3, alive: true } } };
  check(pool.remoteSessionVerdict(laptop, allBusy, settings).lane === false, "a laptop with every session lane taken has a lane");
  check(pool.heldMbOf(settings, [{ purpose: "session", clients: 2, profile: "full" }, { purpose: "test only" }, { purpose: "session", clients: 1, profile: "lowspec", alive: false }]) === 2300 + 600, "heldMbOf");
  // Remote tests use every test lane of the laptop (54 of 54 laptop test runs used server-test-1 only), behind the RAM gate.
  const tdir = scratchDir("lf-holdercfg-");
  gitSync(["init", "-q", tdir], { windowsHide: true });
  const snap = { sha: "a".repeat(40), head: "b".repeat(40) };
  const hc = pool.holderConfig(tdir, laptop, snap, { purpose: "test only", settings });
  check(hc.slots.map((x) => x.lock).join() === "server-test-1,server-test-2,server-test-3", `remote tests do not try every test lane (${hc.slots.map((x) => x.lock).join()})`);
  check(hc.ram?.floorMb === 1500 && hc.ram.locks.length === 6 && hc.ram.reserveMb === 800, "the holder carries no RAM gate (a test reserves its server peak)");
  check(pool.holderConfig(tdir, laptop, snap, { slots: 0, purpose: "session", settings }).slots.length === 0, "a sync-only holder takes a lock");
  rmSync(tdir, { recursive: true, force: true });
  // The holder's RAM gate itself, in PowerShell, against a fake lock dir.
  {
    const ld = scratchDir("lf-ramgate-");
    writeFileSync(join(ld, "server-test-1.lock"), JSON.stringify({ pid: process.pid, purpose: "test only", at: new Date().toISOString() }));
    const gate = async (reserveMb, floorMb) => {
      const cfg = { slots: [{ lock: "server-test-2" }], ram: { locks: ["server-test-1", "server-test-2"], floorMb, reserveMb, serverMb: 600, clientMb: 850 } };
      const ps = [FAKE_RAM_PS, "$cfg = '" + JSON.stringify(cfg) + "' | ConvertFrom-Json", "$ld = '" + ld + "'", "$slots = @($cfg.slots)", "function Test-Alive($p) { if (-not $p) { return $false }; return [bool](Get-Process -Id $p -ErrorAction SilentlyContinue) }", pool.PS_RAM_GATE, "Write-Host 'lf-pool: pass'"].join(String.fromCharCode(10));
      return (await runPs(ps)).out;
    };
    const refused = await gate(0, 10 * 1024 * 1024);
    check(/lf-pool: ram \d+ \d+ 1/.test(refused) && !/pass/.test(refused), `the holder's RAM gate let a test start under the floor beside a running server (${refused.trim().slice(0, 200)})`);
    check(/lf-pool: pass/.test(await gate(0, 1)), "the holder's RAM gate refused a test with RAM to spare");
    rmSync(ld, { recursive: true, force: true });
  }
}
});

section("throughput: burst starts", async () => {
{
  const laptop = { name: "lf-testbox", via: "ssh", host: "lf-testbox", root: "C:/LF/Life-Framework", slots: 1, lanes: { test: 3, session: 3 }, caps: ["server", "clients"] };
  const settings = { minFreeMb: 1500, sessionReserveServerMb: 600, sessionReserveClientMb: 850, sessionReserve: { lowspec: { serverMb: 600, clientMb: 800 } } };
  const st = pool.parseRemoteState(['lf-pool: lock server-2001 True {"pid":5,"purpose":"session","clients":2,"profile":"full","at":"2026-01-01T00:00:00Z"}', "lf-pool: lock server-2011 free", 'lf-pool: lock server-2021 False {"pid":6}', "lf-pool: ram 2867 15606"].join(String.fromCharCode(13, 10)));
  const snap = { sha: "a".repeat(40), head: "b".repeat(40) };
  // Burst starts (#1195): with N free lanes and N queued runs for a machine, all N start together.
  // Before, only the head of a machine's queue tried it and each remote start (2-3 s, 22 s for a new
  // run folder) held everyone behind it: 14 runs on a 16-lane box never ran more than 7 at once.
  {
    const cloud = { name: "lf-cloud", via: "ssh", host: "lf-cloud", root: "C:/LF/Life-Framework", slots: 1, lanes: { test: 16, session: 6 }, caps: ["server"] };
    const bst = { ...settings, testReserveMb: 800, testBootS: 60 };
    const T1 = Date.parse("2026-11-14T16:00:00Z");
    const run = (i, extra = {}) => ({ file: String(T1 - 60000 + i * 100).padStart(15, "0") + "-" + String(1000 + i).padStart(7, "0") + "-aaaaaa.json", at: new Date(T1 - 60000 + i * 100).toISOString(), priority: "normal", lane: "test", purpose: "test fast", machines: ["lf-cloud"], ...extra });
    // Who of a queue starts now: each ticket against the tickets that block it (q.blocks), then q.burstAdmit.
    const admitted = (tickets, view) => tickets.filter((me) => {
      const ahead = tickets.filter((t) => t.file !== me.file && q.blocks(t, me, cloud, T1, 20 * 60000, { starveMs: 20 * 60000 }));
      return q.burstAdmit(ahead, me, { ...view, minFreeMb: bst.minFreeMb, reserveOf: (t) => q.ticketReserveMb(t, bst) }).ok;
    }).map((t) => t.file);
    const fourteen = Array.from({ length: 14 }, (_, i) => run(i));
    const roomy = { freeLanes: 16, freeMb: 24700, pendingMb: 0 };
    check(admitted(fourteen, roomy).length === 14, "a burst of 14 test runs on a box with 16 free lanes and the RAM did not all start together (" + admitted(fourteen, roomy).length + " of 14)");
    // Order kept: with 6 free lanes exactly the first 6 in queue order go, a later high run among them.
    const mixed = [...fourteen.slice(0, 13), run(13, { priority: "high" })];
    const six = admitted(mixed, { ...roomy, freeLanes: 6 });
    const want = q.queueOrder(mixed, T1, 20 * 60000).slice(0, 6).map((t) => t.file);
    check(six.length === 6 && six.join() === [...want].sort().join() && six.includes(mixed[13].file) && !six.includes(mixed[5].file), "6 free lanes did not go to the first 6 runs in queue order (a later run passed an earlier one): " + six.length);
    // RAM: the reserves of the starts in flight count, so a burst cannot overshoot the floor.
    // 5000 MB free, floor 1500, 800 per test: positions 0..3 fit (5000 - 4 x 800 >= 1500), the 5th does not.
    check(admitted(fourteen, { freeLanes: 16, freeMb: 5000, pendingMb: 0 }).length === 4, "a burst start ignored the RAM of the starts in flight ahead of it (" + admitted(fourteen, { freeLanes: 16, freeMb: 5000, pendingMb: 0 }).length + " admitted, 4 fit)");
    check(admitted(fourteen, { freeLanes: 16, freeMb: 5000, pendingMb: 1600 }).length === 2, "a burst start ignored the servers still booting there");
    const a3 = q.burstAdmit(fourteen.slice(0, 3), fourteen[3], { freeLanes: 16, freeMb: 24700, minFreeMb: 1500, reserveOf: (t) => q.ticketReserveMb(t, bst) });
    check(a3.ok && a3.aheadMb === 2400 && a3.position === 3, "burstAdmit does not hand the in-flight reserves to the start (" + JSON.stringify(a3) + ")");
    // Fallbacks: unknown lanes or RAM, or a head waiting on RAM, keep plain FIFO.
    check(admitted(fourteen, { freeLanes: null, freeMb: 24700 }).length === 1 && admitted(fourteen, { freeLanes: 16, freeMb: null }).length === 1, "a burst started on a machine whose lanes or RAM could not be read");
    const ramHead = [run(0, { lane: "session", stuck: "ram", needMb: 30000, clients: 3 }), ...fourteen.slice(1)];
    check(!q.burstAdmit([ramHead[0]], ramHead[1], { freeLanes: 16, freeMb: 24700, minFreeMb: 1500, reserveOf: () => 800 }).ok, "a burst passed a head that waits on RAM");
    // A ticket whose holder took its lane no longer blocks anyone (its run-folder prep runs beside the queue).
    check(q.blocks({ ...fourteen[0], granted: "lf-cloud" }, fourteen[1], cloud, T1, 20 * 60000) === false && q.blocks(fourteen[0], fourteen[1], cloud, T1, 20 * 60000) === true, "a ticket that already holds its lane still blocks the queue");
    check(q.ticketReserveMb({ lane: "session", clients: 2, profile: "full" }, bst) === 2300 && q.ticketReserveMb({ lane: "test" }, bst) === 800 && q.ticketReserveMb({}, bst) === 1450, "ticketReserveMb");
    // What still boots: a session under 3 min, a test under testBootS.
    const ago = (sec) => new Date(T1 - sec * 1000).toISOString();
    check(q.bootingMb([{ purpose: "test fast", at: ago(10) }, { purpose: "test fast", at: ago(90) }, { purpose: "session", at: ago(60), clients: 1, profile: "lowspec" }, { purpose: "test fast", at: ago(5), alive: false }], bst, T1) === 800 + 1400, "bootingMb counts the wrong locks");
    check(pool.remotePendingMb(bst, [{ purpose: "test fast", at: ago(10), alive: true }, { purpose: "session", at: ago(10), alive: true, clients: 1, profile: "full" }], T1) === 800 + 1450, "the remote pending RAM leaves out the tests still booting");
    // Starts in flight together spread over the free lanes: the k-th tries the k-th free lane first.
    const sl = ["server-test-1", "server-test-2", "server-test-3", "server-test-4"].map((lock) => ({ lock }));
    check(q.rotateSlots(sl, ["server-test-2", "server-test-4"], 1).map((x) => x.lock).join() === "server-test-4,server-test-1,server-test-2,server-test-3" && q.rotateSlots(sl, ["server-test-2"], 0) === sl, "rotateSlots");
    const tdir2 = scratchDir("lf-burstcfg-");
    gitSync(["init", "-q", tdir2], { windowsHide: true });
    const hb = pool.holderConfig(tdir2, cloud, { sha: "a".repeat(40), head: "b".repeat(40) }, { purpose: "test fast", settings: bst, aheadMb: 2400, freeLocks: ["server-test-3", "server-test-5"], position: 1 });
    check(hb.ram.aheadMb === 2400 && hb.ram.testMb === 800 && hb.ram.testBootS === 60 && hb.slots[0].lock === "server-test-5" && /Life-Framework-lane-server-test-5$/.test(hb.slots[0].dir) && hb.slots.length === 16, "the holder of a burst start does not carry the in-flight reserves or its own first lane");
    rmSync(tdir2, { recursive: true, force: true });
    // The holder's gate itself (PowerShell): the reserves in flight ahead and a test lock still booting.
    const ld = scratchDir("lf-burstgate-");
    const gate = async (aheadMb, booting) => {
      for (const n of ["server-test-1"]) rmSync(join(ld, n + ".lock"), { force: true });
      if (booting) writeFileSync(join(ld, "server-test-1.lock"), JSON.stringify({ pid: process.pid, purpose: "test fast", at: new Date().toISOString() }));
      // The floor is 4 GB under the free RAM the probe reads, and "more to find" is 8 GB. The probe's RAM is the fixed
      // reading from FAKE_RAM_PS, so the margin cannot move between the floor read and the gate's read (on a live read it
      // moved past the old 1.5 GB margin under load: the pass case failed or the fail case passed).
      const cfg = { slots: [{ lock: "server-test-2" }], ram: { locks: ["server-test-1", "server-test-2"], floorMb: 1, reserveMb: 0, serverMb: 600, clientMb: 850, testMb: booting ? 8192 : 0, testBootS: 60, aheadMb } };
      const ps = [FAKE_RAM_PS, "$cfg = '" + JSON.stringify(cfg) + "' | ConvertFrom-Json", "$ld = '" + ld + "'", "$slots = @($cfg.slots)", "$cfg.ram.floorMb = [int]((Get-CimInstance Win32_OperatingSystem).FreePhysicalMemory / 1024) - 4000", "function Test-Alive($p) { if (-not $p) { return $false }; return [bool](Get-Process -Id $p -ErrorAction SilentlyContinue) }", pool.PS_RAM_GATE, "Write-Host 'lf-pool: pass'"].join(String.fromCharCode(10));
      return (await runPs(ps)).out;
    };
    check(/lf-pool: pass/.test(await gate(0, false)), "the holder's gate refused a start with room (no starts in flight)");
    check(/lf-pool: ram /.test(await gate(8192, false)), "the holder's gate let a burst start overshoot the floor (8 GB of starts in flight ahead ignored)");
    check(/lf-pool: ram /.test(await gate(0, true)), "the holder's gate ignored a test server still booting there");
    rmSync(ld, { recursive: true, force: true });
    // Old and new code share the lock dirs: both take a lane with an atomic create (the holder's
    // CreateNew, this PC's openSync "wx", unchanged since the pool began), so starts in flight together
    // can race but never share a lane. 6 holders' lock loops at once on 3 lanes: 3 winners, all distinct.
    const src = pool.holderScript({ main: "C:/x", slots: [] });
    const loop = src.slice(src.indexOf("for ($i = 0; $i -lt $slots.Count"), src.indexOf("if ($slots.Count -gt 0 -and $got -lt 0)"));
    check(loop.includes("[IO.FileMode]::CreateNew") && loop.length > 200, "the holder no longer takes its lane with an atomic create");
    const rd = scratchDir("lf-lockrace-");
    // The racers start together on a file barrier, not a wall-clock instant (a start time 4 s ahead was missed
    // when PowerShell took longer than that to start under load, and a racer that exits frees its lane for a late
    // one: 4 winners). Each racer reports ready, waits for `go`, races, writes its result, and stays alive (so its
    // lock is not reclaimable) until `done`.
    const rb = scratchDir("lf-lockrace-b-");
    const racer = ["$ld = '" + rd + "'", "$rb = '" + rb + "'", "$enc = New-Object System.Text.UTF8Encoding($false)", "function Test-Alive($p) { if (-not $p) { return $false }; return [bool](Get-Process -Id $p -ErrorAction SilentlyContinue) }", "function Stop-Under($d) {}", "function Test-Server($d) { return $false }", "$cfg = [pscustomobject]@{ token = 'x'; slug = 's'; purpose = 'test'; origin = 'h'; originPid = 1 }", "$got = -1", "$slots = @(@{ lock = 'server-test-1'; dir = 'a' }, @{ lock = 'server-test-2'; dir = 'b' }, @{ lock = 'server-test-3'; dir = 'c' })", "Set-Content -LiteralPath (Join-Path $rb ('ready-' + $PID)) -Value 1", "while (-not (Test-Path -LiteralPath (Join-Path $rb 'go'))) { Start-Sleep -Milliseconds 10 }", loop, "$tmpf = Join-Path $rb ('tmp-' + $PID)", "if ($got -ge 0) { Set-Content -LiteralPath $tmpf -Value ('won ' + $slots[$got].lock) } else { Set-Content -LiteralPath $tmpf -Value 'lost' }", "Move-Item -LiteralPath $tmpf -Destination (Join-Path $rb ('result-' + $PID))", "while (-not (Test-Path -LiteralPath (Join-Path $rb 'done'))) { Start-Sleep -Milliseconds 20 }"].join(String.fromCharCode(10));
    const racerFiles = (prefix) => readdirSync(rb).filter((f) => f.startsWith(prefix));
    const until = async (what, fn) => {
      const wait = ownDeadline(180000);
      try {
        while (!fn()) {
          if (wait.over) throw new Error("lock race: timed out waiting for " + what);
          await new Promise((r) => setTimeout(r, 25));
        }
      } finally {
        wait.stop();
      }
    };
    const kids = Array.from({ length: 6 }, () => new Promise((res) => {
      const c = spawn("powershell", ["-NoProfile", "-NonInteractive", "-Command", racer], { windowsHide: true });
      c.on("close", () => res());
    }));
    await until("six racers ready", () => racerFiles("ready-").length === 6);
    writeFileSync(join(rb, "go"), "1");
    await until("six racer results", () => racerFiles("result-").length === 6);
    // A scanner can still hold a file for a moment after the rename: retry a busy read instead of dying on EBUSY.
    const readBusy = async (p) => {
      for (let i = 0; ; i++) {
        try {
          return readFileSync(p, "utf8");
        } catch (e) {
          if (i >= 200 || !/^(EBUSY|EPERM|EACCES)$/.test(e.code)) throw e;
          await new Promise((r) => setTimeout(r, 50));
        }
      }
    };
    const wins = (await Promise.all(racerFiles("result-").map((f) => readBusy(join(rb, f))))).map((s) => /won (\S+)/.exec(s)?.[1]).filter(Boolean);
    writeFileSync(join(rb, "done"), "1");
    await Promise.all(kids);
    check(wins.length === 3 && new Set(wins).size === 3, "holders racing for 3 lanes did not end with one owner per lane (" + wins.join(",") + ")");
    rmSync(rb, { recursive: true, force: true });
    rmSync(rd, { recursive: true, force: true });
    // One snapshot per burst: runs asked together from one worktree share it (14 private snapshots at
    // once took 5-19 s and one failed on a loose object another was writing).
    const sr = scratchDir("lf-snapshare-");
    gitSync(["init", "-q", sr], { windowsHide: true });
    writeFileSync(join(sr, "a.txt"), "a");
    gitSync(["-C", sr, "add", "-A"], { windowsHide: true });
    gitSync(["-C", sr, "-c", "user.name=t", "-c", "user.email=t@t", "commit", "-qm", "a"], { windowsHide: true });
    let takes = 0;
    let clock = 1000000;
    const fake = () => ({ sha: "c".repeat(40), head: "d".repeat(40), n: ++takes });
    const s1 = pool.sharedSnapshot(sr, { take: fake, now: () => clock });
    const s2 = pool.sharedSnapshot(sr, { take: fake, now: () => clock + 3000 });
    clock += 20000;
    const s3 = pool.sharedSnapshot(sr, { take: fake, now: () => clock });
    check(s1.n === 1 && s2.n === 1 && s3.n === 2 && takes === 2, "a snapshot is not shared within its window, or is kept past it (" + [s1.n, s2.n, s3.n].join() + ")");
    let flaky = 0;
    const s4 = pool.sharedSnapshot(sr, { take: () => { if (++flaky < 2) throw new Error("unable to write file"); return { sha: "e".repeat(40), n: flaky }; }, now: () => clock + 60000 });
    check(s4.n === 2, "a snapshot that failed once is not retried");
    writeFileSync(join(sr, "tmp", "remote", "snapshot.lock"), "");
    const old = new Date(Date.now() - 120000);
    utimesSync(join(sr, "tmp", "remote", "snapshot.lock"), old, old);
    check(pool.sharedSnapshot(sr, { take: fake, now: () => clock + 120000, lockWaitMs: 3000 }).n === 3, "a snapshot lock left by a dead process blocks the next snapshot");
    // A lock whose holder is alive is a slow take, not a stale lock: it is waited for however old it is (up to
    // ten minutes), and the waiter does not take the lock from it. The lock file carries the holder's pid.
    const lockFile = join(sr, "tmp", "remote", "snapshot.lock");
    writeFileSync(lockFile, String(process.pid));
    utimesSync(lockFile, old, old);
    const beforeLive = takes;
    pool.sharedSnapshot(sr, { take: fake, lockWaitMs: 1500 }); // real clock: a frozen one never reaches its wait limit
    check(existsSync(lockFile) && readFileSync(lockFile, "utf8") === String(process.pid), "a lock held by a live process was removed as stale");
    check(takes === beforeLive + 1, "a waiter past its wait took no private snapshot (" + (takes - beforeLive) + " takes)");
    rmSync(lockFile, { force: true });
    // A snapshot that finished after the run asked is the run's own, however old it is by the time the run
    // gets the lock (the end-of-take window made the 5th and 6th run of a burst take another).
    const base = clock + 300000;
    pool.sharedSnapshot(sr, { take: fake, now: () => base + 5 });
    const beforeAsk = takes;
    let asks = 0;
    pool.sharedSnapshot(sr, { take: fake, now: () => (asks++ === 0 ? base : base + 60000) });
    check(takes === beforeAsk, "a run that asked before a snapshot finished took its own after the share window passed (" + (takes - beforeAsk) + " takes)");
    // Six processes at once on a real worktree with a change: one take, one sha for all.
    rmSync(join(sr, "tmp", "remote", "snapshot-shared.json"), { force: true });
    writeFileSync(join(sr, "b.txt"), "b");
    const poolUrl = new URL("../remote/pool.mjs", import.meta.url).href;
    const tbUrl = new URL("../remote/testbox.mjs", import.meta.url).href;
    const child = "const pool = await import(" + JSON.stringify(poolUrl) + "); const tb = await import(" + JSON.stringify(tbUrl) + "); const fs = await import('node:fs'); const s = pool.sharedSnapshot(process.argv[1], { shareMs: 3600000, lockWaitMs: 600000, take: (r) => { fs.appendFileSync(process.argv[1] + '/takes.txt', 'x'); return tb.snapshotCommit(r); } }); console.log('sha ' + s.sha);";
    const sixRuns = await Promise.all(Array.from({ length: 6 }, () => new Promise((res) => {
      const c = spawn(process.execPath, ["--input-type=module", "-e", child, sr], { windowsHide: true });
      let out = "";
      c.stdout.on("data", (d) => (out += d));
      c.stderr.on("data", (d) => (out += d));
      c.on("close", () => res(out));
    })));
    const shas = sixRuns.map((o) => /sha ([0-9a-f]{40})/.exec(o)?.[1]);
    const took = existsSync(join(sr, "takes.txt")) ? readFileSync(join(sr, "takes.txt"), "utf8").length : 0;
    check(shas.every(Boolean) && new Set(shas).size === 1 && took === 1, "six runs asked together did not share one snapshot (" + took + " takes, " + new Set(shas).size + " shas; " + sixRuns.find((o) => !/sha /.test(o))?.slice(0, 200) + ")");
    rmSync(sr, { recursive: true, force: true });
  }
}
});

section("throughput: heat, idle sessions, a machine that goes away", async () => {
{
  const laptop = { name: "lf-testbox", via: "ssh", host: "lf-testbox", root: "C:/LF/Life-Framework", slots: 1, lanes: { test: 3, session: 3 }, caps: ["server", "clients"] };
  const settings = { minFreeMb: 1500, sessionReserveServerMb: 600, sessionReserveClientMb: 850, sessionReserve: { lowspec: { serverMb: 600, clientMb: 800 } } };
  const st = pool.parseRemoteState(['lf-pool: lock server-2001 True {"pid":5,"purpose":"session","clients":2,"profile":"full","at":"2026-01-01T00:00:00Z"}', "lf-pool: lock server-2011 free", 'lf-pool: lock server-2021 False {"pid":6}', "lf-pool: ram 2867 15606"].join(String.fromCharCode(13, 10)));
  const snap = { sha: "a".repeat(40), head: "b".repeat(40) };
  // Heat (the laptop powers itself off at ~95 °C): a fresh reading at or over thermalHoldC holds new jobs there.
  check(pool.parseRemoteState("lf-pool: ram 4000 15606" + String.fromCharCode(10) + "lf-pool: thermal 93.1").thermalC === 93.1, "parseRemoteState drops the temperature");
  const hot = pool.remoteSessionVerdict({ ...laptop, thermalHoldC: 90 }, { ...st, freeMb: 9000, thermalC: 93.1 }, settings, { clients: 1, profile: "lowspec" });
  check(!hot.ok && hot.lane && /93.1 °C/.test(hot.ram), "a session started on a laptop at 93 °C");
  check(pool.remoteSessionVerdict({ ...laptop, thermalHoldC: 90 }, { ...st, freeMb: 9000, thermalC: 84 }, settings, { clients: 1, profile: "lowspec" }).ok, "a cool laptop held a session for heat");
  {
    const td = scratchDir("lf-thermal-");
    const csv = join(td, "thermal-2026-11-14.csv");
    writeFileSync(csv, ["time,thrm_c,cpu_load", "2026-11-14T20:54:28,88.0,38", "2026-11-14T20:55:16,93.1,37"].join(String.fromCharCode(13, 10)) + String.fromCharCode(13, 10));
    const read = async () => {
      const ps = ["$thermDir = '" + td + "'", pool.PS_THERMAL, "Write-Host ('therm=' + $thermC)"].join(String.fromCharCode(10));
      const r = await runPs(ps);
      return /therm=(\S*)/.exec(r.stdout ?? "")?.[1] ?? "?";
    };
    const hotRead = await read();
    check(hotRead === "93.1", `the thermal reader did not read the newest thrm_c (${hotRead})`);
    const old = new Date(Date.now() - 10 * 60000);
    utimesSync(csv, old, old);
    check((await read()) === "", "a stale thermal log still holds jobs");
    rmSync(td, { recursive: true, force: true });
  }
  const hcHot = pool.holderConfig(dir0(), { ...laptop, thermalLog: "C:/LF/thermal-log", thermalHoldC: 90 }, snap, { purpose: "test only", settings });
  check(hcHot.ram?.thermal?.holdC === 90 && hcHot.ram.thermal.dir === "C:/LF/thermal-log" && /lf-pool: hot/.test(pool.holderScript(hcHot)), "remote tests do not carry the heat gate");
  // Idle sessions on the laptop are judged from this PC: 15 min while a job here waits for it, 30 with
  // nobody waiting; a lease protects one; a fresh client command counts as activity.
  {
    const rroot = scratchDir("lf-rreap-");
    gitSync(["init", "-q", rroot], { windowsHide: true });
    const now = Date.parse("2026-11-14T12:00:00Z");
    const ago2 = (min) => new Date(now - min * 60000).toISOString();
    const row = (name, idleMin, extra = {}) => ({ name, lock: { slug: name, root: "C:/LF/rt-" + name, at: ago2(60) }, readyAt: ago2(60), lease: { lastCommandAt: ago2(idleMin) }, mtimes: [], dir: "x", ...extra });
    const rows = [row("server-2001", 22), row("server-2011", 40, { lease: { lastCommandAt: ago2(40), leaseUntil: ago2(-10) } }), row("server-2021", 22, { mtimes: [now - 60000] })];
    const closed = [];
    const st6 = { sessionIdleMin: 15, sessionIdleMaxMin: 30 };
    const reapR = (waiting) => pool.reapRemoteIdleSessions(rroot, laptop, st6, { waiting, now, read: () => rows, close: (m, r) => closed.push(r.name) });
    check(reapR(false).length === 0 && closed.length === 0, "a laptop session idle 22 min was closed with nobody waiting (limit 30)");
    check(reapR(true).map((x) => x.name).join() === "server-2001" && closed.join() === "server-2001", `the laptop's idle session was not closed while a job here waits for it, or a leased/driven one was (${closed.join()})`);
    check(pool.parseRemoteSessions('lf-pool: sess {"name":"server-2001","lock":{"pid":1},"mtimes":[5]}').length === 1, "parseRemoteSessions");
    rmSync(rroot, { recursive: true, force: true });
  }
  // A machine that went away mid-run: the run is queued again, the machine marked down.
  {
    const groot = scratchDir("lf-gone-");
    gitSync(["init", "-q", groot], { windowsHide: true });
    const slot = { local: false, machine: laptop, lost: false };
    check(pool.machineGone(groot, slot, 255, { probe: () => ({ reachable: false }) }) === true, "a run whose machine stopped answering was not queued again");
    const hf = join(groot, "tmp", "wt", "pool", "health.json");
    check(existsSync(hf) && JSON.parse(readFileSync(hf, "utf8"))["lf-testbox"].reachable === false, "the machine that went away was not marked down");
    check(pool.machineGone(groot, slot, 1, { probe: () => ({ reachable: false }) }) === false, "a plain test failure was queued again");
    check(pool.machineGone(groot, slot, 255, { probe: () => ({ reachable: true }) }) === false, "an ssh failure on a machine that still answers was queued again");
    check(pool.machineGone(groot, { ...slot, lost: true }, 0, { probe: () => ({ reachable: true }) }) === true, "a run whose slot holder dropped kept its untrusted verdict");
    check(pool.machineGone(groot, { local: true }, 255) === false, "a local run counts as a lost machine");
    rmSync(groot, { recursive: true, force: true });
  }
}
});

section("throughput: busy but answering machines, a machine that comes back", async () => {
{
  const laptop = { name: "lf-testbox", via: "ssh", host: "lf-testbox", root: "C:/LF/Life-Framework", slots: 1, lanes: { test: 3, session: 3 }, caps: ["server", "clients"] };
  const settings = { minFreeMb: 1500, sessionReserveServerMb: 600, sessionReserveClientMb: 850, sessionReserve: { lowspec: { serverMb: 600, clientMb: 800 } } };
  const st = pool.parseRemoteState(['lf-pool: lock server-2001 True {"pid":5,"purpose":"session","clients":2,"profile":"full","at":"2026-01-01T00:00:00Z"}', "lf-pool: lock server-2011 free", 'lf-pool: lock server-2021 False {"pid":6}', "lf-pool: ram 2867 15606"].join(String.fromCharCode(13, 10)));
  const snap = { sha: "a".repeat(40), head: "b".repeat(40) };
  // 2026-11-14: lf-cloud ran 3 servers, 6 clients and 2 Workbenches with 18 GB free, one ssh probe
  // timed out, and `pool status` said DOWN. A busy machine that answered lately stays in use as "slow".
  {
    const hroot = scratchDir("lf-health-");
    gitSync(["init", "-q", hroot], { windowsHide: true });
    const hf = join(hroot, "tmp", "wt", "pool", "health.json");
    const cloud = { name: "lf-cloud", via: "ssh", host: "lf-cloud", root: "C:/LF/Life-Framework" };
    const OK = { stdout: "lf-remote: buildid 123\nlf-pool: ok\n" };
    const MISS = { status: null, stdout: "" };
    let t = 1_000_000;
    const clock = () => t;
    let calls = [];
    let script = [];
    const ssh = (host, ps, o) => {
      calls.push(o.timeout);
      const r = script.shift() ?? MISS;
      if (r.advance) t += r.advance;
      return r;
    };
    const run = () => pool.probe(hroot, cloud, { fresh: true, ssh, now: clock });
    // pure rule
    const j = pool.judgeHealth;
    check(j(null, { ok: false }, t).reachable === false, "a machine that never answered was not DOWN on its first miss");
    const answered = j(null, { ok: true, ms: 800, build: "9" }, t);
    check(answered.reachable && !answered.slow && answered.okAt === t, "a quick answer was not plain up");
    check(j(null, { ok: true, ms: pool.SLOW_PROBE_MS + 1 }, t).slow === true, "an answer over the slow limit was not slow");
    const m1 = j(answered, { ok: false }, t + 20000);
    check(m1.reachable && m1.slow && m1.fails === 1 && m1.build === "9", "one miss after a recent answer was not slow-but-usable");
    const m3 = j(j(m1, { ok: false }, t + 60000), { ok: false }, t + 120000);
    check(m3.fails === 3 && !m3.reachable, "three misses over more than the window were not DOWN");
    const quick3 = j(j(j(answered, { ok: false }, t + 1000), { ok: false }, t + 2000), { ok: false }, t + 3000);
    check(quick3.reachable, "three misses inside seconds (one status call) counted as sustained");
    check(!j(answered, { ok: false }, t + pool.RECENT_OK_MS + 1).reachable, "a miss long after the last answer was still trusted");
    check(!j(answered, { ok: false }, t + 1000, { hard: true }).reachable, "a hard failure was forgiven");
    check(j(m1, { ok: true, ms: 100 }, t + 30000).fails === 0, "an answer did not reset the miss count");
    // probe(): a miss on a machine that answered lately gets one patient retry that can succeed
    script = [{ ...OK, advance: 500 }];
    let h = run();
    check(h.reachable && !h.slow && h.build === "123", "the first answer was not plain up with its build");
    t += 30000;
    calls = [];
    script = [MISS, { ...OK, advance: 9000 }];
    h = run();
    check(calls.length === 2 && calls[1] === pool.PROBE_RETRY_TIMEOUT_MS && calls[0] === pool.PROBE_TIMEOUT_MS, `the retry did not use the longer timeout (${calls.join()})`);
    check(h.reachable && h.slow && h.fails === 0, "a slow second answer was not reachable and slow");
    check(pool.healthWord(h, t).startsWith("slow"), "status did not say slow for a slow answer");
    // both probes miss: still usable, shown slow with the last answer's age
    t += 30000;
    script = [MISS, MISS];
    h = run();
    check(h.reachable && h.slow && h.fails === 1, "one failed probe round marked a busy machine DOWN");
    check(/^slow \(last answer \d+ s ago, 1 miss\)$/.test(pool.healthWord(h, t)), `slow word: ${pool.healthWord(h, t)}`);
    check(JSON.parse(readFileSync(hf, "utf8"))["lf-cloud"].reachable === true, "the cached health said down after one failed round");
    // sustained: more misses over the window flip to DOWN
    t += 50000;
    script = [MISS, MISS];
    h = run();
    t += 50000;
    script = [MISS, MISS];
    h = run();
    check(h.fails === 3 && !h.reachable && pool.healthWord(h, t) === "DOWN", `3 misses over 100 s were not DOWN (${pool.healthWord(h, t)}, fails ${h.fails})`);
    // a dead, never-answering machine takes one attempt, not two
    rmSync(hf, { force: true });
    calls = [];
    script = [MISS, MISS];
    h = run();
    check(calls.length === 1 && !h.reachable, "a machine that never answered was probed twice or not marked down");
    // it comes back
    script = [{ ...OK, advance: 300 }];
    h = run();
    check(h.reachable && !h.slow && h.fails === 0 && pool.healthWord(h, t) === "up", "a machine that answered again was not up");
    rmSync(hroot, { recursive: true, force: true });
  }
  // The root cause of 2026-11-14: the laptop was off when two 2-client requests arrived, so they went
  // to this PC and queued there pinned for an hour while the laptop came back with free lanes. Now a
  // request keeps every machine and takes the laptop as soon as it answers.
  {
    const croot = scratchDir("lf-choose-");
    gitSync(["init", "-q", croot], { windowsHide: true });
    writeFileSync(join(croot, "lf.local.json"), JSON.stringify({ pool: { machines: [{ name: "local", lanes: { test: 1, session: 1 } }] } }));
    const holder = spawn(process.execPath, ["-e", "setTimeout(()=>{},60000)"], { stdio: "ignore", windowsHide: true });
    mkdirSync(join(croot, "tmp", "wt", "locks"), { recursive: true });
    writeFileSync(join(croot, "tmp", "wt", "locks", "server-2001.lock"), JSON.stringify({ pid: holder.pid, at: new Date().toISOString(), name: "server-2001", root: join(croot, "other"), slug: "other", purpose: "session", clients: 1 }));
    let probes = 0;
    const freeState = { locks: { "server-2001": null, "server-2011": null, "server-2021": null }, freeMb: 9000, totalMb: 15606 };
    const quiet = () => {};
    try {
      const t0 = Date.now();
      const m = await pool.chooseSessionMachine(croot, { clients: 2, profile: "full", waitMs: 20000, meta: { slug: "two-client" }, log: quiet, opts: { probe: () => ({ reachable: ++probes > 2, build: null }), remoteState: () => freeState, reprobeMs: 200, pollMs: 100, diskMsg: null } });
      check(m?.name === "lf-testbox" && Date.now() - t0 < 15000, `a 2-client request that started while the laptop was down did not move to it when it came back (${m?.name ?? "null"} after ${Date.now() - t0} ms)`);
      const short = await pool.chooseSessionMachine(croot, { clients: 2, profile: "full", waitMs: 600, meta: { slug: "two-client-ram" }, log: quiet, opts: { probe: () => ({ reachable: true }), remoteState: () => ({ ...freeState, freeMb: 1200 }), pollMs: 100, diskMsg: null } });
      check(short === null, "a 2-client request took a laptop lane without the RAM for it");
      // This PC under its disk floor (it refuses every session start): the request goes to the laptop.
      rmSync(join(croot, "tmp", "wt", "locks", "server-2001.lock"), { force: true });
      const disk = await pool.chooseSessionMachine(croot, { clients: 1, profile: "lowspec", waitMs: 3000, meta: { slug: "disk" }, log: quiet, opts: { probe: () => ({ reachable: true }), remoteState: () => freeState, pollMs: 100, diskMsg: "free disk 3.5 GB is under 5 GB", localFreeMb: 9000 } });
      check(disk?.name === "lf-testbox", `a request went to this PC while its disk floor refuses sessions (${disk?.name})`);
    } catch (e) {
      failures.push(`chooseSessionMachine threw: ${e.message}`);
    } finally {
      holder.kill();
      rmSync(croot, { recursive: true, force: true });
    }
  }
}
});

section("throughput: VRAM and RAM headroom choice", async () => {
{
  const laptop = { name: "lf-testbox", via: "ssh", host: "lf-testbox", root: "C:/LF/Life-Framework", slots: 1, lanes: { test: 3, session: 3 }, caps: ["server", "clients"] };
  const settings = { minFreeMb: 1500, sessionReserveServerMb: 600, sessionReserveClientMb: 850, sessionReserve: { lowspec: { serverMb: 600, clientMb: 800 } } };
  const st = pool.parseRemoteState(['lf-pool: lock server-2001 True {"pid":5,"purpose":"session","clients":2,"profile":"full","at":"2026-01-01T00:00:00Z"}', "lf-pool: lock server-2011 free", 'lf-pool: lock server-2021 False {"pid":6}', "lf-pool: ram 2867 15606"].join(String.fromCharCode(13, 10)));
  const snap = { sha: "a".repeat(40), head: "b".repeat(40) };
  // GPU memory end to end (#2634, tools/lib/pool-vram.mjs): the router (chooseSessionMachine) reads free VRAM
  // per machine (this PC through opts.localVramMb, the laptop through remoteState's vramFreeMb) and sends a
  // client session to the machine whose card holds its clients, though the other has the RAM and is faster.
  {
    const vroot = scratchDir("lf-vram-");
    gitSync(["init", "-q", vroot], { windowsHide: true });
    writeFileSync(join(vroot, "lf.local.json"), JSON.stringify({ pool: { machines: [{ name: "local", lanes: { test: 1, session: 1 } }] } }));
    mkdirSync(join(vroot, "tmp", "wt", "locks"), { recursive: true });
    const quiet = () => {};
    const lapState = (vramFreeMb) => ({ locks: { "server-2001": null, "server-2011": null, "server-2021": null }, freeMb: 9000, totalMb: 15606, vramFreeMb });
    const choose = (slug, clients, profile, state, extra) =>
      pool.chooseSessionMachine(vroot, { clients, profile, waitMs: 600, meta: { slug }, log: quiet, opts: { probe: () => ({ reachable: true, build: null }), remoteState: () => state, pollMs: 100, diskMsg: null, localFreeMb: 9000, ...extra } });
    try {
      const vs = pool.poolSettings(vroot);
      check(vs.sessionReserveClientVramMb?.lowspec === 700 && vs.sessionReserveClientVramMb?.full === 1800 && vs.minFreeVramMb === 256, `pool settings do not carry the VRAM reserves (${JSON.stringify(vs.sessionReserveClientVramMb)}, floor ${vs.minFreeVramMb})`);
      const ps = pool.parseRemoteState("lf-pool: ram 9000 15606\nlf-pool: vram 5800\nlf-pool: vramtotal 8192\n");
      check(ps.vramFreeMb === 5800 && ps.vramTotalMb === 8192, "the remote state read does not carry free and total VRAM");
      check(pool.parseRemoteState("lf-pool: ram 9000 15606\n").vramFreeMb === null, "a remote state without the VRAM line is not unknown VRAM (null)");
      // This PC has the RAM and is first in the order, but its card is nearly full: two full clients (3600 MB) go to the laptop.
      const away = await choose("vram-local-full", 2, "full", lapState(6000), { localVramMb: 1000 });
      check(away?.name === "lf-testbox", `a 2-client full session went to a PC whose card has 1000 MB free (${away?.name ?? "null"}) while the laptop had 6000 MB`);
      // The same request with room on both stays in the RAM order (this PC first).
      const home = await choose("vram-both-roomy", 2, "full", lapState(6000), { localVramMb: 6000 });
      check(home?.name === "local", `with VRAM room on both machines the RAM order changed (${home?.name ?? "null"})`);
      // Lowspec clients (700 MB each) fit the same 1900 MB.
      const low = await choose("vram-lowspec", 2, "lowspec", lapState(6000), { localVramMb: 1900 });
      check(low?.name === "local", `a lowspec session did not fit 1900 MB of VRAM (${low?.name ?? "null"})`);
      // The laptop's card is full and this PC refuses (disk): the request queues, it does not start there.
      const nowhere = await choose("vram-laptop-full", 2, "full", lapState(1000), { diskMsg: "free disk 3.5 GB is under 5 GB" });
      check(nowhere === null, `a session started on a laptop with 1000 MB of VRAM free (${nowhere?.name ?? "null"})`);
      // An unreadable card skips the rule, never a refusal: the laptop answers no VRAM line and this PC refuses.
      const unknown = await choose("vram-unknown", 2, "full", lapState(null), { diskMsg: "free disk 3.5 GB is under 5 GB" });
      check(unknown?.name === "lf-testbox", `unknown VRAM refused the laptop (${unknown?.name ?? "null"})`);
      // A test-lane ordering (no client) ignores VRAM.
      const ranked = pool.rankedMachines(vroot, pool.loadMachines(vroot), vs, { reserveMb: 2300, vramReserveMb: 0, stateOf: () => lapState(0), localFreeMb: 9000, localVramMb: 0 });
      check(ranked.every((r) => r.room === true), "a job with no client was refused for VRAM in the machine order");
    } catch (e) {
      failures.push(`the VRAM scenario threw: ${e.message}`);
    } finally {
      rmSync(vroot, { recursive: true, force: true });
    }
  }
  // Machine choice by RAM headroom (2026-11-14: this PC at 0.4 GB free kept its first lanes while the
  // laptop, 6 GB free, idled). Rule: headroom = free - booting - reserve; a machine with headroom >= the floor
  // goes before one without; among those min(headroom, roomyMb) / budgetMultiplier, so two roomy machines
  // go to the faster one; the floor gates the first server on a machine too; a pin stays a pin.
  {
    const mroot = dir0();
    const local = pool.loadMachines(mroot).find((x) => x.via === "local");
    const lap = pool.loadMachines(mroot).find((x) => x.via === "ssh");
    const stt = pool.poolSettings(mroot);
    const lapState = (freeMb) => () => ({ locks: {}, freeMb, totalMb: 15606 });
    const names = (ms) => ms.map((x) => x.name).join();
    const order = (localFree, lapFree, extra = {}) => names(pool.orderMachines(mroot, [local, lap], stt, { stateOf: lapState(lapFree), localFreeMb: localFree, ...extra }));
    check(!!local && !!lap && lap.budgetMultiplier === 2, "tools/pool.json lost the laptop's 2x budgetMultiplier");
    // 1. a starved local plus a roomy remote goes to the remote (and the registry order is local first)
    check(order(400, 6000) === "lf-testbox,local", `a starved local was still tried before a roomy remote (${order(400, 6000)})`);
    check(names(pool.orderMachines(mroot, [lap, local], stt, { stateOf: lapState(400), localFreeMb: 6000 })) === "local,lf-testbox", "a starved remote was tried before a roomy local");
    // 2. both roomy goes to the faster machine, whichever is listed first
    check(order(9000, 12000) === "local,lf-testbox" && names(pool.orderMachines(mroot, [lap, local], stt, { stateOf: lapState(12000), localFreeMb: 9000 })) === "local,lf-testbox", "two roomy machines did not go to the faster one");
    check(order(3500, 9000) === "local,lf-testbox", "a local machine with ample RAM lost to the slower laptop");
    check(order(2500, 9000) === "lf-testbox,local", "a local machine with little headroom beat a laptop with a lot");
    check(order(5000, 5000, { reserveMb: 2000 }) === "local,lf-testbox" && order(3600, 6000, { reserveMb: 2300 }) === "lf-testbox,local", "the job's reserve is not taken off the headroom");
    check(order(900, undefined) === "lf-testbox,local", "a remote whose RAM could not be read went after a starved local");
    check(order(5000, null) === "local,lf-testbox", "a remote whose RAM could not be read went before a local with room");
    // 3. both starved: neither has room, nothing starts (the gate refuses each; the wait ticket names them)
    const starved = q.rankMachines([{ name: "local", freeMb: 600, multiplier: 1 }, { name: "lf-testbox", freeMb: 900, multiplier: 2 }], { minFreeMb: stt.minFreeMb });
    check(starved.every((r) => r.room === false), "a machine under the floor was reported to have room");
    const gate = (freeMb, blocked = {}) => pool.tryLocal(mroot, { ...local, lanes: null, slots: 1 }, { lock: "server-test-1", index: 1, port: 2002 }, { slug: "starved", purpose: "test only" }, { freeMb, blocked });
    const bl = {};
    check(gate(400, bl) === null && !!bl.ram && bl.needMb === stt.minFreeMb + stt.testReserveMb, "the first local lane started a test at 0.4 GB free");
    const roomy = gate(4000);
    check(!!roomy, "the first local lane refused a test with 4 GB free");
    roomy?.release();
    // 4. a pinned job stays pinned, and pool status says who has room
    check(names(pool.resolveMachines(mroot, { mode: "local" })) === "local" && names(pool.resolveMachines(mroot, { machine: "lf-testbox" })) === "lf-testbox" && names(pool.resolveMachines(mroot, { mode: "remote" })) === "lf-testbox", "a pinned job was given machines beyond its pin");
    const pinnedT = { stuck: "ram", pinned: true, machines: ["local"], needMb: 1500 };
    const hint = q.waitReason(pinnedT, 0, { freeMbOf: (n) => ({ local: 400, "lf-testbox": 6000 })[n], otherMachines: ["lf-testbox"] });
    check(/ram: needs 1\.5 GB free, local has 0\.4 \(pinned; lf-testbox has room\)$/.test(hint), `pool status does not say the other machine has room (${hint})`);
    check(!/pinned/.test(q.waitReason({ ...pinnedT, pinned: false }, 0, { freeMbOf: () => 6000, otherMachines: ["lf-testbox"] })) && !/pinned/.test(q.waitReason(pinnedT, 0, { freeMbOf: (n) => ({ "lf-testbox": 900 })[n], otherMachines: ["lf-testbox"] })), "the pinned hint shows for a job that may move or when the other machine has no room");
    const warn = (localFree, lapFree) => pool.pinWarning(mroot, [local], [lap], stt, { flag: "--local", stateOf: lapState(lapFree), localFreeMb: localFree });
    check(/pinned to local \(--local\); lf-testbox has room/.test(warn(400, 6000) ?? ""), `no queue-time warning for a pin onto a starved machine (${warn(400, 6000)})`);
    check(warn(9000, 9000) === null && warn(400, 900) === null, "a pin that costs nothing, or with no room anywhere, still warned");
    // Remote RAM is read once per ttl, not per decision.
    {
      let reads = 0;
      const rd = () => (++reads, { locks: {}, freeMb: 5000 });
      const t0 = 1000000;
      const cm = { name: "cache-probe" };
      pool.remoteStateCached(cm, { read: rd, now: t0 });
      pool.remoteStateCached(cm, { read: rd, now: t0 + 5000 });
      pool.remoteStateCached(cm, { read: rd, now: t0 + 9000 });
      check(reads === 2, `the remote RAM read was not cached for its ttl (${reads} reads for 3 decisions over 9 s)`);
    }
    // 5. one worktree's newer request replaces the older: a waiter's rewrite must not bring a dropped ticket back
    {
      const f = pool.writeTicket(mroot, { pid: process.pid, at: new Date().toISOString(), slug: "river", purpose: "session", lane: "session", machines: ["local"], waitingOn: [] });
      check(pool.rewriteTicket(mroot, f, { pid: process.pid, at: new Date().toISOString(), slug: "river", purpose: "session", lane: "session", machines: ["local"], waitingOn: ["server-2001"] }) === true && pool.liveTickets(mroot).some((t) => t.file === f), "a live ticket could not be rewritten");
      pool.dropTicket(mroot, f);
      check(pool.rewriteTicket(mroot, f, { pid: process.pid, at: new Date().toISOString(), slug: "river", purpose: "session", lane: "session", machines: ["local"], waitingOn: ["ram"] }) === false && !pool.liveTickets(mroot).some((t) => t.file === f), "a replaced request came back when its waiter rewrote the ticket (one worktree queued twice)");
    }
    // 6. `ci` and `wt ship` take a test lane only for the suite: no lane or slot is acquired outside it.
    {
      const src = readFileSync(join(dirname(fileURLToPath(import.meta.url)), "..", "cli.mjs"), "utf8");
      const body = (name) => {
        const i = src.indexOf(`function ${name}(`);
        const j = src.indexOf("\n}\n", i);
        return i < 0 || j < 0 ? "" : src.slice(i, j);
      };
      const bad = ["cmdCi", "cmdBuild", "cmdRunArea", "wtShipCmd", "wtGateCmd", "runWorktreeCli", "cmdTest"].filter((n) => /acquireSlot\(|withServerSlot\(|SERVER_SLOT|server-2001|server-test/.test(body(n)));
      check(bad.length === 0 && body("cmdCi").length > 100 && /acquireSlot\(/.test(body("testOnce")), `a lane is taken outside the suite run in: ${bad.join(", ") || "(function not found)"}`);
      // The suite and the placement audit of `ci` / `wt ship` / `wt gate` go through the pool's "any" choice, never a pin.
      const pinned = ["cmdCi", "wtShipCmd", "wtGateCmd", "gateArgs"].filter((n) => /--local|--remote|--machine|mode: "local"|local: true/.test(body(n)));
      check(pinned.length === 0 && body("gateArgs").length > 50, `the gate pins its test runs to a machine in: ${pinned.join(", ") || "(function not found)"}`);
      check(!/local: true|"--local"/.test(src.slice(src.indexOf("  ci: (flags)"), src.indexOf("\n", src.indexOf("  ci: (flags)")))), "the ci command pins its test runs");
    }
    // 7. the placement audit (the last step of ci / wt ship) is a test run like any other: no --local, and
    // its input list and out.txt travel with a run the pool sends to another machine.
    {
      const pa = await import("../../agent-box/place-audit.mjs");
      check(!pa.auditTestArgs().includes("--local") && pa.auditTestArgs({ local: true }).includes("--local") && pa.auditTestArgs().includes("LF_Test_PlacementAuditTown"), `the placement audit pins its test run to this PC (${pa.auditTestArgs().join(" ")})`);
      const plan = tb.remoteFilePlan("C:\\LF\\Life-Framework-rt-x\\", { env: { LF_PLACE_AUDIT_IN: "C:/wt/tmp/place-audit/in.txt" }, down: [{ from: "server/profile/test/profile/place-audit/out.txt", to: "C:/wt/out.txt" }] });
      check(plan.uploads[0]?.to === "C:/LF/Life-Framework-rt-x/tmp/remote-in/in.txt" && /^\$env:LF_PLACE_AUDIT_IN = '.*tmp\\remote-in\\in\.txt'$/.test(plan.env[0] ?? "") && plan.downloads[0]?.from === "C:/LF/Life-Framework-rt-x/server/profile/test/profile/place-audit/out.txt", `a remote audit run does not carry its input and output (${JSON.stringify(plan)})`);
      check(tb.remoteFilePlan("C:/LF/x").uploads.length === 0 && tb.remoteFilePlan("C:/LF/x").env.length === 0, "a run without files got file steps");
      // the same any-choice that takes a roomy remote for the suite takes it for the audit
      check(names(pool.resolveMachines(mroot, { mode: "any" })) === "local,lf-testbox" && order(400, 6000) === "lf-testbox,local", "the audit's any-choice does not pick the machine with room");
      // The placement probe (tools/place/place.mjs serverRun) asks for "any, this PC first while it has room":
      // never --local. Roomy PC goes first even when the laptop scores higher; a starved PC goes after the laptop.
      check(pa.auditTestArgs({ preferLocal: true }).includes("--prefer-local") && !pa.auditTestArgs({ preferLocal: true }).includes("--local"), `the probe's test args pin it to this PC or drop the pool (${pa.auditTestArgs({ preferLocal: true }).join(" ")})`);
      check(order(2500, 6000, { preferLocal: true }) === "local,lf-testbox", `a probe does not take this PC while it has room (${order(2500, 6000, { preferLocal: true })})`);
      check(order(400, 6000, { preferLocal: true }) === "lf-testbox,local", `a probe stays on this PC under the RAM floor (${order(400, 6000, { preferLocal: true })})`);
      check(JSON.stringify(q.preferRoomy([{ name: "b", room: true }, { name: "a", room: true }, { name: "c", room: false }], "a").map((r) => r.name)) === '["a","b","c"]' && JSON.stringify(q.preferRoomy([{ name: "b", room: true }, { name: "a", room: false }], "a").map((r) => r.name)) === '["b","a"]', "preferRoomy does not move only a roomy PC to the front");
    }
    rmSync(mroot, { recursive: true, force: true });
  }
}
});

section("lane run folders and the rdb plan", async () => {
{
  const lroot = scratchDir("lf-lanes-");
  try {
    gitSync(["init", "-q", lroot], { windowsHide: true });
    const box = { name: "lf-x", via: "ssh", host: "lf-x", root: "C:/LF/Life-Framework", slots: 1, lanes: { test: 2, session: 1 } };
    const lsettings = { minFreeMb: 1500, sessionReserveServerMb: 600, sessionReserveClientMb: 850, sessionReserve: { lowspec: { serverMb: 600, clientMb: 800 } } };
    const snap = { sha: "a".repeat(40), head: "b".repeat(40) };
    const hc = pool.holderConfig(lroot, box, snap, { purpose: "test only", settings: lsettings });
    check(hc.slots.length === 2 && hc.slots.every((x) => x.shared && x.dir === `C:/LF/${pool.LANE_DIR_PREFIX}${x.lock}`), `remote test lanes do not run in the lane's shared folder (${JSON.stringify(hc.slots)})`);
    check(new Set(hc.slots.map((x) => x.dir)).size === hc.slots.length, "two test lanes share one run folder");
    const sess = pool.holderConfig(lroot, box, snap, { purpose: "session", settings: lsettings });
    check(sess.slots.every((x) => !x.shared && /Life-Framework-rt-/.test(x.dir)), `session lanes moved into shared folders (${JSON.stringify(sess.slots)})`);
    check(!pool.holderConfig(lroot, box, snap, { slots: 0, purpose: "gate", suffix: "-gate", settings: lsettings }).slots.length && /Life-Framework-rt-.*-gate$/.test(pool.holderConfig(lroot, box, snap, { slots: 0, purpose: "gate", suffix: "-gate", settings: lsettings }).dir), "a sync-only gate run lost its own folder");
    check(pool.holderConfig(lroot, { ...box, lanes: undefined }, snap, { purpose: "test only", settings: lsettings }).slots.every((x) => !x.shared), "a machine without lanes got shared test folders");
    check(tb.bundleSlug("C:/LF/Life-Framework-lane-server-test-1", 11) !== tb.bundleSlug("C:/LF/Life-Framework-lane-server-test-1", 12), "two processes bundle under one ref name");
    check(!/clean-run-folder/.test(tb.psCheckoutOnly({ rDir: "C:/x/Life-Framework-rt-a", snap }, null)) && /clean-run-folder/.test(tb.psCheckoutOnly({ rDir: "C:/x/Life-Framework-lane-server-test-1", shared: true, snap }, null)), "only a shared folder is cleaned after the checkout");
    // The generated box-side clean, run for real: a main clone with tools/link-safety.mjs, a linked lane worktree.
    const main = join(lroot, "main");
    mkdirSync(join(main, "tools"), { recursive: true });
    mkdirSync(join(main, "addons", "A"), { recursive: true });
    writeFileSync(join(main, "tools", "link-safety.mjs"), readFileSync(new URL("../link-safety.mjs", import.meta.url)));
    writeFileSync(join(main, "addons", "A", "Tracked.c"), "tracked");
    writeFileSync(join(main, ".gitignore"), "tmp/\nresourceDatabase.rdb\n");
    const g = (...a) => gitSync(["-c", "user.name=t", "-c", "user.email=t@t", ...a], { windowsHide: true, encoding: "utf8" });
    g("init", "-q", main);
    g("-C", main, "add", "-A");
    g("-C", main, "commit", "-q", "-m", "base");
    const lane = join(lroot, "Life-Framework-lane-server-test-1");
    g("-C", main, "worktree", "add", "-q", "--detach", lane);
    const install = join(lroot, "steam", "core");
    mkdirSync(install, { recursive: true });
    writeFileSync(join(install, "core.gproj"), "sentinel");
    writeFileSync(join(lane, "addons", "A", "Stray.c"), "another worktree's file");
    writeFileSync(join(lane, "addons", "A", "resourceDatabase.rdb"), "rdb");
    mkdirSync(join(lane, "addons", "A", "gen"), { recursive: true });
    symlinkSync(install, join(lane, "addons", "A", "gen", "core"), "junction");
    mkdirSync(join(lane, "tmp", "remote-in"), { recursive: true });
    const ps = [`$dir = '${lane.replace(/'/g, "''")}'`, "Set-Location -LiteralPath $dir", "$in = Join-Path $dir 'tmp\\remote-in'", ...tb.psCleanShared(), "Write-Host 'clean-ok'"].join("\n");
    const out = (await runPs(ps)).out;
    check(/lf-remote: cleaned 2 untracked path/.test(out) && /clean-ok/.test(out), `the box-side clean did not run (${out.trim().split(/\r?\n/).slice(-3).join(" | ")})`);
    check(!existsSync(join(lane, "addons", "A", "Stray.c")) && !existsSync(join(lane, "addons", "A", "gen")), "the box-side clean left another worktree's files under addons/");
    check(existsSync(join(lane, "addons", "A", "resourceDatabase.rdb")) && existsSync(join(lane, "addons", "A", "Tracked.c")), "the box-side clean took the rdb or a tracked file");
    check(existsSync(join(install, "core.gproj")), "the box-side clean followed a junction into the install");
  } finally {
    const { unlinkReparsePoints } = await import("../link-safety.mjs");
    unlinkReparsePoints(lroot);
    rmSync(lroot, { recursive: true, force: true });
  }
}

{
  const rr = scratchDir("lf-rdbplan-");
  try {
    const core = join(rr, "addons", "LifeFramework");
    mkdirSync(core, { recursive: true });
    writeFileSync(join(core, "Thing.et"), "");
    writeFileSync(join(core, "Thing.et.meta"), 'MetaFileClass {\n Name "{0123456789ABCDEF}Thing.et"\n}\n');
    writeFileSync(join(core, "resourceDatabase.rdb"), "no entries");
    const wb = { name: "lf-x", via: "ssh", caps: ["server", "workbench", "rdb"] };
    const noWb = { name: "lf-y", via: "ssh", caps: ["server", "workbench"] };
    check(tb.refreshesRdb(wb) && !tb.refreshesRdb(noWb) && !tb.refreshesRdb({ name: "local", via: "local", caps: ["workbench", "rdb"] }), "refreshesRdb: only a pool machine with the rdb cap refreshes its own rdb");
    check(tb.staleRdbAddons(rr).join() === "LifeFramework", `a stale rdb is not seen as stale (${tb.staleRdbAddons(rr).join()})`);
    const p1 = tb.rdbPlan(rr, wb, {});
    check(p1.toSend.length === 0 && p1.stale.has("LifeFramework"), "a stale rdb is sent to a machine that refreshes its own");
    check(tb.rdbPlan(rr, noWb, {}).toSend.length === 1, "a machine without the rdb cap is not sent this PC's rdb");
    const name = Buffer.from("thing.et", "utf8");
    const guid = Buffer.from("0123456789ABCDEF", "hex").reverse();
    writeFileSync(join(core, "resourceDatabase.rdb"), Buffer.concat([name, guid]));
    const p2 = tb.rdbPlan(rr, wb, {});
    check(!tb.staleRdbAddons(rr).length && p2.toSend.length === 1, "a fresh rdb is not sent to a machine that refreshes its own");
    check(tb.rdbPlan(rr, wb, { LifeFramework: p2.toSend[0]?.hash }).toSend.length === 0, "an rdb the run folder already has is sent again");
  } finally {
    rmSync(rr, { recursive: true, force: true });
  }
}
});

process.exitCode = await S.run({
  failed: () => failures.length,
  summary: (n) => {
    guard.uninstall();
    return n ? 'pool-selftest: FAIL' : "pool-selftest: OK (dead remote owner reclaimed, config re-read per poll, hung holder reclaimed + logged, lanes, priority order + promotion, RAM gate, self-deadlock, idle-session reaper, session hold cap + warning + record, queue age kept across retries, runtime budgets, a machine's own hostname entry is local there, sessions consider every machine, a failed bundle fetch shows git's error, retries, then asks for a full bundle, stacked session requests collapse to one, old session folders are removed link-safely, a low disk refuses a start, a session of any size takes whichever machine has the lane and the RAM, a machine that comes back is used, a starved RAM head drains its machine, the laptop is never over-committed, remote tests use every lane behind a RAM gate, a machine that goes away requeues the run)";
  },
});
