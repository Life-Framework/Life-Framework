# UI sweep 2026-12-02: every player screen, read, linted and photographed

**Why:** chapter C14 (#6026) polishes every screen a player sees. Each family card (#6293 to #6306) needs a before picture, and the 2026-11-27 sweep (`ui-sweep-2026-11-27.md`) listed four screens it did not reach in one session. This sweep reaches them and maps every screen to OK or the card that owns it.

**How:** one full-profile island session on lf-testbox (`session up --mission island --profile full`), `main` at `6065dbdd`, three proofs on it:

```
node agent-box/session.mjs ui-sweep rich          # checkpoint 10 character: F2 (four tabs), F3 guide pages 1 to 9, credits, level cards, every site
node agent-box/session.mjs ui-sweep starter       # the first-hour sites (clerk, licence desk, ATM, general store, supermarket, labour, car lot)
node agent-box/session.mjs ui-sweep-p2 main       # handbook, charge sheet, map key and search, org ledger, war board, payphone, F2 My file and Gang, car lot lines, fence, labour menu
```

Every screen is opened the way a player opens it, its text read with `ui text`, linted (raw keys, `%1`, ids, camelCase, UK spelling, ellipsis cuts, money with no `$`) and photographed. `ui-sweep rich` now exits non-zero when F2 My file, the labour counter, the fence or the licence desk is not reached. Data: `tmp/ui-sweep/*.json` of the run (not committed). Three pictures from this run are in `website/public/docs-images/6292/`.

**Result:** 55 screens and sites in the rich run, 21 in part 2, 21 in the starter run. Lint: no problem in any screen; the one hit (guide page 8, "within 15 ...") was a distance read as money, and the lint now skips numbers that carry a unit. One real problem, found in a picture and not by the lint: #6367.

## The four screens the last sweep did not reach

| Screen | Result | How it was reached |
|---|---|---|
| F2 "My file" | Reached, one problem | `PlayerMenuFileButton` on the Person page (`playermenu open file` opens nothing; the 11-27 harness never clicked it). "No open tickets.", "No bookings on your record.", "No license has been seized." read in full; the Bookings cell prints "Time served at the Correction" cut mid-word: **#6367** |
| Labour counter | OK | the F key reads "Change to Double yield (Miner), $500" (`LF_PerkPickAction`, one line per perk at Mining 10); rows are F-key lines, not a sheet |
| Fence | OK | the entity is `Fit_saint_philippe_fence_fence_yard_fence` (the old name `FenceNpc` was never an island entity, which is why it was "not reached"); the list is titled "Under the counter": Lockpick $250, Police scanner $900, Keycard and the rest, 18 rows, all with `$` and an Order button |
| Licence desk | OK | stand spots offer the desk's rows; a character who holds the driver's license sees no driving row by design (`LF_LicenceDesk.DrivingRowShown`); the fresh-character row is the `ui-sweep-p2 mode=fresh` run from 11-27 |

The proof falls back to the F-key menu (`aim`, camera pitched down at the prop) when the plain stand spots offer only doors. That fallback fired for the licence desk in the full run.

## Every screen

| Screen family | Screens read | Result | Card |
|---|---|---|---|
| Shop sheets | supermarket, general store and its miners' till, hardware and miners' till, gun counter, clothing (76 rows), pharmacy, butcher, bakery, seed and feed, fuel, newsagent, farm supply, garage, cafe, mine supply, furniture counter, fence | OK: names read as words, money in one format, list shows eight rows at a time (it showed two on 11-27) | #6293 |
| F2 player menu | Person, Progress, What to do next, Gang (needs an organization), My file | Person, Progress, Next, Gang OK; My file one cut label | #6367 (depends on #6294) |
| F3 welcome guide, quest list | pages 1 to 9 | OK; the 11-27 sweep read pages 1 to 5, the proof now reads all nine | #6295 |
| Map | legend, search "bank", search with no result | OK ("Bank, Saint-Philippe", "No place you know of by that name") | #6296 |
| HUD | cash and bank corner, "Next:" line, level cards (Mining 2, 3, 6, Lumber 2, Delivery 4) | OK, one-line cards | #6297 |
| Dialogue | town clerk | OK as a F-key talk row; the dialogue screen itself is not read by `ui text` | #6298 |
| ATM and bank | ATM quick action, bank teller | No UI text to read (the ATM face is a world-space screen); fixed on 11-27 (#5088), picture belongs to the card | #6299 |
| Toasts | payphone, licence row | Read by eye only; the sweep has no toast reader | #6300 |
| Car lot, truck yard | car lot F-key lines (Buy, Cut an extra key), truck yard sheet | OK; truck yard sheet is "Truck yard - price list" | #6301 |
| Boards and signs | fish and wholesale price boards, impound sign, wanted board, export board, org registry, war board ("No notice of war is posted. The commune is quiet.") | OK; wholesale clerk and market board sell rows are greyed with nothing to sell | #6302 |
| Character creation, barber, death | not driven | Not reached: no harness verb opens them in a sweep | #6303 |
| Paper sheets | charge sheet (fixture and over the rank's cap), org ledger, duty desks | OK; the quiz, flight test, licence seizure, give cash, ID and rota sheets are not opened by this sweep | #6304 |
| Chat, inventory, split dialog | `ui-sweep rich chat` sends chat lines, presses the chat key, opens the inventory | Driven; OK at 1280x720 and 1920x1080 after #6608, #6618, #6619 and #6622. First pass found the chat panel never drawing after the chat key, the HUD cash box and "Next:" label over the inventory, and a split dialog that overflowed; all three are fixed. Checked: chat lines on three channels, a long line that wraps to three rows, a burst of nine, the inventory with a six-stack, `invstore split` (Keep 3 / Split off 3, Esc and Enter hints). The lint reads no chat widgets, so the pictures are the proof. One leftover nitpick: the first chat row sits over the small "LIFE FRAMEWORK" version label at the top left | #6305 |
| Pause handbook, credits | handbook list and page 1, credits page 1 of 26 | OK | #6306 |

## Problems

| # | Problem | State |
|---|---|---|
| 1 | F2 My file: "Time served at the Correction" cut mid-word beside `none` | open: **#6367** |
| 2 | The sweep's lint cannot see a clipped label (this one and the 11-27 ATM face were found in pictures) | open, no card: any list or cell that can overflow needs a picture, not just text |
| 3 | `FenceNpc` entity name, `playermenu open file`, `town_board` (opened the clothing store) and the first-person screen sites that offer only doors: proof bugs | fixed here (`ui-sweep.mjs`) |

Not a problem: the harness `starter` phase reuses the session's account, so its guide page 1 already reads "Your arrival errands are done"; a truly fresh character is `ui-sweep-p2 mode=fresh`.

## Pictures

![F2 My file: the Bookings cell label is cut](/docs-images/6292/f2-my-file.png)
![Gun counter: eight rows, price chips, Order column](/docs-images/6292/shop-gun-counter.png)
![Labour counter: one F-key row per perk](/docs-images/6292/labour-counter-menu.png)
![Fence list: "Under the counter"](/docs-images/6292/fence-shop.png)
