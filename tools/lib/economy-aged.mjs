// The aged goods of `tools\cli economy` (SC-12, #5726; D18 in docs/roadmap/next-release-0.5.0.md): aged moonshine, juice and
// timber as dollars an hour, with the wait counted. Each good is its plain loop's line with the aged price swapped in:
//   juice      the orchard line (apples -> juice) at the stall trader's aged bottle price over the plain bottle
//   timber     the hand-haul plank loop, premium plank sales at the timber yard's seasoned row and the rest at the
//              wholesale warehouse's seasoned curve base, each over its plain price
//   moonshine  the crime table's moonshine input with the buyer's aged price, after the wash cut and lost runs
// Every line prints three things: the steady $/h with barrels enough to hide the wait, the barrels that takes (units an
// hour x the cure / the batch), and the one-station $/h (a batch of the chain's output over its cure) so a placed barrel's real
// limit is visible. The rung is the line above the medic cap ($600, the high rung's floor): an aged line under it fails, and so
// does an aged price outside D18's "about 25% more" (1.15x to 1.40x). Pack-read: the three chain confs (cure, batch), the buyer
// prices and the trader and market rows named in the constants below.
import { existsSync, readFileSync } from "node:fs";
import { join } from "node:path";
import { BUYER_CONF, MOONSHINE_FAIL_SHARE, MOONSHINE_PREFAB, MOONSHINE_UNITS_PER_HOUR, MOONSHINE_COST, cleanPerHour } from "./economy-crime.mjs";
import { RUNGS } from "./economy-perks.mjs";

const PACK = "addons/LF_Everon1989";
export const CHAIN_CONFS = {
  moonshine: `${PACK}/Configs/Chains/LF_Chain_Moonshine_Everon1989.conf`,
  juice: `${PACK}/Configs/Chains/LF_Chain_Juice_Everon1989.conf`,
  timber: `${PACK}/Configs/Chains/LF_Chain_Timber_Everon1989.conf`,
};
export const TRADER_PREFAB = `${PACK}/Prefabs/Trader/LF_UniversalTrader_Everon1989.et`;
export const YARD_CONF = `${PACK}/Configs/Market/LF_BuyerDemand_Everon1989.conf`;
export const WHOLESALE_CONF = `${PACK}/Configs/Market/LF_Market_Everon1989.conf`;
export const GUIDS = {
  moonshineAged: "{5B8E2618D680654C}",
  juice: "{1DBD99E6347DE1AD}",
  juiceAged: "{5C2A7E94B1D03F68}",
  plank: "{45D1B36F99DD2FC3}",
  plankAged: "{8D93946F76010195}",
};

/** The line an aged good must clear: above the medic cap, which is the floor of the high rung. */
export const AGED_FLOOR = RUNGS.find((r) => r.id === "high").floor;
/** D18: "about 25% above unaged"; a price ratio outside this window is flagged. */
export const UPLIFT_WINDOW = { min: 1.15, max: 1.4 };
/**
 * What one placed station must add over selling plain, $/h of its cure (the island has one barrel or stack of each, so the
 * station alone must be worth a player's trip; the lead's 2026-12-01 decision, #5726 follow-up: about $100 an hour). An aging
 * station loads from the worker's inventory, the crates they carry and a vehicle backed up to it (LF_ChainLoad), so the batch is a
 * vehicle load: juice 40, moonshine 64 (a car trunk of bottles), planks 200 (25 eight-plank crates, a truck); D18's ~25% premium
 * then sets the figure. The one-player batches of #5891 (moonshine 24, planks 80) added $37 and $40 an hour.
 */
export const STATION_FLOOR = 90;

const money = (n) => `$${Number(n).toLocaleString("en-US")}`;
const blocks = (text, marker) => text.split(new RegExp(`${marker}\\b`)).slice(1);
const int = (re, text) => {
  const m = re.exec(text);
  return m ? Number(m[1]) : null;
};

/** One chain's cure seconds and batch size, read from its conf; null where the chain or a field is missing. */
export function readChainStep(text, chainId) {
  const at = text.indexOf(`m_sChainId "${chainId}"`);
  if (at < 0) return null;
  const rest = text.slice(at);
  const cure = int(/m_iCureSeconds\s+(\d+)/, rest);
  const batch = int(/LF_ProcessingOutput[\s\S]*?m_iOutputAmount\s+(\d+)/, rest);
  return cure > 0 && batch > 0 ? { cureSeconds: cure, batch } : null;
}

