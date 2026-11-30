// The bank vault as its own crime line of `tools\cli economy` (#5336; docs/roadmap/next-release-0.3.0.md robbery rung 5).
// The bank is the top crime rung: two police on duty, a crew of 3 to 4, a drill or a charge, one job per 3 h under the
// big-job lock. The vault-room door (LF_BankVault_RoomDoor, safe type bank_room) fills its one placed money bag with the
// row's m_iCashPerBag (LF_Bank.FillVaultBag), so the haul is one bag's cash; a bag count above 1 adds bag records that
// pay nothing and is flagged.
//
// The cooldown is not the rate here, unlike the crew till: the big-job lock frees as soon as the job ends, and a crew
// fills the 3 h with the cash van, the pharmacy and the tills (the plan's "crew evening"). The line prices the hour the
// bank job takes (gear, the 12 min clock, the getaway, the wash) for the largest crew, so the share is the smallest one:
//   gross per head = haul / BANK_CREW_MAX / BANK_JOB_HOURS
// and economy-crime.mjs takes the wash, the lost runs and the inputs off it like every other crime line. Each officer the
// job needs on duty adds to the lost-run share.
//
// The vault's own refill must hold the heist's cooldown: the heist lock guards only the staff door (LF_HeistRun.DoorRow),
// so a vault that refills sooner could be emptied again behind an open staff door. That is flagged
// `crime-bank-gates:cooldown`. The police minimum stays on the staff door alone: the vault re-checks its own minimum
// when the drill starts and when it finishes (LF_Bank), so a vault minimum would let an officer cancel a running heist
// by clocking off.
//
// The crew size is enforced (#5504): the heist row's m_iMinCrew counts the starter's organization at the start of the
// job (LF_HeistRun.ArmCrewRefusal at the staff door, VaultCrewRefusal at a vault started with no run). A row under
// BANK_CREW_MIN is flagged `crime-bank-gates:crew`: a pair or a lone robber would take the whole bag the line splits by 4.
//
// Read: the bank_room row as the game layers it (core LF_SafeTypes.conf, then LF_SafeTypes_Everon1989.conf, over the row
// defaults) and the bank heist row (LF_HeistBank_Everon1989.conf).
// Assumed: the crew size (plan rung 5), the job hour, the base lost-run share and the inputs below.
import { existsSync, readFileSync } from "node:fs";
import { join } from "node:path";

export const CORE_SAFE_TYPES_CONF = "addons/LifeFramework/Configs/Crime/LF_SafeTypes.conf";
export const SAFE_TYPES_CONF = "addons/LF_Everon1989/Configs/Crime/LF_SafeTypes_Everon1989.conf";
/** LF_SafeTypeRow's attribute defaults (LF_SafeType.c): what a row that leaves a field unset gives. */
const ROW_DEFAULTS = { bagCount: 1, cashPerBag: 500, cooldownSeconds: 60, minPolice: 0 };
export const HEIST_BANK_CONF = "addons/LF_Everon1989/Configs/Crime/LF_HeistBank_Everon1989.conf";
/** Robbery rung 5 (0.3.0 plan): a crew of 3 to 4. The line prices the share of the largest crew. */
export const BANK_CREW_MIN = 3;
export const BANK_CREW_MAX = 4;
/** One bank job from gearing up to the notes washed, in hours. */
export const BANK_JOB_HOURS = 1;
/** Jobs lost to the clock, an arrest or a jam with nobody on duty; each officer the job needs adds BANK_FAIL_PER_OFFICER. */
export const BANK_FAIL_BASE = 0.25;
export const BANK_FAIL_PER_OFFICER = 0.05;
/** Drill wear, masks, the getaway car and the lookout's radio, a head a job. */
export const BANK_COST = 250;

/** The fields of the row whose m_sId is `id` in a safe types conf text, or null when the row is missing. */
export function safeTypeRow(text, id) {
  const at = text.search(new RegExp(`m_sId\\s+"${id}"`));
  if (at < 0) return null;
  const start = text.lastIndexOf("{", at);
  const end = text.indexOf("}", at);
  const body = text.slice(start, end < 0 ? text.length : end);
  const num = (field) => {
    const m = body.match(new RegExp(`${field}\\s+(\\d+(?:\\.\\d+)?)`));
    return m ? Number(m[1]) : null;
  };
  return {
    bagCount: num("m_iBagCount"),
    cashPerBag: num("m_iCashPerBag"),
    cooldownSeconds: num("m_fCooldownSeconds"),
    minPolice: num("m_iMinPoliceOnDuty"),
  };
}

