// Proves the duty section of `tools\cli economy` (#4423, slice of #4170; docs/roadmap/next-release-0.3.0.md "The economy
// table", police D6): each outcome bonus with its hourly cap, the duty-with-bonus line per police and medic rank, and every
// pack law-book fine as minutes of entry civilian work ($8 a minute). A police rank whose shift plus full bonus passes the
// $520/h mid-tier floor is flagged; a rank at or under it is not. A fixture law book and bonus table give exact minutes.
// inputs: tools/lib/economy-duty.mjs, tools/lib/economy-lumber.mjs, addons/LF_Everon1989/Configs/Crime/LF_CrimeCatalog_Everon1989.conf,
//         addons/LifeFramework/Scripts/Game/Feature/Police/LF_DutyBonus.c, tools/commands/economy.mjs
// red-proof: written first against an empty section (a stub that returns no lines, fines or flags); it printed
// 11 FAIL lines, among them "FAIL $75 at $480/h is 9.4 minutes (got 0)", "FAIL only the lieutenant flag (got none)" and
// "FAIL the shipped bonus table reads $15 ... (got [])"; the real section prints "economy-duty-selftest: OK".
// #5735 (transport, take-down, tow rows and the $350 to $450 police band): added against the 0.4.0 section, which printed
// the three new kinds as "?" and had no band line; 9 FAIL lines, among them "FAIL a $110 cap lifts patrol to $460: over the
// band, flagged ..." and "FAIL a $340 shift is under the $350 band floor and flagged"; the band section turns them green.
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";
import { dutySection, minutesOf, readBonusTable, readLawBook, FINE_RATE_PER_HOUR } from "../lib/economy-duty.mjs";

const root = join(dirname(fileURLToPath(import.meta.url)), "..", "..");
const fails = [];
const expect = (ok, msg) => { if (!ok) fails.push(`FAIL ${msg}`); };

// 1. The fixture: $75 at $480/h is 9.4 minutes; $600 is 75 minutes; a $0 row is not a fine.
expect(FINE_RATE_PER_HOUR === 480, "entry civilian work is $480/h ($8 a minute, the scale of #4208)");
expect(minutesOf(75, 480) === 9.4, `$75 at $480/h is 9.4 minutes (got ${minutesOf(75, 480)})`);

const bonuses = [
  { kind: "CALL_RESOLVED", role: "police", amount: 15 },
  { kind: "BOOKING", role: "police", amount: 10 },
  { kind: "STOLEN_CAR", role: "police", amount: 20 },
  { kind: "REVIVE", role: "medic", amount: 10 },
  { kind: "PATIENT_DELIVERED", role: "medic", amount: 15 },
];
const lawBook = [
  { id: "#LF-Ticket_OffenceSpeedingMinor", fine: 75 },
  { id: "#LF-Ticket_OffenceHitAndRun", fine: 600 },
  { id: "#LF-Ticket_OffenceNoFine", fine: 0 },
];
const duty = {
  police: { ranks: [{ id: "patrol", perHour: 350 }, { id: "lieutenant", perHour: 500 }] },
  medic: { ranks: [{ id: "orderly", perHour: 480 }] },
};
const s = dutySection({ duty, bonuses, lawBook });
const lines = (s.lines ?? []).join("\n");

expect(s.fines?.length === 2, `a $0 row is not a fine: two fines (got ${s.fines?.length})`);
expect(s.fines?.[0]?.minutes === 9.4 && s.fines?.[1]?.minutes === 75, `fine minutes are 9.4 and 75 (got ${s.fines?.map((f) => f.minutes).join(", ")})`);
expect(lines.includes("SpeedingMinor $75 = 9.4 min") && lines.includes("HitAndRun $600 = 75 min"), "the duty section prints each fine as minutes");

// 2. The bonus rows and the flag: lieutenant $500 + $25 = $525 passes $520; patrol $350 + $100 = $450 and orderly $480 + $40 = $520 do not.
expect(s.bonuses?.length === 5 && s.bonuses.find((b) => b.kind === "CALL_RESOLVED")?.amount === 15, "five outcome bonuses, call resolved $15");
expect(lines.includes("call resolved $15"), "the duty section prints the call-resolved bonus");
const flagged = (s.flags ?? []).filter((f) => f.kind === "duty-bonus").map((f) => f.id);
expect(flagged.length === 1 && flagged[0] === "duty-bonus:police:lieutenant", `only the lieutenant flag (got ${flagged.join(", ") || "none"})`);
expect(lines.includes("police lieutenant $500/h shift, bonus cap $25, most $525/h"), "the lieutenant duty line prints with its full bonus");
expect(lines.includes("OVER THE $520 MID-TIER FLOOR"), "the lieutenant line says it is over the mid-tier floor");
expect(!lines.includes("police patrol $350/h shift, bonus cap $100, most $450/h  OVER"), "the patrol line is not flagged");

