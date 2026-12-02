// tools/lib/selftest-sections.mjs - run the independent sections of a selftest in parallel child processes.
//
// A git-heavy selftest is a chain of scenes that each build their own scratch repo and share nothing. Run in one
// process they take the sum of their times (spawnSync blocks the event loop), so the check is the long pole of
// `tools\cli validate`. This splits them: the file registers each scene with `add(name, fn)`; the parent runs
// the file again once per scene (env LF_SELFTEST_SECTION=<name>) with up to LF_SELFTEST_JOBS (default 4) at a time,
// replays each child's output in registration order, and adds up the failures. Every assertion still runs, in the
// same code, once; only the process it runs in changed.
//
//   const S = sections(import.meta.url);
//   S.add("string union", () => { ...assertions that call fail()... });
//   process.exit(await S.run({ failed: () => failed, summary: (n) => `SUMMARY foo ${n ? "fail" : "ok"}` }));
//
// In a child, run() runs that one section and returns its failure count as the exit code (min(count, 100); a crash
// is exit 1 with its message on stderr). Top-level code of the file runs in every process: put only declarations
// and cheap setup there, and any pure assertions in a section of their own.
import { spawn } from "node:child_process";
import { writeSync } from "node:fs";
import { cpus, freemem } from "node:os";
import { fileURLToPath } from "node:url";

export function sectionJobs(env = process.env, cpuCount = cpus().length) {
  const n = Number(env.LF_SELFTEST_JOBS);
  if (Number.isInteger(n) && n >= 1) return n;
  return Math.max(2, Math.min(4, Math.floor(cpuCount / 2)));
}

export function sections(importMetaUrl) {
  const file = fileURLToPath(importMetaUrl);
  const list = [];
  const add = (name, fn) => {
    if (list.some((s) => s.name === name)) throw new Error(`selftest-sections: duplicate section '${name}'`);
    list.push({ name, fn });
  };

  // opts.failed(): this process's failure count so far. opts.summary(n): the parent's final line (optional).
  async function run(opts = {}) {
    const failedNow = opts.failed ?? (() => 0);
    const only = process.env.LF_SELFTEST_SECTION;
    if (only !== undefined) {
      const s = list.find((x) => x.name === only);
      if (!s) {
        console.log(`FAIL  selftest-sections: no section named '${only}'`);
        return 1;
      }
      watchExit(only, failedNow);
      await s.fn();
      return Math.min(failedNow(), 100);
    }
    const results = new Array(list.length);
    let next = 0;
    const worker = async () => {
      for (let i = next++; i < list.length; i = next++) {
        results[i] = await runSection(file, list[i].name);
      }
    };
    await Promise.all(Array.from({ length: Math.min(sectionJobs(), list.length) }, worker));
    let failed = 0;
    list.forEach((s, i) => {
      const r = results[i];
      if (r.stdout) process.stdout.write(r.stdout.endsWith("\n") ? r.stdout : `${r.stdout}\n`);
      if (r.stderr) process.stderr.write(r.stderr.endsWith("\n") ? r.stderr : `${r.stderr}\n`);
      if (r.code !== 0) {
        failed += Math.max(1, r.code ?? 1);
        console.log(`FAIL  section '${s.name}' exited ${r.code}${r.signal ? ` (${r.signal})` : ""}`);
      }
    });
    if (opts.summary) console.log(opts.summary(failed));
    return failed ? 1 : 0;
  }

  return { add, run };
}

// A section that ends non-zero must never end silently (merge-drivers-selftest, CI run 46976926900: "section 'a
// scratch git init that always fails says so' exited 1" with no stdout and no stderr). In a section child this
// writes, synchronously and to stderr, who ended the process and with what: the exit code, how many failures
// were counted, the stack of a process.exit() call, and any throw or rejection nobody caught. Only a process
// ended from outside (TerminateProcess leaves exit code 1) says nothing here; runChild notes that case.
function watchExit(name, failedNow) {
  const started = Date.now();
  const say = (text) => {
    try {
      writeSync(2, `${text}\n`);
    } catch {}
  };
  const realExit = process.exit;
  process.exit = (code) => {
    if (code) say(`section '${name}': process.exit(${code}) called at ${new Error().stack.split("\n").slice(2, 6).join(" | ").replace(/\s+/g, " ")}`);
    return realExit.call(process, code);
  };
  process.on("uncaughtException", (e) => {
    say(`section '${name}': uncaught ${e?.stack ?? e}`);
    realExit.call(process, 1);
  });
  process.on("unhandledRejection", (e) => {
    say(`section '${name}': unhandled rejection ${e?.stack ?? e}`);
    realExit.call(process, 1);
  });
  process.on("exit", (code) => {
    if (code) say(`section '${name}': ended with exit ${code} after ${Date.now() - started} ms, ${failedNow()} failure(s) counted`);
  });
}

// What a child that ended non-zero and wrote nothing can still say: how long it ran and how much RAM was free.
export function silentSectionNote(name, r, ms, freeMb) {
  if (r.code === 0 || String(r.stdout ?? "").trim() || String(r.stderr ?? "").trim()) return "";
  return `section '${name}' printed nothing and ended with exit ${r.code}${r.signal ? ` (signal ${r.signal})` : ""} after ${ms} ms, ${freeMb} MB RAM free; its exit hook never ran, so it was ended from outside (TerminateProcess) or died before the section started`;
}

// A section is self-contained (its own scratch folder, nothing shared), so one that was ended from outside and said
// nothing is run once more, behind a loud `SILENT-SECTION` line on stderr (the CI log keeps the evidence). A
// section that wrote anything, including its own exit-hook line, is a real result and is never re-run. Seen on
// the Windows runner: merge-drivers-selftest 2026-11-22 and CI run 46976926900, world-sync-selftest 2026-11-27 -
// exit 1, no signal, no output, under heavy process churn; 24 loaded runs here never reproduced it.
async function runSection(file, name) {
  const first = await runChild(file, name);
  if (!first.silent) return first;
  const line = `SILENT-SECTION ${first.stderr.trim()}; running it once more`;
  console.error(line);
  const second = await runChild(file, name);
  if (second.silent) return { ...second, stderr: `${first.stderr}${second.stderr}` };
  return second;
}

function runChild(file, name) {
  return new Promise((resolve) => {
    const started = Date.now();
    let stdout = "";
    let stderr = "";
    const child = spawn(process.execPath, [file, ...process.argv.slice(2)], {
      windowsHide: true,
      stdio: ["ignore", "pipe", "pipe"],
      env: { ...process.env, LF_SELFTEST_SECTION: name },
    });
    child.stdout.on("data", (d) => { stdout += d; });
    child.stderr.on("data", (d) => { stderr += d; });
    child.on("error", (e) => resolve({ code: 1, stdout, stderr: `${stderr}failed to start section '${name}': ${e.message}\n` }));
    child.on("close", (code, signal) => {
      const r = { code: code ?? 1, signal, stdout, stderr };
      const note = silentSectionNote(name, r, Date.now() - started, Math.round(freemem() / 1048576));
      resolve(note ? { ...r, stderr: `${note}\n`, silent: true } : r);
    });
  });
}