/**
 * The bank_room row as the game loads it (LF_SafeTypeConfig.ApplyLayers): the pack row's fields over the core row's,
 * over the LF_SafeTypeRow attribute defaults. Null when neither table has a bank_room row.
 */
export function layeredBankRow(coreText, packText) {
  const core = safeTypeRow(coreText, "bank_room");
  const pack = safeTypeRow(packText, "bank_room");
  if (!core && !pack) return null;
  const out = { ...ROW_DEFAULTS };
  for (const layer of [core, pack]) {
    if (!layer) continue;
    for (const [k, v] of Object.entries(layer)) if (v != null) out[k] = v;
  }
  return out;
}

/** The bank_room row as loaded and the pack's bank heist gates; each value null where the file or field is missing. */
export function readBankReadings(root) {
  const readText = (rel) => {
    const path = join(root, rel);
    return existsSync(path) ? readFileSync(path, "utf8") : "";
  };
  const row = layeredBankRow(readText(CORE_SAFE_TYPES_CONF), readText(SAFE_TYPES_CONF)) ?? {};
  const heist = readText(HEIST_BANK_CONF);
  const heistPolice = heist.match(/m_iMinPoliceOnDuty\s+(\d+)/);
  const heistCooldown = heist.match(/m_iCooldownSeconds\s+(\d+)/);
  const heistCrew = heist.match(/m_iMinCrew\s+(\d+)/);
  return {
    bankBagCount: row.bagCount ?? null,
    bankCashPerBag: row.cashPerBag ?? null,
    bankVaultCooldown: row.cooldownSeconds ?? null,
    bankVaultPolice: row.minPolice ?? null,
    bankHeistPolice: heistPolice ? Number(heistPolice[1]) : null,
    bankHeistCooldown: heistCooldown ? Number(heistCooldown[1]) : null,
    bankHeistCrew: heistCrew ? Number(heistCrew[1]) : null,
  };
}

/** The lost-run share of a bank job that needs `police` officers on duty. */
export function bankFailShare(police) {
  return Math.round((BANK_FAIL_BASE + BANK_FAIL_PER_OFFICER * (police ?? 0)) * 100) / 100;
}

/** Gross $/h of one member of a crew of `crew` before the wash: the one bag's haul split, over the job hour. */
export function bankGross({ cashPerBag, crew = BANK_CREW_MAX }) {
  return Math.round(cashPerBag / crew / BANK_JOB_HOURS);
}

/** The { gross, failShare, cost } input of the bank line for `crew`, or null when the pack gives no bank haul. */
export function bankInput(readings, crew = BANK_CREW_MAX) {
  if (!(readings.bankCashPerBag > 0)) return null;
  return { gross: bankGross({ cashPerBag: readings.bankCashPerBag, crew }), failShare: bankFailShare(readings.bankHeistPolice), cost: BANK_COST };
}

/**
 * Flags for the vault row itself: bags that pay nothing, and a refill sooner than the heist's cooldown (the vault
 * emptied again behind an open staff door). Empty when the pack has no bank row.
 */
export function bankGateFlags(readings) {
  const flags = [];
  const r = readings;
  if (r.bankCashPerBag == null) return flags;
  if ((r.bankBagCount ?? 1) > 1) {
    flags.push({ kind: "crime-bank-bags", id: "crime-bank-bags", text: `bank_room spawns ${r.bankBagCount} bags but the vault room fills only its one placed bag; set m_iBagCount 1 and put the haul in m_iCashPerBag` });
  }
  const vaultCooldown = r.bankVaultCooldown ?? 60;
  if (r.bankHeistCooldown != null && vaultCooldown < r.bankHeistCooldown) {
    flags.push({ kind: "crime-bank-gates", id: "crime-bank-gates:cooldown", text: `bank_room refills after ${vaultCooldown} s, before the bank heist's ${r.bankHeistCooldown} s cooldown ends` });
  }
  if ((r.bankHeistCrew ?? 0) < BANK_CREW_MIN) {
    flags.push({ kind: "crime-bank-gates", id: "crime-bank-gates:crew", text: `the bank heist needs a crew of ${r.bankHeistCrew ?? 0} (m_iMinCrew) but the line prices a crew of ${BANK_CREW_MIN} to ${BANK_CREW_MAX}; a smaller crew takes ${Math.round(r.bankCashPerBag / Math.max(1, r.bankHeistCrew ?? 1))} a head` });
  }
  return flags;
}
