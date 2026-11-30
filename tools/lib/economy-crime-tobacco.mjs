// The untaxed-tobacco chain as its own crime line of `tools\cli economy` (SO-14, #5284; docs/roadmap/next-release-0.4.0.md,
// chapter 5 "South and smoke", D6). A grower buys leaf seed at the south outpost (#5266), plants it, dries the leaf at the
// rack, rolls cartons at the hideout press (#5518) and sells them to the outposts (tier 2) and the bars (#5523).
//
//   cartons per plant = crop yield x (rack out / rack in) / (press in / press out)
//   seed cost an hour = cartons an hour / cartons per plant x seed price
//
// The buyers take a capped purse a period, so an assumed session of SESSION_HOURS makes CARTONS_PER_HOUR x SESSION_HOURS
// cartons and sells them best price first until every purse is full; what no buyer takes is not paid (and not counted).
// economy-crime.mjs takes the wash, the lost runs and the seed bill off the gross like every other crime line.
//
// Pack-read: crop yield, seed price, rack and press ratios, every carton buyer's price and cap.
// Assumed: the cartons a grower makes an hour, the session length and the lost-run share below.
import { existsSync, readFileSync } from "node:fs";
import { join } from "node:path";

export const TOBACCO_CROP_CONF = "addons/LF_Everon1989/Configs/Farming/LF_Crops_Everon1989.conf";
export const TOBACCO_CHAIN_CONF = "addons/LF_Everon1989/Configs/Chains/LF_Chain_Tobacco_Everon1989.conf";
export const TOBACCO_STOCK_CONF = "addons/LF_Everon1989/Configs/Outposts/LF_OutpostStock_Everon1989.conf";
export const TOBACCO_BUYER_CONFS = [
  "addons/LF_Everon1989/Configs/Market/LF_BuyerDemand_Outposts_Everon1989.conf",
  "addons/LF_Everon1989/Configs/Market/LF_BuyerDemand_Bars_Everon1989.conf",
];
export const CARTON_PREFAB = "{37C18698D9B51EAE}";
/** Planning figures: cartons a grower plants, tends and presses an hour, hours a run lasts, the share lost to a stop search. */
export const TOBACCO_CARTONS_PER_HOUR = 8;
export const TOBACCO_SESSION_HOURS = 2;
export const TOBACCO_FAIL_SHARE = 0.15;

const escapeRe = (s) => s.replace(/[.*+?^${}()|[\]\\]/g, "\\$&");

/** The text of one config row: from the marker to the next `m_sCropId`/`m_sStepId` or the end of the file. */
function rowFrom(text, markerRe, nextRe) {
  const from = text.search(markerRe);
  if (from < 0) return "";
  const rest = text.slice(from + 1);
  const next = rest.search(nextRe);
  return next < 0 ? rest : rest.slice(0, next);
}

const num = (text, re) => {
  const m = text.match(re);
  return m ? Number(m[1]) : null;
};

/** One step's { inAmount, outAmount } from the chain file, by step id; null where missing. */
function stepRatio(chain, stepId) {
  const body = rowFrom(chain, new RegExp(`m_sStepId\\s+"${stepId}"`), /m_sStepId\s+"/);
  const inAmount = num(body, /m_iInputAmount\s+(\d+)/), outAmount = num(body, /m_iOutputAmount\s+(\d+)/);
  return inAmount > 0 && outAmount > 0 ? { inAmount, outAmount } : null;
}

/** Every carton buyer row in a buyer file: { buyer, price, cap, periodHours }. */
function cartonBuyers(text) {
  const rows = [];
  const re = new RegExp(`m_sBuyer\\s+"([^"]+)"\\s*m_sGood\\s+"${escapeRe(CARTON_PREFAB)}[^"]*"([\\s\\S]*?)\\n\\s*}`, "g");
  for (const m of text.matchAll(re)) {
    const price = num(m[2], /m_iPrice\s+(\d+)/), cap = num(m[2], /m_iCap\s+(\d+)/), periodHours = num(m[2], /m_iPeriodHours\s+(\d+)/);
    if (price > 0 && cap > 0) rows.push({ buyer: m[1], price, cap, periodHours });
  }
  return rows;
}

/** The tobacco chain's readings from the pack; each field null (or an empty list) where a file or row is missing. */
export function readTobaccoReadings(root) {
  const readText = (rel) => {
    const path = join(root, rel);
    return existsSync(path) ? readFileSync(path, "utf8") : "";
  };
  const crop = rowFrom(readText(TOBACCO_CROP_CONF), /m_sCropId\s+"tobacco_leaf"/, /m_sCropId\s+"/);
  const seedRow = readText(TOBACCO_STOCK_CONF).match(/m_sId\s+"leaf_seeds"[\s\S]*?m_iPrice\s+(\d+)/);
  const chain = readText(TOBACCO_CHAIN_CONF);
  return {
    tobaccoYield: num(crop, /m_iYield\s+(\d+)/),
    tobaccoSeedPrice: seedRow ? Number(seedRow[1]) : null,
    tobaccoRack: stepRatio(chain, "dry"),
    tobaccoPress: stepRatio(chain, "press"),
    cartonBuyers: TOBACCO_BUYER_CONFS.flatMap((rel) => cartonBuyers(readText(rel))),
  };
}

/** Cartons one plant makes: its leaves through the rack, then the press ratio; 0 when a reading is missing. */
export function cartonsPerPlant({ tobaccoYield, tobaccoRack, tobaccoPress }) {
  if (!(tobaccoYield > 0) || !tobaccoRack || !tobaccoPress) return 0;
  return (tobaccoYield * (tobaccoRack.outAmount / tobaccoRack.inAmount)) / (tobaccoPress.inAmount / tobaccoPress.outAmount);
}

/** Gross dollars of selling `cartons` best price first, each buyer taking at most its cap; cartons nobody takes pay nothing. */
export function sellBestFirst(buyers, cartons) {
  let left = cartons, gross = 0, sold = 0;
  for (const b of [...buyers].sort((a, c) => c.price - a.price)) {
    const take = Math.min(left, b.cap);
    gross += take * b.price;
    sold += take;
    left -= take;
  }
  return { gross, sold };
}

/** The { gross, failShare, cost, note } input of the tobacco line, or null when the pack gave no yield, ratio, seed price or buyer. */
export function tobaccoInput(readings) {
  const perPlant = cartonsPerPlant(readings);
  const { tobaccoSeedPrice, cartonBuyers: buyers = [] } = readings;
  if (!(perPlant > 0) || !(tobaccoSeedPrice >= 0) || tobaccoSeedPrice == null || buyers.length === 0) return null;
  const made = TOBACCO_CARTONS_PER_HOUR * TOBACCO_SESSION_HOURS;
  const { gross, sold } = sellBestFirst(buyers, made);
  const seeds = Math.ceil(made / perPlant);
  const seedBill = seeds * tobaccoSeedPrice;
  const hourly = (n) => Math.round(n / TOBACCO_SESSION_HOURS);
  const { tobaccoYield: y, tobaccoRack: rack, tobaccoPress: press } = readings;
  const note = `seed $${tobaccoSeedPrice}, ${y} leaves a plant, rack ${rack.inAmount}:${rack.outAmount}, press ${press.inAmount}:${press.outAmount}, `
    + `${made} cartons a ${TOBACCO_SESSION_HOURS} h run, ${sold} sold to ${buyers.length} buyers at best price`;
  return { gross: hourly(gross), failShare: TOBACCO_FAIL_SHARE, cost: hourly(seedBill), note };
}
