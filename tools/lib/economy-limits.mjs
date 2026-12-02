// The lines `tools\cli economy` left out and the daily caps that bound its $/h lines (#5211, the 0.4.0 ladder sweep).
// Each $/h line above it assumes the loop can be repeated all evening; several real lines cannot:
//   store safe   the pack `store_box` row (one bag of m_iCashPerBag per cooldown) x the stores that hold one on Everon
//   boat crate   one crate a week at the south cove, sold once at an outpost: its own "outpost:<id>:boat" row when the pack
//                gives one (#5211: $1,500 at the south), else the crate row (the fence price plus 15%)
//   goods crates a crate is worth exactly its pieces (LF_HaulSack.c); priced at the best town buyer row
//   supply run   one crate a real day per lighthouse from each hauler (LF_SupplyRun.c, #5211): a hauler's daily pool and
//                the UH-1H payback; flagged only on the old server-wide day book
//   carton market every carton buyer's cap a day: the server-wide ceiling of the tobacco line
//   hideout rent the D4 rent a day against the press it unlocks (the tobacco line's daily run)
// Pack-read: everything named in the constants below. Assumed: the wash cut and fail share come from the crime table.
import { existsSync, readdirSync, readFileSync } from "node:fs";
import { join } from "node:path";
import { RUNGS } from "./economy-perks.mjs";
import { TOBACCO_SESSION_HOURS } from "./economy-crime-tobacco.mjs";

export const SAFE_CONF = "addons/LF_Everon1989/Configs/Crime/LF_SafeTypes_Everon1989.conf";
export const STORE_BOX_PREFAB = "LF_StoreBox.et";
export const MAIN_WORLD_LAYERS = "addons/LF_Everon1989/Worlds/MainWorld/MainWorld_Layers";
export const BOAT_CONF = "addons/LF_Everon1989/Configs/Crime/LF_BoatContact_Everon1989.conf";
export const CONTRABAND_SCRIPT = "addons/LifeFramework/Scripts/Game/Feature/Crime/LF_Contraband.c";
export const OUTPOST_BUYER_SCRIPT = "addons/LifeFramework/Scripts/Game/Feature/Outposts/LF_OutpostBuyer.c";
export const CONTRABAND_CRATE_GUID = "{968892A9535FE6A4}";
export const ORG_CONFIG_SCRIPT = "addons/LifeFramework/Scripts/Game/Feature/Organizations/LF_OrgConfig.c";
export const HAUL_PREFABS = "addons/LifeFramework/Prefabs/Items/Haul";
export const MARKET_DIR = "addons/LF_Everon1989/Configs/Market";
export const SUPPLY_SCRIPT = "addons/LifeFramework/Scripts/Game/Feature/Jobs/LF_SupplyRun.c";
/** The boat crate's own outpost purse (LF_OutpostBuyer.BoatBuyerId): "outpost:<id>:boat". */
export const BOAT_BUYER = /^outpost:[^:]+:boat$/;
/** Share of store-safe jobs lost to the alarm (the till line's planning figure). */
export const STORE_SAFE_FAIL_SHARE = 0.2;

const money = (n) => `$${Math.round(n).toLocaleString("en-US")}`;
const num = (text, re) => {
  const m = re.exec(text);
  return m ? Number(m[1]) : null;
};

/** Every buyer demand row in the pack market folder: { buyer, good, cap, periodHours, price }. */
export function readBuyerRows(root) {
  const dir = join(root, MARKET_DIR);
  if (!existsSync(dir)) return [];
  const rows = [];
  for (const f of readdirSync(dir).filter((n) => /^LF_BuyerDemand.*\.conf$/.test(n))) {
    for (const block of readFileSync(join(dir, f), "utf8").split(/LF_BuyerDemandRow\b/).slice(1)) {
      const buyer = /m_sBuyer\s+"([^"]+)"/.exec(block)?.[1];
      const good = /m_sGood\s+"([^"]+)"/.exec(block)?.[1];
      const price = num(block, /m_iPrice\s+(\d+)/);
      if (!buyer || !good || !(price > 0)) continue;
      rows.push({ buyer, good, price, cap: num(block, /m_iCap\s+(\d+)/), periodHours: num(block, /m_iPeriodHours\s+(\d+)/) ?? 24 });
    }
  }
  return rows;
}

