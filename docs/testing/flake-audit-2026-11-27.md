# Flake audit, 2026-11-27

Source: `tmp/logs/main-guard-flakes.log` (108 entries, 2026-11-16 to 2026-11-26): steps the main guard saw fail once and
pass on the recheck ("red twice" rule). This audit ranks them, finds causes where the evidence survives, and fixes what
is still live.

## Ranking

| Step / test | Hits | Last seen | State |
|---|---|---|---|
| `debugworld/entity-collision` (suite) | 40 | 11-21 | fixed before this audit (tests delete what they spawn; `BaseWorldClear`, `Armory`, `CargoBedPersist`, `Siren` clean up) |
| pre-move e2e | 24 | 11-25 | step retired with the M3 move; no evidence left |
| validate selftests (all) | 36 | 11-26 | **fixed here**, see below |
| `lockers/lost-and-found` | 6 | 11-22 | fixed 11-23 (`a2fb9d945`, stranger reclaims from the owner position) |
| `spawn/point-floor` | 5 | 11-22 | no recurrence in 5 days; cause unproven, see "Not fixed" |
| `persist/save-newer-version` | 4 | 11-17 | fixed 11-18 (`744f2af68`, newer save written in pieces to a file) |
| `quests/signals-progress` | 4 | 11-18 | fixed 11-23 (`cf7275099`, follows the 30-level ladder) |
| `placement/policy-cost` | 2 | 11-18 | fixed 11-18 (`1bc3db9b2`, fixed clear spot) |
| `farming/plant-world-reset` | 2 | 11-19 | no recurrence; evidence gone |
| `housing/furniture` | 1 | 11-19 | no recurrence; evidence gone |
| `reputation/contract-tracker` | 1 | 11-24 | **fixed here** |
| suite crash in the pack leg | 2 | 11-24 | engine access violation, same offset both times; **diagnosis added here** |

Evidence problem: of the ten in-game flakes only the 11-24 ones still had a raw log. The flake log named the failing
run's compact transcript, which lists the failed test but not its assertion lines, and the raw `test-*.log` rotates away
within hours. That is fixed here (see "Pipeline").

## Fixed here

### Node selftests (validate probes)

| Selftest | Cause | Fix |
|---|---|---|
| `wt-lock-contention-selftest` (7 hits) | A fixed 3 s window. On a loaded box a worker got a few hundred ms of CPU and took the lock 4 or 7 times; the check wants 10. | Work-based: each worker makes 1500 tries behind a start barrier (all four workers have imported `wt.mjs` before any churns), 60 s cap. 5 runs in a row green, 5 s each, plus 4 at once. |
| `merge-drivers`, `world-sync`, `main-ff-heal`, `main-guard-validate`, `pool-selftest` (timeouts, 14 hits) | Hundreds of git processes (world-sync alone 300+, 60 s of pure git) take 3 to 9 times longer when validate runs beside many agents; the 600 s per-check budget killed healthy checks. The first two got 1200 s on 11-22, the other three never did and were red on 11-22. | `SLOW_CHECK_S` now lists `main-ff-heal`, `main-guard-validate` and `pool` at 1200 s (`tools/cli.mjs`). |
| `validate-worktrees.ps1` (3 timeouts at 601 s, 1 missing-path error) | With 600+ registered worktrees and a cold status cache the scan ran one `git status` per merged worktree (one run took 213 s, three passed 600 s). The missing-path error is a worktree pruned mid-scan by another agent, and stays an error (selftest pins it). | A 240 s budget (`LF_VALIDATE_WORKTREES_GIT_BUDGET_S`) for the per-worktree `git status`; past it the rest are counted in one INFO line and read on a later run. The warning they would give is advice only. Selftest red then green. |
| `main-ff-heal`, `main-guard-validate`, `world-sync` (resource errors) | Windows could not start git under memory pressure: `error launching git: The paging file is too small`, `Insufficient system resources`, exit 0xC0000142. `git-retry` retried only silent exit-1 failures. | `git-retry.mjs` re-runs a launch failure too (longer backoff); `world-sync` goes through it. `git-retry-selftest` case 7: red (`ran 1 times and ended exit 1`) then green. |
| `validate-worktrees.ps1` "registered at missing path" (11-30 follow-up: 3 more hits, 11-26 `stash-prospect-4546`, 11-27 `slice-4695`, 11-30 `guard-bisect-infra`) | Not a mid-scan race the registry re-read could catch: `wtPrune` deletes the folder, then `forget()` waits up to 600 s for the wt lock before it drops the entry. For that whole window the registry lists a path that is gone, and `Test-StillRegistered` says yes. | `wtPrune` marks the entry `status: "removing"` with its pid under the lock before the delete (and restores it when the remove fails); validate-worktrees skips a `removing` entry while that pid lives, so a prune that died is still an error. `pruneCandidates` and a second `wt prune` leave a live prune alone. Selftest red (`ERROR worktree 'gone' registered at missing path`) without the skip, green with it. The two 601 s timeouts (11-24) predate the git budget above; none since. |
| `main-write-guard-selftest`, `help-guard-selftest`, `town-map-selftest` | Wall-clock caps: hook max 20 s (a frozen box took 41 s), `--help` under 15 s, `town map --force` with a 60 s timeout. | The median is the claim for the hook; real hangs end at a 180 s spawn timeout; `--help` is judged by its output, not its time; `town map` gets a 300 s timeout. |

