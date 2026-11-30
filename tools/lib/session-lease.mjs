// A session's lease: when its last harness command ran, and an optional
// explicit extension. The pool closes a session idle past the limit while
// others queue (tools/remote/pool.mjs reapIdleSessions). Kept in lease.json
// beside session.json so a harness command never rewrites the session record.

import { existsSync, mkdirSync, readFileSync, rmSync, statSync, writeFileSync } from "node:fs";
import { writeFileAtomic } from "./atomic-file.mjs";
import { basename, dirname, join, resolve } from "node:path";

export function sessionBase(env = process.env) {
  const base = env.LOCALAPPDATA || join(env.USERPROFILE || ".", "AppData", "Local");
  return join(base, "LifeFramework", "session");
}

// One dir per checkout (named after the checkout folder).
export function sessionDirOf(root, env = process.env) {
  if (env.LF_SESSION_DIR) return env.LF_SESSION_DIR;
  return join(sessionBase(env), basename(resolve(root)));
}

const leaseFile = (dir) => join(dir, "lease.json");

export function readLease(dir) {
  try {
    return JSON.parse(readFileSync(leaseFile(dir), "utf8"));
  } catch {
    return {};
  }
}

function writeLease(dir, lease) {
  try {
    mkdirSync(dir, { recursive: true });
    const f = leaseFile(dir);
    writeFileAtomic(f, JSON.stringify(lease));
  } catch {}
}

// A harness or session command ran now. Never throws. busyMs > 0 (the heartbeat of a running proof or restart,
// session-heartbeat.mjs) also says the session is busy until now + busyMs: the pool judges a busy session as active
// and does not close it on the hold cap until the command is done (pool-queue.mjs busyDefersClose).
export function touchLease(dir, verb = "", busyMs = 0) {
  if (!dir || !existsSync(dir)) return;
  const lease = readLease(dir);
  const now = Date.now();
  const busy = busyMs > 0 ? { busyUntil: new Date(now + busyMs).toISOString(), busyVerb: String(verb).slice(0, 40) } : {};
  writeLease(dir, { ...lease, lastCommandAt: new Date(now).toISOString(), lastVerb: String(verb).slice(0, 40), ...busy });
}

// Verbs that keep running after they answer (a walk to a spot, a drive, a flow): a proof sends one and then waits or
// polls, so the session must read as busy while it goes (#5233).
export const LONG_VERBS = new Set(["walk", "walkplayer", "drive", "vehicle", "flow", "journey"]);
export const LONG_VERB_BUSY_MS = 5 * 60000;
export const SLOW_COMMAND_MS = 15000;
export const BUSY_CEILING_MS = 15 * 60000;
const BUSY_BEAT_MS = 30000;

// How long a harness command in flight keeps its session busy: 0 for a quick one, its timeout plus a beat for a slow
// one, at least five minutes for a long verb. A hung proof is still bounded by the pool's extra window.
export function inFlightBusyMs(verb, timeoutMs = 0) {
  let ms = 0;
  if (timeoutMs > SLOW_COMMAND_MS) ms = timeoutMs + BUSY_BEAT_MS;
  if (LONG_VERBS.has(String(verb))) ms = Math.max(ms, LONG_VERB_BUSY_MS, timeoutMs + BUSY_BEAT_MS);
  return Math.min(ms, BUSY_CEILING_MS);
}

// `session.mjs lease [minutes]`: this session stays up for that long even idle.
export function extendLease(dir, minutes) {
  const lease = readLease(dir);
  const until = new Date(Date.now() + minutes * 60000).toISOString();
  writeLease(dir, { ...lease, leaseUntil: until, lastCommandAt: new Date().toISOString(), lastVerb: "lease" });
  return until;
}

// A client box is <session dir>/client<n>/profile/agent-box; null when it is not one.
export function sessionDirOfBox(box) {
  const profile = dirname(box);
  const client = dirname(profile);
  if (basename(box) !== "agent-box" || basename(profile) !== "profile" || !/^client\d+$/.test(basename(client))) return null;
  return dirname(client);
}

// kind: "lease" (idle) or "hold-cap"; session down reads it to record who closed the session.
export function markReaped(dir, why, kind = "lease") {
  try {
    writeFileSync(join(dir, "reaped.json"), JSON.stringify({ at: new Date().toISOString(), why, kind }));
  } catch {}
}

// The hold-cap warning (tools/remote/pool.mjs reapIdleSessions): a waiter found this
// session past its cap. holdWarnedAt starts the grace; holdWarnShown says the holder
// has been told; holdSeenAt is the waiter's last pass, so a warning whose waiters left
// is started over when one comes back.
export function noteHoldWarning(dir, { waiting, graceMin, now = Date.now() }) {
  const lease = readLease(dir);
  const warned = Date.parse(lease.holdWarnedAt);
  const stale = Number.isFinite(warned) && now - Date.parse(lease.holdSeenAt) > 60000;
  const fresh = !Number.isFinite(warned) || stale;
  writeLease(dir, {
    ...lease,
    holdWarnedAt: fresh ? new Date(now).toISOString() : lease.holdWarnedAt,
    holdWarnShown: fresh ? false : lease.holdWarnShown,
    holdWaiting: waiting,
    holdGraceMin: graceMin,
    holdSeenAt: new Date(now).toISOString(),
  });
  return { warnedAtMs: fresh ? now : warned, fresh };
}

// Once per warning: the one line the holder sees on its next harness or session
// command, or "".
export function takeHoldWarning(dir) {
  if (!dir || !existsSync(dir)) return "";
  const lease = readLease(dir);
  if (!lease.holdWarnedAt || lease.holdWarnShown) return "";
  writeLease(dir, { ...lease, holdWarnShown: true });
  return `session: ${lease.holdWaiting ?? 1} waiting; finish and run \`node agent-box/session.mjs down\` within ${lease.holdGraceMin ?? 5} min or it is closed`;
}

export function readReaped(dir) {
  try {
    return JSON.parse(readFileSync(join(dir, "reaped.json"), "utf8"));
  } catch {
    return null;
  }
}

// When the session was last active, as epoch ms: the newest of its last
// command, its ready/start time, and the lock time (a session still coming up).
export function lastActiveMs(dir, lockAt) {
  let session = null;
  try {
    session = JSON.parse(readFileSync(join(dir, "session.json"), "utf8"));
  } catch {}
  const lease = readLease(dir);
  const t = [lease.lastCommandAt, lease.busyUntil, session?.readyAt, session?.startedAt, lockAt].map((x) => Date.parse(x)).filter(Number.isFinite);
  // A harness of before the lease (no lease.json) still writes command.txt / result.txt in
  // each client's box on every command: their mtimes show a session is being driven.
  // Every client, not the first three: a 4-client session driven on client 4 only looked idle.
  for (let n = 1; n <= 8; n++) {
    for (const f of ["command.txt", "result.txt"]) {
      try {
        t.push(statSync(join(dir, `client${n}`, "profile", "agent-box", f)).mtimeMs);
      } catch {}
    }
  }
  return t.length ? Math.max(...t) : NaN;
}

// A fresh `session up`: nothing of the previous session's lease or closure carries over.
export function resetLease(dir) {
  for (const f of ["lease.json", "reaped.json"]) {
    try {
      rmSync(join(dir, f), { force: true });
    } catch {}
  }
}