const guidOf = (resource) => /^\{[0-9A-F]{16}\}/i.exec(resource ?? "")?.[0]?.toUpperCase() ?? "";

/** The pack's store_box row and the stores on Everon that hold one: { storeBox, storeCount } (storeBox null when missing). */
export function readStoreSafes(root) {
  const conf = join(root, SAFE_CONF);
  const safe = existsSync(conf) ? readFileSync(conf, "utf8") : "";
  const box = safe.split(/LF_SafeTypeRow\b/).find((b) => /m_sId\s+"store_box"/.test(b)) ?? "";
  const layersDir = join(root, MAIN_WORLD_LAYERS);
  const storeCount = existsSync(layersDir)
    ? readdirSync(layersDir).filter((n) => n.endsWith(".layer") && readFileSync(join(layersDir, n), "utf8").includes(STORE_BOX_PREFAB)).length
    : 0;
  return {
    storeBox: box ? { cashPerBag: num(box, /m_iCashPerBag\s+(\d+)/), bagCount: num(box, /m_iBagCount\s+(\d+)/) ?? 1, cooldownSeconds: num(box, /m_fCooldownSeconds\s+(\d+(?:\.\d+)?)/), minPolice: num(box, /m_iMinPoliceOnDuty\s+(\d+)/) ?? 0 } : null,
    storeCount,
  };
}

/** Whether LF_SupplyRun keys its day book by hauler (#5211) rather than one crate a lighthouse for the whole server. */
export function supplyDayPerHauler(root) {
  const path = join(root, SUPPLY_SCRIPT);
  return existsSync(path) && /ServedKey\(uid, site\.m_sId\)/.test(readFileSync(path, "utf8"));
}

/** The weekly boat cargo table (#5725): [{ id, guid }] of every contents row that names its own crate prefab. */
export function readBoatCargo(boatConf) {
  const cargo = [];
  for (const block of boatConf.split(/LF_BoatContactContentsRow\b/).slice(1)) {
    const id = /m_sId\s+"([^"]+)"/.exec(block)?.[1];
    const guid = guidOf(/m_sCratePrefab\s+"([^"]+)"/.exec(block)?.[1]);
    if (id && guid) cargo.push({ id, guid });
  }
  return cargo;
}

/** The pack and core readings this section needs; each field null where a file or row is missing. */
export function readLimitReadings(root) {
  const read = (rel) => (existsSync(join(root, rel)) ? readFileSync(join(root, rel), "utf8") : "");
  const { storeBox, storeCount } = readStoreSafes(root);
  const boat = read(BOAT_CONF);
  const buyerScript = read(OUTPOST_BUYER_SCRIPT);
  const crates = [];
  const hauls = join(root, HAUL_PREFABS);
  if (existsSync(hauls)) {
    for (const f of readdirSync(hauls).filter((n) => /Crate\.et$/.test(n))) {
      const text = readFileSync(join(hauls, f), "utf8");
      const content = /m_ContentPrefab\s+"([^"]+)"/.exec(text)?.[1];
      const amount = num(text, /m_iContentAmount\s+(\d+)/);
      if (content && amount > 0) crates.push({ id: f.replace(/^LF_|\.et$/g, ""), content, amount });
    }
  }
  const org = read(ORG_CONFIG_SCRIPT);
  return {
    storeBox,
    storeCount,
    supplyPerHauler: supplyDayPerHauler(root),
    boatWindows: (boat.match(/LF_BoatContactRow\b/g) ?? []).length,
    boatWindowMinutes: num(boat, /m_iWindowMinutes\s+(\d+)/),
    boatCargo: readBoatCargo(boat),
    fencePayout: num(read(CONTRABAND_SCRIPT), /static const int PAYOUT = (\d+);/),
    outpostPremiumPct: num(buyerScript, /DEFAULT_PREMIUM_PCT = (\d+);/),
    crates,
    rentPerDay: num(org, /Attribute\("(\d+)"[^\n]*\n\s*int m_iHideoutRentPerDay;/),
    buyers: readBuyerRows(root),
  };
}

/** LF_OutpostBuyer.PriceAboveFence: the fence price plus the premium, rounded down, at least a dollar above. */
export function priceAboveFence(fence, pct) {
  if (!(fence > 0)) return 0;
  return Math.max(Math.floor((fence * (100 + pct)) / 100), fence + 1);
}