Not touched, one hit each: `asset-materials-selftest` (Blender run, 3.5 s; outside the repo's control), `git-retry`,
`host-restart-backup`, `heal-hotspots`, `merge-drivers` early flakes from 11-19 (covered by the retry and budget work,
no logs left).

### `reputation/contract-tracker` (11-24, one flake)

Surviving log: every client-side assertion false (`the received line is held`, then each time word `expected 1, got 0`).
`RunClient` handed `Receive` and `ClientTimeWord` the tick `0`. When a workspace exists, `Receive` builds the tag and its
first `Tick()` reads `System.GetTickCount()`; a line received at tick 0 is then as old as the process, expires and is
cleared before the next assertion. A dedicated test server normally has no workspace, so the test passes until the
layout parts load, which is the load-dependent part. The game is right (a real client passes its real tick). Fix:
the test counts from the real tick (`t0`), in `LF_Test_ContractTracker` and the same pattern in
`LF_Test_ContractTrackerResend`. 5 runs in a row green, `--no-cache`. A workspace cannot be forced on the dedicated
test server, so there is no red run for this one.

### `investigation/locker-fill` fails alone (#5166, order dependence)

`test --only LF_Test_EvidenceLockerFill` failed `- the cool-down is spent` on unmodified main; the full suite passed.
Cause: `LF_GameModeRoleplay` installs the real convoy subscriber (`LF_EvidenceConvoy.Install()`). Run alone, it hears
every `LF_OnEvidenceConvoyDue` the test raises; `RearmNow` re-checks the still-full locker, the subscriber's
`Start` is refused in the minimal LOGIC world (no route), it calls `ScheduleRearm`, and `IsRearmPending()` is true when
the test asserts it is false. In the full suite an earlier test (`LF_Test_EvidenceConvoy` reset, or a world-end reset)
had already dropped that subscriber, so the test only passed by what another test left behind. The game is right. Fix:
the test calls `LF_EvidenceConvoy.ResetStatics()` (its own feature's reset, never `ResetAll`) before subscribing its
listener, so only the listener hears the order. Red then green: unfixed `--only` failed (`locker-fill`), fixed `--only`
x3 green with `--no-cache`. The other Evidence tests (`Convoy`, `LockerPersist`, `BagHeld`, `Casing`, `BreachEvidence`,
`PlacesEvidenceLocker`) each pass alone.

### `booking-desk-proof` 1f0 frame gap (RC dry run 5, 11-27, one flake)

Flake-log line (a proof, not a main-guard step, so written here by hand):

```
2026-11-27T15:11:28Z 12cb371c booking-desk-proof: 1f0 longest gap 3616 ms failed once, passed on rerun at 533 ms (D:\LF\worktrees\Life-Framework-ws-rc-dryrun-5\tmp\logs\booking-desk-proof-20261127-161128.log)
```

Surviving log: the transcript above; the client console of that session is gone. Step 1f0 reset `framegap` before
the aim sweep, so the window held the sweep, a `capture ui` screenshot (`booking_desk_1_answer_in_view`), the
confirm and the settle. The box had 0.5 GB of VRAM free.

The pay path itself does no heavy client step: `PayNow` and `LF_ChargePayment.Settle` run on the server; the client
gets the cash stack's removal (one `FindItemsByPrefab` walk for the HUD recount since #4892), the uncuff and the
closed offer. No save, no UI rebuild, no `GetDepositItemCountByResource`.

A screenshot does stall a client past 1 s on a loaded box: in a `drive-gate-ahead` session the same day, 4 of 12
logged `client frame gap` lines sat on a `Screenshot successfully saved` line; in this fix's own session 1 of 6 did
(1092 ms, `booking_desk_2_offer_time_only`). None was in a pay window.

Fix (`agent-box/proofs/booking-desk-proof.mjs`): `framegap` is reset just before the confirm key, so 1f0 measures the
pay alone; the sweep and shot gap is still printed beside it. The 1 s threshold stays (#4824 was 15-30 s). Three runs
on one session, two clients, with three other agents' sessions on the box and 0.1 GB of VRAM free (no quiet box was
available):

| Run | Sweep and shot | Pay (1f0) | Result |
|---|---|---|---|
| 1 | 480 ms | 467 ms | PASS, 24 steps |
| 2 | 616 ms | 580 ms | PASS, 24 steps |
| 3 | 656 ms | 677 ms | PASS, 24 steps |

### `police/prison-break`, `prison-break-event`, `prison-escape` fail alone (#5308, 11-29, order dependence)

Since #5340 (the prison break event shell) the break's escape phase picks an extraction point
(`LF_PrisonBreakExtract.PickPoint`). With none placed it logs "no extraction point is placed" and finishes the break at
once, which closes the escape window. `LF_Test_PrisonBreak` and `LF_Test_PrisonEscape` force the jail door and expect the
window open; `LF_Test_PrisonBreakEvent` walks prep to escape to extraction. DebugWorld places no point, so all three
passed in the full suite only when a test that ran before them had left one placed, and failed on their own, which is
the first boot of `wt e2e` (`prison-break` there). `LF_Test_PrisonBreakEvent` also called `LF_Jail.Imprison` without
setting a cell: `Imprison` refuses with no cell placed, so it passed only after another test had called
`LF_Jail.SetCellOrigin`. Before the fix, `--only` of the six prison-break classes gave 3 failed (`prison-break`,
`prison-break-event`, `prison-escape`: "expected 80, got 0", "prep -> escape (expected 2, got 0)", "expected 380, got 80").

Fix: `LF_TestPrisonBreakFixture` (`Point` places one extraction point and registers it, `Cell` sets the jail cell,
`Release` ends a break still running, deletes the point, drops its place and points the jail back at the world's placed
cell). The three tests take it at the start and release it at the end; `LF_Test_PrisonBreakEvent` is `WORLD` now, since
it spawns. The D3 rules and `LF_StaticReset.ResetAll` are untouched. After the fix each of the six prison-break classes
passes with `--only` (`--no-cache`).

### pre-move e2e `e2e/shutdown-save-loaded` (11-30 follow-up, 6 hits 11-24..30)

Pass 2 reported "the shutdown-only marker account came back" as false, although pass 1 logged `save completed
(SHUTDOWN)` after the marker. A save point's `meta-info.json` stamps `m_iSavedAtUnix` in whole seconds, and
`-loadSessionSave` picks the latest save by that stamp. `LF_HostStop` polls the stop file every 2 s, so the SHUTDOWN
save lands about 1 s or about 3 s after SUMMARY. Across the 96 e2e runs the guard kept (11-27..30), the ~3 s group
passed 82 of 82. Of the ~1 s group, the 11 runs whose SHUTDOWN save fell in the manual save's second failed 3 times;
the 3 a second apart never failed. On a tie the reload sometimes took the MANUAL save, which has no marker. **Fix:**
`test-e2e.ps1` waits `$HostStopAfterGapMs` (1100 ms) after the `-HostStopAfter` marker line before it writes the stop
file. The marker prints after the manual save, so the SHUTDOWN save's second is always later.
`e2e-shutdown-selftest` pins the gap (red at 0 ms). A `wt e2e` after the fix: marker leg stop "after 2 s", saves
stamped 1796077067 (MANUAL) and 1796077070 (SHUTDOWN), marker loaded, green.

### Validate selftests that failed once, 11-27..11-30 (#5211)

Five main-guard entries, each read from the failing run's own log (the linked probe log is the passing recheck).

| Selftest (hit) | What the failing log says | Cause | State |
|---|---|---|---|
| `validate-worktrees-selftest` (11-29 19:42) | `FAIL ... (77.8 s; plus 368 s this process was frozen)`, then `the live check passes on both runs (exit null, 0)` and the cache-count checks | The whole box stalled for 368 s. The selftest ran its two PowerShell scans with `spawnSync(..., { timeout: 120000 })`, a wall-clock timer: on wake the first scan was already past 120 s, was killed (exit null) and every assertion that reads its output or its cache failed. | **Fixed.** `tools/lib/spawn-budget.mjs` runs the scan async under the validate runner's own freeze-aware watchdog (`check-budget.mjs`): a late tick is a stall and is subtracted; a real hang is still killed with its tree at 120 s of its own time. `check-budget-selftest`: a 20 s clock leap is not the child's time (green), a hanging child is killed (124). Red: the same leap with freeze detection off gives `status 124 timedOut true own 20414 frozen 0`. |
| `main-write-guard-selftest` (11-30 17:22, also 11-18, 11-23) | `a hook call stays fast (median 1538 ms, max 2225 ms)`; the recheck ran at 362 ms | An absolute wall-clock limit (median < 1500 ms) on a node start. The 11-23 fix made it a median and still left a number that is a statement about the box. | **Fixed.** The hook median is also compared with a bare `node -e 0` started beside it (4x plus 300 ms); idle it is 134 ms against 100 ms. Reproduced with 96 CPU hogs (6 per core): unfixed `FAIL ... median 1959 ms, max 6232 ms`; fixed green (average 1764 ms, bare node slowed alike). |
| `world-sync-selftest` (11-27 16:33) | `FAIL section '6 failure after the working tree moved' exited 1`, with **no** output from that section | The section process ended with exit 1, no stdout, no stderr, no signal: not an assertion (those print `FAIL ...`) and not a throw (that prints a stack). | **Unresolved**, see below. |
| `test-cache-selftest` (11-29 17:30) | `printed nothing and ended with exit code 1` after 0.7 s | Same shape. | **Unresolved**, see below. |
| `town-map-selftest` (11-28 11:29) | `printed nothing and ended with exit code 1` after 9.7 s | Same shape. | **Unresolved**, see below. |

**The three silent exit-1 runs.** In each, a node child of the validate runner (the world-sync one is a section child of
the selftest) ended with exit 1 and wrote nothing, so there is no assertion to read. Ruled out: (1) an assertion or throw
(both print before the exit); (2) lost stdout at `process.exit(1)` after `console.log` (200 child processes beside 24
more, pipes read by an async parent, 0 empty outputs; Node already makes Windows stdio pipes blocking); (3) shared state:
all three use `scratchDir`, hermetic or private temp repos and no fixed paths; (4) a clock or second boundary, none in
the code; (5) a kill by our own tools (`tool-orphans` needs a parent gone and 6 h of age; the validate watchdog prints
`TIMEOUT` and exits 124); (6) a race between two copies: 16 copies of `test-cache` and `town-map` at once, three rounds,
beside 96 CPU hogs, gave 48 of 48 green runs and no empty output. What is left is the process being ended from outside
(an exit code of 1 is what `TerminateProcess` / `taskkill /F` leave) or by the box running out of commit memory; it
fits the paging-file errors the 11-22 entries had, but nothing in the logs proves it. **Evidence added instead of a
guess:** the validate runner now records the free RAM as each check ends, and the silent-failure line prints it
(`printed nothing and ended with exit code 1, 812 MB RAM free when it ended`; `selftest-git-selftest` pins it). The next
silent exit shows whether memory was short. No retry was added: a retry would hide the cause.

**The fourth one: `merge-drivers-selftest`, 12-02 (CI run 46976926900, attempt 1).** `FAIL section 'a scratch git init that
always fails says so' exited 1`, nothing before or after it, the check at 28.9 s against 11.9 s on the rerun (a loaded
runner). Same shape, and the section is deterministic: its assertions print their text with the merge's stderr, so an
assertion failure could not be silent. Ruled out again: 24 runs of the whole selftest, 4 at once beside 16 CPU hogs on a
16-core box (about 46 s each), all green; 40 runs of that one section at 8 in parallel, all green. Not reproducible
locally. What the evidence allows: the section process died from outside (exit 1, no signal, no hook), as in the three
above; the common factor in all four is a Windows runner running hundreds of short processes at once, where pids are
reused fast and an unguarded `taskkill /PID` of a recorded pid (several selftests and `killTreeSync` callers keep one)
kills whatever holds the number now. Unproven.

**What changed (no longer silent, no longer fatal).** `tools/lib/selftest-sections.mjs`:
- a section child installs an exit hook: any non-zero end writes (synchronously, to stderr) its exit code, the failures
  it counted, the time it ran, the stack of a `process.exit()` call, and any uncaught throw or rejection. A section that
  fails on its own is therefore never empty;
- a section that ends non-zero with no output at all, so its hook never ran, is a kill from outside. The parent logs
  `SILENT-SECTION section '<name>' printed nothing and ended with exit 1 after <n> ms, <n> MB RAM free; ...` on stderr
  and runs that section once more (a section builds its own scratch folder and shares nothing). Two silent ends in a row
  fail the run with that line. A section that wrote anything is a real result and is never re-run.
`selftest-sections-selftest`: red (retry off: `a section ended silently once passes on its re-run`) then green.
`merge-drivers-selftest`'s dead-init section now prints `describeRun` (exit, signal, stdout, stderr) on either failure and
asserts the `merge --abort` after it. The next `SILENT-SECTION` line in a CI log names the section and the free RAM; if one
ever repeats, look for a `taskkill` by a stale pid in the checks that ran beside it.

## Pipeline

- `tools/main-guard.mjs` copies the raw transcripts a failing run names (`log=...`) to `tmp/logs/flakes/` (newest 80 kept)
  and the flake-log line now ends with the failing lines. Validate flakes now point at the failing run, not the passing
  probe (the old line named the probe, so none of the validate entries above had a failure to read). Selftest: red then
  green (`main-guard-selftest`).
- `tools/test/test-e2e.ps1`: a crash now prints the last test started before the engine died and the two before it.

## Not fixed (no evidence, no recurrence)

- **Pack-leg engine crash** (`Access violation ... at 0x0`, same module offset `6db3` on 11-24 01:14 and 08:12). Pure engine
  fault with no script line; the profile folder was overwritten. Seen twice, not since. The next one names the test that
  was running.
- **`spawn/point-floor`** (5 hits, 11-21 to 11-22, the days after it landed). The world sweep judges every house, bed, jail
  and spawn point, so a prop an earlier test leaves near one fails it; it failed together with `entity-collision` and
  `lost-and-found` in the same runs, and the leftover work since then (BaseWorldClear, Armory, CargoBedPersist, Siren,
  `suite/no-leftover-fixtures`) removes that class. Its failure text already names the row. No recurrence since 11-22.
- **`farming/plant-world-reset`, `housing/furniture`**: two and one hits on 11-19, nothing since, no logs.

## Runs

| What | Result |
|---|---|
| `wt-lock-contention-selftest` x5, plus 4 parallel | green |
| `validate-worktrees-selftest`, `git-retry-selftest`, `main-guard-selftest` | red without the fix, green with it |
| `help-guard`, `main-write-guard`, `town-map`, `world-sync`, `main-ff-heal` selftests | green (5 in parallel) |
| `LF_Test_ContractTracker,LF_Test_ContractTrackerResend` `--no-cache` x5 | 5 of 5 green |
| the 9 flaky in-game tests together, `--no-cache` | green (10 passed) |
| `tools\cli validate` | ok, 0 failures |
| `tools\cli test --no-build --tier all --no-cache` | green, 1563 passed, 0 failed (both legs) |