/** Every price the aged lines need, read from the pack; each field null where a file or row is missing. */
export function readAgedReadings(root) {
  const read = (rel) => (existsSync(join(root, rel)) ? readFileSync(join(root, rel), "utf8") : "");
  const priceOf = (text, guid, re) => {
    for (const b of text.split(/\n(?=\s*\S+ "\{)/)) if (b.includes(guid)) { const v = int(re, b); if (v != null) return v; }
    return null;
  };
  const buyer = read(BUYER_CONF);
  const trader = read(TRADER_PREFAB);
  const traderPrice = (guid) => {
    const at = trader.indexOf(`m_ItemPrefab "${guid}`);
    return at < 0 ? null : int(/m_ValuePerItem\s+(\d+)/, trader.slice(at));
  };
  const yardPrice = (guid) => {
    for (const b of blocks(read(YARD_CONF), "LF_BuyerDemandRow")) if (/m_sBuyer\s+"hardware"/.test(b) && b.includes(guid)) return int(/m_iPrice\s+(\d+)/, b);
    return null;
  };
  const wholesaleBase = (guid) => {
    for (const b of blocks(read(WHOLESALE_CONF), "LF_MarketGoodDef")) if (b.includes(guid)) return int(/m_iBase\s+(\d+)/, b);
    return null;
  };
  return {
    chains: Object.fromEntries(Object.entries({ moonshine: "moonshine_aged", juice: "juice_aged", timber: "timber_seasoned" })
      .map(([k, id]) => [k, readChainStep(read(CHAIN_CONFS[k]), id)])),
    moonshine: { plain: priceOf(buyer, MOONSHINE_PREFAB, /m_iPrice\s+(\d+)/), aged: priceOf(buyer, GUIDS.moonshineAged, /m_iPrice\s+(\d+)/) },
    juice: { plain: traderPrice(GUIDS.juice), aged: traderPrice(GUIDS.juiceAged) },
    yard: { plain: yardPrice(GUIDS.plank), aged: yardPrice(GUIDS.plankAged) },
    wholesale: { plain: wholesaleBase(GUIDS.plank), aged: wholesaleBase(GUIDS.plankAged) },
  };
}

const have = (p) => p && p.plain > 0 && p.aged > 0;

/**
 * The aged rows from the readings and the plain lines of a built report.
 * `base` = { orchard: { steady }, plankLoop: { steady, plank: { unitsPerHour, premiumSteady } }, cutPct }.
 * A row whose chain or price is missing prints as missing with no figure and no rung flag.
 */
export function agedSection({ readings, base, floor = AGED_FLOOR }) {
  const rows = [], flags = [], lines = [];
  const finish = (row) => {
    const hours = row.cureSeconds / 3600;
    row.cureHours = hours;
    row.barrels = Math.max(1, Math.ceil((row.unitsPerHour * hours) / row.batch));
    row.oneBarrel = Math.round((row.batch * row.agedUnit) / hours);
    // What one station adds over selling the same units plain: the line's own premium per unit (clean for moonshine) times
    // the batch, over the cure. Never above the steady premium of the whole good, because one station is one barrel's share.
    row.extraUnit = (row.aged - row.plain) / row.unitsPerHour;
    row.extra = Math.round((row.batch * row.extraUnit) / hours);
    row.ratio = Math.round((row.agedUnit / row.plainUnit) * 100) / 100;
    row.underRung = row.aged < floor;
    row.badUplift = row.ratio < UPLIFT_WINDOW.min || row.ratio > UPLIFT_WINDOW.max;
    row.underStation = row.extra < STATION_FLOOR;
    rows.push(row);
    if (row.underRung) flags.push({ kind: "aged-rung", id: `aged-rung:${row.id}`, text: `${row.label} clears ${money(row.aged)}/h aged, under the ${money(floor)}/h line above the medic cap` });
    if (row.badUplift) flags.push({ kind: "aged-uplift", id: `aged-uplift:${row.id}`, text: `${row.label}: the aged price is ${row.ratio}x the plain one, outside D18's ${UPLIFT_WINDOW.min}x to ${UPLIFT_WINDOW.max}x` });
    if (row.underStation) flags.push({ kind: "aged-station", id: `aged-station:${row.id}`, text: `${row.label}: one station of ${row.batch} adds ${money(row.extra)}/h over plain, under the ${money(STATION_FLOOR)}/h a trip to it is worth` });
  };
  const missing = (id, label) => rows.push({ id, label, aged: null });
  const step = (k) => readings.chains?.[k];

  // Juice: the orchard line scaled by the aged bottle's price ratio.
  if (have(readings.juice) && step("juice") && base.orchard?.steady > 0) {
    const r = readings.juice;
    finish({
      id: "juice", label: "Aged juice (orchard, 2 h in a barrel)", plain: base.orchard.steady, aged: Math.round(base.orchard.steady * r.aged / r.plain),
      plainUnit: r.plain, agedUnit: r.aged, unitsPerHour: base.orchard.steady / r.plain, cureSeconds: step("juice").cureSeconds, batch: step("juice").batch,
    });
  } else missing("juice", "Aged juice (orchard, 2 h in a barrel)");

  // Timber: premium planks at the yard's seasoned row, the rest at the wholesale curve's seasoned base.
  const loop = base.plankLoop;
  if (have(readings.yard) && have(readings.wholesale) && step("timber") && loop?.steady > 0) {
    const p = loop.plank, y = readings.yard, w = readings.wholesale;
    const aged = Math.round(loop.steady + p.premiumSteady * (y.aged - y.plain) + (p.unitsPerHour - p.premiumSteady) * (w.aged - w.plain));
    finish({
      id: "timber", label: "Seasoned timber (hand-haul planks, 4 h in a stack)", plain: loop.steady, aged,
      plainUnit: (y.plain * p.premiumSteady + w.plain * (p.unitsPerHour - p.premiumSteady)) / p.unitsPerHour,
      agedUnit: (y.aged * p.premiumSteady + w.aged * (p.unitsPerHour - p.premiumSteady)) / p.unitsPerHour,
      unitsPerHour: p.unitsPerHour, cureSeconds: step("timber").cureSeconds, batch: step("timber").batch,
    });
  } else missing("timber", "Seasoned timber (hand-haul planks, 4 h in a stack)");

  // Moonshine: the crime line's inputs with the aged price; contraband, so the wash cut and lost runs apply.
  if (have(readings.moonshine) && step("moonshine") && base.cutPct != null) {
    const r = readings.moonshine;
    const clean = (price) => cleanPerHour({ gross: price * MOONSHINE_UNITS_PER_HOUR, failShare: MOONSHINE_FAIL_SHARE, cost: MOONSHINE_COST }, base.cutPct);
    finish({
      id: "moonshine", label: "Aged moonshine (still barn, 8 h in a barrel)", plain: clean(r.plain), aged: clean(r.aged),
      plainUnit: r.plain, agedUnit: r.aged, unitsPerHour: MOONSHINE_UNITS_PER_HOUR, cureSeconds: step("moonshine").cureSeconds, batch: step("moonshine").batch, clean: true,
    });
  } else missing("moonshine", "Aged moonshine (still barn, 8 h in a barrel)");

  if (rows.length) {
    lines.push(`aged goods (D18, the wait counted: steady $/h needs the stations shown; the line is ${money(floor)}/h, above the medic cap; ${UPLIFT_WINDOW.min}x to ${UPLIFT_WINDOW.max}x the plain price):`);
    for (const r of rows) {
      if (r.aged == null) { lines.push(`  AGED ${r.label}: NO INPUT`); continue; }
      const under = r.underRung ? "  UNDER THE MEDIC CAP" : "";
      const off = r.badUplift ? "  OFF D18'S UPLIFT" : "";
      const small = r.underStation ? `  UNDER ${money(STATION_FLOOR)}/h A STATION` : "";
      const clean = r.clean ? " clean" : "";
      lines.push(`  AGED ${r.label}: ${money(r.aged)}/h${clean} against ${money(r.plain)}/h plain (${r.ratio}x price), ${r.barrels} barrels or stacks hide the ${r.cureHours} h cure; one station of ${r.batch} holds ${money(r.oneBarrel)}/h gross and adds ${money(r.extra)}/h${clean} over plain${under}${off}${small}`);
    }
  }
  return { rows, lines, flags };
}

/** The base lines of a built report: the orchard line, the hand-haul plank loop and the wash cut. */
export function agedBase(report, cutPct) {
  const orchard = report.gather?.orchard;
  const loop = report.lumber?.loops?.find((l) => l.id === "hand-planks");
  const plank = loop?.detail?.find((d) => d.good === "plank");
  return {
    orchard: orchard ? { steady: orchard.steady } : null,
    plankLoop: loop && plank ? { steady: loop.steady, plank } : null,
    cutPct,
  };
}

/** The aged section of the command: the pack readings and the report's plain lines through `agedSection`. */
export function agedReport(root, report, cutPct) {
  return agedSection({ readings: readAgedReadings(root), base: agedBase(report, cutPct) });
}