/**
 * Rows, lines and flags from resolved readings (pure: a selftest can feed it). `ctx` carries what other sections
 * computed: { cutPct, supplySites: [{ id, pay, minutes }], helicopter, tobaccoClean (clean $/h), cartonGuid }.
 */
export function limitsSection(r, ctx = {}) {
  const lines = [], flags = [], rows = {};
  const cut = (ctx.cutPct ?? 0) / 100;
  const entry = RUNGS.find((x) => x.id === "entry");
  lines.push("limits (lines the tables above leave out, and the daily caps that bound their $/h; #5211):");

  // Store safe: the real store_box row, every store on Everon robbed once per cooldown.
  if (r.storeBox?.cashPerBag > 0 && r.storeBox.cooldownSeconds > 0) {
    const perJob = r.storeBox.bagCount * r.storeBox.cashPerBag;
    const perStoreHour = (perJob * 3600) / r.storeBox.cooldownSeconds;
    const grossAll = perStoreHour * r.storeCount;
    const clean = Math.round(grossAll * (1 - STORE_SAFE_FAIL_SHARE) * (1 - cut));
    rows.storeSafe = { perJob, stores: r.storeCount, grossAll: Math.round(grossAll), clean };
    lines.push(`  STORE SAFE ${money(perJob)} a job (${r.storeBox.bagCount} bag), ${Math.round(r.storeBox.cooldownSeconds / 60)} min cooldown, ${r.storeBox.minPolice} police on duty, ${r.storeCount} stores on Everon: ${money(grossAll)}/h gross for the whole server, ${money(clean)}/h clean${clean < entry.floor ? "  UNDER THE ENTRY RUNG" : ""}`);
    if (clean < entry.floor) flags.push({ kind: "limit-store-safe", id: "limit:store-safe", text: `store safe: every store safe on Everon clears ${money(clean)}/h for the whole server, under the $${entry.floor} entry rung` });
  }

  // Boat crate: one a week, at the outpost's own boat row (#5211), else the outpost crate row (built-in unless a pack row prices it).
  const cargo = r.boatCargo ?? [];
  const cargoOf = (b) => cargo.find((c) => c.guid === guidOf(b.good));
  const crateRows = r.buyers.filter((b) => b.buyer.startsWith("outpost:") && guidOf(b.good) === CONTRABAND_CRATE_GUID);
  const cargoRows = r.buyers.filter((b) => BOAT_BUYER.test(b.buyer) && cargoOf(b));
  const boatRow = crateRows.find((b) => BOAT_BUYER.test(b.buyer)) ?? crateRows.find((b) => !BOAT_BUYER.test(b.buyer));
  const boatPrice = boatRow ? boatRow.price : priceAboveFence(r.fencePayout, r.outpostPremiumPct ?? 15);
  if (r.boatWindows > 0 && cargoRows.length > 0) {
    // Each week brings one cargo (#5725), each with its own row at each outpost: a band flag per cargo and outpost,
    // the summary is the mean over the best outpost (the weeks cycle through the table).
    const hours = (r.boatWindowMinutes ?? 120) / 60;
    const perOutpost = new Map();
    for (const row of cargoRows) perOutpost.set(row.buyer, [...(perOutpost.get(row.buyer) ?? []), row]);
    const means = [...perOutpost].map(([buyer, list]) => ({ buyer, list, mean: Math.round(list.reduce((t, b) => t + b.price, 0) / list.length) }));
    const best = means.sort((a, b) => b.mean - a.mean)[0];
    const cleanHour = (price) => Math.round((price * (1 - cut)) / hours);
    rows.boatCargo = [];
    for (const row of cargoRows) {
      const id = cargoOf(row).id, perHour = cleanHour(row.price), under = perHour < entry.floor;
      rows.boatCargo.push({ id, buyer: row.buyer, price: row.price, cleanPerWindowHour: perHour });
      lines.push(`  BOAT CARGO ${id} at ${row.buyer} ${money(row.price)}, ${money(perHour)}/h clean over the ${hours} h window${under ? "  UNDER THE ENTRY RUNG" : ""}`);
      if (under) flags.push({ kind: "limit-boat-crate", id: `limit:boat-crate:${row.buyer}:${id}`, text: `boat cargo ${id} at ${row.buyer}: ${money(row.price)} (${money(perHour)}/h clean over its ${hours} h window), under the $${entry.floor} entry rung` });
    }
    const prices = best.list.map((b) => b.price);
    rows.boatCrate = { price: best.mean, min: Math.min(...prices), max: Math.max(...prices), perWeek: best.mean * r.boatWindows, windowHours: hours, cleanPerWindowHour: cleanHour(best.mean), fromPack: true, buyer: best.buyer, cargos: best.list.length };
    lines.push(`  BOAT CRATE ${r.boatWindows} crate a week, one of ${best.list.length} cargos ${money(rows.boatCrate.min)} to ${money(rows.boatCrate.max)} (mean ${money(best.mean)} at ${best.buyer}), sold once at the outpost; ${money(rows.boatCrate.cleanPerWindowHour)}/h clean on the mean over the ${hours} h window`);
  } else if (r.boatWindows > 0 && boatPrice > 0) {
    const hours = (r.boatWindowMinutes ?? 120) / 60;
    const perHour = Math.round((boatPrice * (1 - cut)) / hours);
    rows.boatCrate = { price: boatPrice, perWeek: boatPrice * r.boatWindows, windowHours: hours, cleanPerWindowHour: perHour, fromPack: Boolean(boatRow) };
    rows.boatCrate.buyer = boatRow?.buyer ?? null;
    lines.push(`  BOAT CRATE ${r.boatWindows} crate a week, sold once at the outpost for ${money(boatPrice)} (${boatRow ? `pack row ${boatRow.buyer}` : `built-in: fence $${r.fencePayout} + ${r.outpostPremiumPct}%`}), ${money(perHour)}/h clean over the ${hours} h window${perHour < entry.floor ? "  UNDER THE ENTRY RUNG" : ""}`);
    if (perHour < entry.floor) flags.push({ kind: "limit-boat-crate", id: "limit:boat-crate", text: `boat crate: ${money(boatPrice)} a week (${money(perHour)}/h clean over its ${hours} h window), under the $${entry.floor} entry rung${boatRow ? "" : "; no pack row prices the boat crate at the outposts"}` });
    // Every other outpost's boat row (#5724: the north at 85% of the south) gets its own line and band flag.
    for (const other of crateRows.filter((b) => BOAT_BUYER.test(b.buyer) && b !== boatRow)) {
      const otherHour = Math.round((other.price * (1 - cut)) / hours);
      lines.push(`  BOAT CRATE alt: sold at ${other.buyer} for ${money(other.price)}, ${money(otherHour)}/h clean over the ${hours} h window${otherHour < entry.floor ? "  UNDER THE ENTRY RUNG" : ""}`);
      if (otherHour < entry.floor) flags.push({ kind: "limit-boat-crate", id: `limit:boat-crate:${other.buyer}`, text: `boat crate at ${other.buyer}: ${money(other.price)} (${money(otherHour)}/h clean over its ${hours} h window), under the $${entry.floor} entry rung` });
    }
  }

  // Goods crates: worth their pieces at the best town buyer row.
  rows.goodsCrates = [];
  for (const c of r.crates) {
    const guid = guidOf(c.content);
    const best = r.buyers.filter((b) => guidOf(b.good) === guid && !b.buyer.startsWith("outpost:")).sort((a, b) => b.price - a.price)[0];
    const name = c.content.replace(/^.*\/|\.et$/g, "");
    rows.goodsCrates.push({ id: c.id, content: name, amount: c.amount, unit: best?.price ?? null, value: best ? best.price * c.amount : null });
    if (c.id === "GoodsCrate") continue;
    lines.push(`  CRATE ${c.id}: ${c.amount} ${name}${best ? ` x ${money(best.price)} (${best.buyer}) = ${money(best.price * c.amount)} a crate` : ", no buyer demand row (sold at a shop counter; see the ORCHARD line)"}`);
  }

  // Supply run: a crate a real day per lighthouse, from each hauler (#5211) or, on the old day book, for the whole server.
  const sites = ctx.supplySites ?? [];
  if (sites.length) {
    const pool = sites.reduce((s, x) => s + x.pay, 0), minutes = sites.reduce((s, x) => s + x.minutes, 0);
    const days = ctx.helicopter > 0 ? Math.round((ctx.helicopter / pool) * 10) / 10 : null;
    const perHauler = Boolean(r.supplyPerHauler);
    const heliHours = ctx.helicopter > 0 ? Math.round((ctx.helicopter / ((pool * 60) / minutes)) * 10) / 10 : null;
    rows.supplyDay = { pool, minutes, perHour: Math.round((pool * 60) / minutes), heliDays: days, perHauler, heliHours };
    if (perHauler) {
      lines.push(`  SUPPLY DAY ${sites.length} crates a real day for each hauler: ${money(pool)} in ${minutes} min (${money((pool * 60) / minutes)}/h), then nothing for that hauler until tomorrow; any number of haulers run it${days ? `; the UH-1H is ${days} days of one hauler's crates (${heliHours} h of runs), fewer for a crew` : ""}`);
    } else {
      lines.push(`  SUPPLY DAY ${sites.length} crates a real day for the whole server: ${money(pool)} in ${minutes} min (${money((pool * 60) / minutes)}/h), then nothing until tomorrow${days ? `; the UH-1H is ${days} days of every crate` : ""}`);
      if (days && days > 7) flags.push({ kind: "limit-supply-day", id: "limit:supply-day", text: `supply run: one crate a day per lighthouse caps the server at ${money(pool)} a day, so the $${ctx.helicopter.toLocaleString("en-US")} UH-1H takes ${days} days of every crate (D8 wants a loop that pays it back)` });
    }
  }

  // Carton market: every carton buyer's cap a day.
  const cartons = r.buyers.filter((b) => guidOf(b.good) === ctx.cartonGuid);
  if (cartons.length) {
    const perDay = cartons.map((b) => ({ ...b, daily: (b.cap ?? 0) * (24 / (b.periodHours || 24)) }));
    const count = perDay.reduce((s, b) => s + b.daily, 0), dollars = perDay.reduce((s, b) => s + b.daily * b.price, 0);
    const clean = Math.round(dollars * (1 - cut));
    const runCartons = ctx.tobaccoRunCartons ?? 0;
    rows.cartonMarket = { buyers: cartons.length, cartonsPerDay: count, dollarsPerDay: dollars, cleanPerDay: clean, runsPerDay: runCartons > 0 ? Math.round((count / runCartons) * 10) / 10 : null };
    lines.push(`  CARTONS ${cartons.length} buyers take ${count} cartons a day (${perDay.map((b) => `${b.buyer} ${b.daily} at ${money(b.price)}`).join(", ")}): ${money(dollars)} a day gross, ${money(clean)} clean, for the whole server${runCartons > 0 ? `; ${rows.cartonMarket.runsPerDay} tobacco runs of ${runCartons} fill it` : ""}`);
    if (runCartons > 0 && count < runCartons * 2) flags.push({ kind: "limit-cartons", id: "limit:cartons", text: `carton market: the buyers take ${count} cartons a day, under two ${runCartons}-carton tobacco runs; a second crew that day sells into empty purses` });
  }

  // Hideout rent against the press it unlocks.
  if (r.rentPerDay > 0) {
    const runDay = ctx.tobaccoClean > 0 ? ctx.tobaccoClean * TOBACCO_SESSION_HOURS : null;
    rows.hideoutRent = { perDay: r.rentPerDay, tobaccoRunClean: runDay, share: runDay ? Math.round((r.rentPerDay / runDay) * 100) : null };
    lines.push(`  HIDEOUT rent ${money(r.rentPerDay)} a real day from the fund (D4)${runDay ? `; the barn press pays it back in one ${TOBACCO_SESSION_HOURS} h tobacco run (${money(runDay)} clean a grower, rent ${rows.hideoutRent.share}% of it)` : ""}; the garage and the stash are protection, not income`);
    if (runDay && r.rentPerDay > runDay) flags.push({ kind: "limit-hideout", id: "limit:hideout-rent", text: `hideout rent ${money(r.rentPerDay)} a day is more than one tobacco run clears (${money(runDay)})` });
  }
  return { rows, lines, flags };
}

/** The section of a built report: the pack readings plus what the supply, air and crime sections already found. */
export function limitsReport(root, report, extra = {}) {
  const tobacco = report.crime?.rows?.find((x) => x.id === "tobacco");
  return limitsSection(readLimitReadings(root), {
    cutPct: extra.cutPct,
    supplySites: report.supply?.sites ?? [],
    helicopter: report.air?.helicopter,
    tobaccoClean: tobacco?.clean ?? null,
    tobaccoRunCartons: extra.tobaccoRunCartons,
    cartonGuid: extra.cartonGuid,
  });
}
