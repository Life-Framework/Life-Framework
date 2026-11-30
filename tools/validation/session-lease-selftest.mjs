// Proves a proof verb in flight keeps its session's lease (#5233): `harness.mjs` stamps the lease busy for a long verb
// (walk, drive, a flow step, anything waiting past 15 s) so the pool's hold cap waits for it instead of closing the
// session mid-run (the 2026-11-28 walk-and-park proof lost its session at the cap with the walk still going).
// inputs: tools/lib/session-lease.mjs, tools/lib/pool-queue.mjs, agent-box/harness.mjs
// red-proof: 2026-11-30, on origin/main session-lease.mjs had no inFlightBusyMs and sendCommand stamped every command with busyMs 0
// (the import failed; a `walk` command left lease.json without busyUntil).
import { existsSync, mkdirSync, readFileSync, writeFileSync } from "node:fs";
import { join } from "node:path";
import { scratchDir } from "../lib/scratch.mjs";
import { busyDefersClose } from "../lib/pool-queue.mjs";
import { inFlightBusyMs, lastActiveMs, readLease, touchLease } from "../lib/session-lease.mjs";

const failures = [];
const check = (ok, msg) => {
  if (!ok) failures.push(msg);
};

// The busy window of a command: none for a quick one, its own timeout plus a beat for a slow one, five minutes for the
// verbs that run on after they answer (a walk, a drive, a flow).
check(inFlightBusyMs("state", 8000) === 0, "a quick `state` was stamped busy");
check(inFlightBusyMs("capture", 25000) >= 25000, "a 25 s capture was not stamped busy for its timeout");
check(inFlightBusyMs("walk", 8000) >= 5 * 60000, "a `walk` was not stamped busy past its answer");
check(inFlightBusyMs("walkplayer", 8000) >= 5 * 60000, "a `walkplayer` was not stamped busy past its answer");
check(inFlightBusyMs("drive", 8000) >= 5 * 60000, "a `drive` was not stamped busy past its answer");
check(inFlightBusyMs("parkat", 8000) === 0, "`parkat` answers at once and needs no busy window");
check(inFlightBusyMs("flow", 8000) >= 5 * 60000, "a `flow` was not stamped busy");
check(inFlightBusyMs("walk", 900000) <= 15 * 60000, "a busy window outgrew the 15 minute ceiling");

// A session whose walk is in flight is not closed at the hold cap; one whose walk ended is.
const sdir = scratchDir("lf-lease-");
const held = 25 * 60000;
const opts = { capMin: 20, graceMin: 5, extraMin: 20 };
touchLease(sdir, "walk", inFlightBusyMs("walk", 8000));
const lease = readLease(sdir);
check(lease.lastVerb === "walk" && Date.parse(lease.busyUntil) > Date.now() + 4 * 60000, `touchLease for a walk wrote ${JSON.stringify(lease)}`);
check(busyDefersClose({ busyUntilMs: Date.parse(lease.busyUntil), now: Date.now(), heldMs: held, ...opts }), "the hold cap closed a session with a walk in flight");
check(!busyDefersClose({ busyUntilMs: Date.now() - 1000, now: Date.now(), heldMs: held, ...opts }), "the hold cap kept a session whose walk ended");
check(lastActiveMs(sdir, NaN) >= Date.parse(lease.busyUntil), "a busy session was not counted active until its busyUntil");

// harness.mjs does the stamping: sendCommand names the verb and timeout to the lease.
const harness = readFileSync(new URL("../../agent-box/harness.mjs", import.meta.url), "utf8");
check(/inFlightBusyMs\(spec\.verb, timeoutMs\)/.test(harness), "agent-box/harness.mjs sendCommand does not stamp the lease with inFlightBusyMs");

if (failures.length) {
  for (const f of failures) console.log(`FAIL  ${f}`);
  console.log("session-lease-selftest: FAIL");
  process.exit(1);
}
console.log("session-lease-selftest: OK (a proof verb in flight keeps the lease)");