// 2b. The 0.5.0 police rows (#5735): transport $25 (DT-7), turf take-down $100 (TU-5), tow $50 (RF-4) read as police rows.
const police5 = [
  { kind: "PRISON_TRANSFER", role: "police", amount: 25 },
  { kind: "TURF_TAKEDOWN", role: "police", amount: 100 },
  { kind: "POLICE_TOW", role: "police", amount: 50 },
];
const s5 = dutySection({ duty, bonuses: [...bonuses, ...police5], lawBook });
const lines5 = s5.lines.join("\n");
expect(lines5.includes("POLICE transport: prisoner driven to the gate $25") && lines5.includes("POLICE turf take-down: gang flag taken down $100") && lines5.includes("POLICE tow: car dropped at the impound lot $50"), "the section prints the transport $25, take-down $100 and tow $50 rows by name");
expect(!lines5.includes("? "), "no bonus row prints with an unknown role");
expect(lines5.includes("police bonus kinds, each once: $220"), `the police kinds once sum to $220 (call $15, booking $10, stolen car $20, transport $25, take-down $100, tow $50; got ${lines5.split("\n").find((l) => l.includes("bonus kinds"))})`);

// 2c. The $350 to $450 police band: the patrol hour with its full cap ($350 + $100 = $450) is in the band; a bonus that lifts
// it above $450 (a $110 cap) is flagged over the band while staying under the $520 ceiling; a shift under $350 is flagged too.
const band = (d, caps) => dutySection({ duty: d, bonuses: police5, lawBook, caps });
const inBand = band({ police: { ranks: [{ id: "patrol", perHour: 350 }] } }, { police: { patrol: 100 } });
expect(inBand.ranks[0].inBand === true && !inBand.flags.some((f) => f.kind === "duty-band"), "patrol $350 + $100 cap = $450 is in the police band");
expect(inBand.lines.join("\n").includes("police band patrol: $450/h with its full bonus, IN THE $350 TO $450 BAND"), "the in-band line prints");
const lifted = band({ police: { ranks: [{ id: "patrol", perHour: 350 }] } }, { police: { patrol: 110 } });
expect(lifted.flags.some((f) => f.id === "duty-band:police:patrol") && !lifted.flags.some((f) => f.id === "duty-bonus:police:patrol"), "a $110 cap lifts patrol to $460: over the band, flagged, still under the $520 ceiling");
expect(lifted.lines.join("\n").includes("ABOVE THE $450 BAND"), "the lifted line says it is above the band");
const under = band({ police: { ranks: [{ id: "patrol", perHour: 340 }] } }, { police: { patrol: 100 } });
expect(under.flags.some((f) => f.id === "duty-band:police:patrol"), "a $340 shift is under the $350 band floor and flagged");
// The shipped ladder: every shift in the band and every rank's full-cap hour at most $450 (#5735 follow-up, D17), so no duty-band flag.
const shipped = dutySection({ duty: { police: { ranks: [{ id: "patrol", perHour: 350 }, { id: "senior", perHour: 375 }, { id: "senior_patrol", perHour: 400 }, { id: "sergeant", perHour: 410 }, { id: "lieutenant", perHour: 425 }] } }, bonuses: police5 });
expect(shipped.ranks.every((r) => r.shift >= 350 && r.shift <= 450) && shipped.ranks.every((r) => !r.over), "the shipped police shifts sit in $350 to $450 and no full-bonus hour passes $520");
expect(shipped.flags.length === 0 && shipped.ranks.every((r) => r.most <= 450 && r.cap >= 25), `every shipped police full-cap hour is at most $450 with a bonus of at least $25 (got ${shipped.ranks.map((r) => r.shift + "+" + r.cap).join(", ")}; flags ${shipped.flags.map((f) => f.id).join(",") || "none"})`);

// 3. The real configs read: the shipped bonus amounts and the pack law book (every fine a positive minute count).
const real = readBonusTable(root);
expect(real.some((b) => b.kind === "CALL_RESOLVED" && b.amount === 15) && real.some((b) => b.kind === "PATIENT_DELIVERED" && b.amount === 15), `the shipped bonus table reads $15 for call resolved and patient delivered (got ${JSON.stringify(real)})`);
expect(real.find((b) => b.kind === "PRISON_TRANSFER")?.amount === 25 && real.find((b) => b.kind === "TURF_TAKEDOWN")?.amount === 100 && real.find((b) => b.kind === "POLICE_TOW")?.amount === 50, "the shipped bonus table reads transport $25, take-down $100 and tow $50");
expect(real.filter((b) => b.role === "police").every((b) => b.amount <= 100) && !real.some((b) => b.role === "?"), "every shipped police bonus fits the cadet cap ($100) and has a role");
const law = readLawBook(root);
expect(law.length > 20 && law.every((f) => f.fine > 0 && minutesOf(f.fine, FINE_RATE_PER_HOUR) > 0), `the pack law book reads every fine as minutes (got ${law.length} rows)`);

if (fails.length) {
  for (const f of fails) console.error(f);
  process.exit(1);
}
console.log("economy-duty-selftest: OK");
