// The haul section of `tools\cli economy` (#5271, epic #4144): every chain's dollars an hour on every carrier rung, so
// the buyer rows can be tuned until each chain's best loop needs its rung (on foot below the car, the car below the
// van, the van below the truck).
//
// The rungs and their loads come from config, Configs/Vehicles/LF_Capacity.conf (the #5419 carry ladder): loose goods
// on foot are the pockets row (2 sacks) or the pockets plus the large pack (22); chain goods (ore, coal, stone sacks)
// never go in a pocket or a pack and ride the shoulder one sack at a time; a vehicle carries its m_iNativeSacks plus
// its m_iBedUnits (car 4, pickup 6+2, van 8+6, truck 16+12). Prices come from the merged market.goods curves and the
// buyerDemand.rows premium purses, recipes from ResourceChains.conf; the gather rates and routes of iron, stone and coal
// are the mining chains' rows in tools/economy/mining-assumptions.json. What no file holds (the lumber route, the van's
// speed, the per-sack load time) is HAUL below, printed with the section.
//
// One trip: gather a full load, run the plant, drive the route, load and unload each sack. A rung's hour sells into
// the premium purse first (steady: the refill only), the rest on the wholesale curve, less reagent and fuel.
import { existsSync, readFileSync } from "node:fs";
import { join } from "node:path";
import { parseConf } from "../economy/profit-loops.mjs";
import { SECTIONS, mergeList, sectionLayers } from "../pack/layers.mjs";
import { MINING_ASSUMPTIONS_FILE, recipeOf, simulateSales } from "./economy-mining.mjs";

/** The rungs in climbing order: [rung, LF_Capacity row class, minutesPerKm key]. */
export const HAUL_RUNGS = [
  { id: "pockets", on: "foot" },
  { id: "packs", on: "foot" },
  { id: "car", on: "car" },
  { id: "pickup", on: "pickup" },
  { id: "van", on: "van" },
  { id: "truck", on: "truck" },
];
/** The duty band the rungs answer to: on foot is the police rung (at most $450/h), the truck the high tier (at least the $600/h medic cap). */
export const POLICE_TOP = 450;
export const MEDIC_CAP = 600;
const FOOT = new Set(["pockets", "packs"]);

/** What no config holds (assumptions, printed). */
export const HAUL = {
  minutesPerKmVan: 1.05,
  sackMinutes: 0.25, // load and unload one sack
  fuelPerHour: { van: 15, truck: 30 },
  chains: [
    { id: "coal", from: "coal-feeder" },
    { id: "iron", from: "iron-pickup" },
    { id: "copper", kind: "chain", good: "577A665F1662E7AD", item: "copper-nugget", label: "copper bars", note: "the island has no copper rock (#5069) and the pack market removes the copper bar" },
    {
      // The island truck cycle (#4898, LUMBER_ASSUMPTIONS.truck in economy-lumber.mjs): a hardwood log takes 2 bed units
      // and saws to 2 boards; felling and sawing run about a log a minute. A log rides the shoulder on foot, one at a time.
      id: "lumber", kind: "chain", label: "hardwood logs, the woodlot to the saw, boards sold at the timber counter",
      gather: { item: "board", perMinute: 2 }, sackUnits: 1, km: 1, overheadMinutes: 1.5,
      buyer: "hardware", premiumGood: "D2A8639FA0CA09EF", wholesaleGood: "D2A8639FA0CA09EF",
    },
    { id: "stone", from: "stone-truck" },
    { id: "fuel", kind: "loose", good: null, label: "fuel cans", note: "no fuel good is sold to a buyer; the fuel run pays per run (jobs.runPays)" },
  ],
};

const num = (v, d = 0) => (typeof v === "number" ? v : d);
const round1 = (n) => Math.round(n * 10) / 10;
const read = (p) => (existsSync(p) ? readFileSync(p, "utf8") : "");

function listOf(addonsDir, name, packLayers, owner) {
  const merged = mergeList(sectionLayers(addonsDir, SECTIONS[name], packLayers, owner));
  return [...merged.entries.values()].filter((e) => e.present).map((e) => ({ id: e.id, f: (n) => e.fields.get(n)?.value }));
}

/** Sacks a rung carries from the parsed LF_Capacity.conf: { pockets, packs, car, pickup, van, truck } for loose goods. */
export function capacityOf(capacity) {
  const rows = new Map((capacity?.props.m_aRows?.list ?? []).map((r) => [r.props.m_sClass, num(r.props.m_iNativeSacks) + num(r.props.m_iBedUnits)]));
  const pockets = rows.get("pockets") ?? 0;
  return {
    pockets, packs: pockets + (rows.get("large-pack") ?? 0),
    car: rows.get("car") ?? 0, pickup: rows.get("pickup") ?? 0, van: rows.get("van") ?? 0, truck: rows.get("truck") ?? 0,
  };
}

/** Sacks one trip of `kind` goods carries on `rung`: chain goods ride the shoulder one sack at a time on foot. */
export const sacksOn = (rung, kind, cap) => (FOOT.has(rung) && kind === "chain" ? 1 : num(cap[rung]));

/** One chain on one rung (pure: the selftest feeds it directly). */
export function haulRow(c, rung, inp) {
  const { cap, minutesPerKm, recipe, curve, premium, carry } = inp;
  const on = HAUL_RUNGS.find((r) => r.id === rung).on;
  const sacks = sacksOn(rung, c.kind, cap);
  const units = sacks * c.sackUnits;
  let product = units, processMinutes = 0, reagent = 0;
  if (recipe) {
    const batches = Math.floor(units / recipe.gatheredPerBatch);
    product = batches * recipe.outputPerBatch;
    processMinutes = (Math.ceil(batches / Math.max(1, recipe.maxBatches)) * recipe.processSeconds) / 60;
    for (const r of c.reagents ?? []) reagent += batches * num(recipe.reagentPerBatch[r.item]) * r.unitCost;
  }
  const tripMinutes = units / c.gather.perMinute + processMinutes + c.km * num(minutesPerKm[on], 1) + c.overheadMinutes + sacks * HAUL.sackMinutes;
  const trips = 60 / tripMinutes;
  const s = simulateSales(trips * product, premium, curve, carry);
  const cost = trips * reagent + num(HAUL.fuelPerHour[rung]);
  return { rung, sacks, units, product, tripMinutes: round1(tripMinutes), perHour: Math.round(s.steady - cost), first: Math.round(s.first - cost) };
}

/** The flags of one chain's rows: a lower rung beating a higher one, on foot past the police rung, a truck under the medic cap. */
export function haulFlags(chain) {
  const out = [];
  const rows = chain.rows ?? [];
  for (let i = 0; i < rows.length; i++) {
    for (let j = i + 1; j < rows.length; j++) {
      if (rows[i].perHour > rows[j].perHour) out.push({ kind: "haul-rung", id: `haul:${chain.id}:${rows[i].rung}>${rows[j].rung}`, text: `haul ${chain.id}: ${rows[i].rung} $${rows[i].perHour}/h beats ${rows[j].rung} $${rows[j].perHour}/h` });
    }
    if (FOOT.has(rows[i].rung) && rows[i].perHour > POLICE_TOP) out.push({ kind: "haul-band", id: `haul:${chain.id}:${rows[i].rung}`, text: `haul ${chain.id} on foot (${rows[i].rung}) pays $${rows[i].perHour}/h, above the $${POLICE_TOP}/h police rung` });
    if (rows[i].rung === "truck" && rows[i].perHour < MEDIC_CAP) out.push({ kind: "haul-band", id: `haul:${chain.id}:truck`, text: `haul ${chain.id} by truck pays $${rows[i].perHour}/h, under the $${MEDIC_CAP}/h medic cap` });
  }
  return out;
}

const curveOf = (row) => ({
  base: num(row.f("base")), floor: num(row.f("floor")), dropPerUnitPct: num(row.f("dropPerUnitPct")),
  recoverPctPerHour: num(row.f("recoverPctPerHour")), lotSize: Math.max(1, num(row.f("lotSize"), 1)),
});

/** Reads the configs: { chains: [{ id, label, rows | unpriced }], flags, problems }. */
export function buildHaul({ root, addonsDir, packLayers, owner, opts = {} }) {
  const problems = [];
  const cap = capacityOf(parseConf(read(join(addonsDir, "LifeFramework", "Configs", "Vehicles", "LF_Capacity.conf")) || "LF_CapacityConfig {\n}\n"));
  let a = { chains: [], minutesPerKm: {}, sackUnits: {} };
  try { a = JSON.parse(read(join(root, ...MINING_ASSUMPTIONS_FILE)) || "{}"); } catch (e) { problems.push(`${MINING_ASSUMPTIONS_FILE.join("/")} is not JSON (${e.message})`); }
  const minutesPerKm = { ...(a.minutesPerKm ?? {}), van: HAUL.minutesPerKmVan };
  const chainsText = read(join(addonsDir, "LifeFramework", "Configs", "Resources", "ResourceChains.conf"));
  const chainsConf = chainsText ? parseConf(chainsText) : null;
  const goods = listOf(addonsDir, "market.goods", packLayers, owner);
  const demand = listOf(addonsDir, "buyerDemand.rows", packLayers, owner);
  const chains = [];
  for (const h of HAUL.chains) {
    let c = h;
    if (h.from) {
      const m = (a.chains ?? []).find((x) => x.id === h.from);
      if (!m) { chains.push({ id: h.id, label: h.id, unpriced: `no '${h.from}' row in ${MINING_ASSUMPTIONS_FILE.join("/")}` }); continue; }
      c = { ...m, id: h.id, kind: "chain", sackUnits: num(a.sackUnits?.[m.gather.item], 1), km: m.km.mineToPlant + m.km.plantToBuyer + m.km.returnToMine };
    }
    const goodRow = c.wholesaleGood ? goods.find((r) => r.id === c.wholesaleGood) : null;
    const pRow = c.buyer ? demand.find((r) => r.id === `${c.buyer}|${c.premiumGood}` && num(r.f("price")) > 0) : null;
    if (!goodRow && !pRow) {
      chains.push({ id: h.id, label: c.label, kind: c.kind, unpriced: c.note ?? "no market curve and no buyer row takes it on this server" });
      continue;
    }
    const recipe = c.recipe ? recipeOf(chainsConf, c.recipe, c) : null;
    if (c.recipe && !recipe) { problems.push(`haul ${h.id}: no machine '${c.recipe}' in ResourceChains.conf`); continue; }
    const curve = goodRow ? curveOf(goodRow) : { base: 0, floor: 0, dropPerUnitPct: 0, recoverPctPerHour: 0, lotSize: 1 };
    const premium = pRow ? { price: num(pRow.f("price")), cap: num(pRow.f("cap")), refillPerHour: num(pRow.f("refillPerHour")), lotSize: Math.max(1, num(pRow.f("lotSize"), 1)) } : null;
    const inp = { cap, minutesPerKm, recipe, curve, premium, carry: !!opts.lumber?.carryCurve };
    chains.push({ id: h.id, label: c.label, kind: c.kind, km: round1(c.km), rows: HAUL_RUNGS.map((r) => haulRow(c, r.id, inp)) });
  }
  const flags = chains.flatMap(haulFlags);
  return { chains, flags, problems, capacity: cap };
}

/** The lines `tools\cli economy` prints for the haul section. */
export function renderHaul(h) {
  const L = [];
  const c = h.capacity;
  L.push(`haul by rung (#5271; sacks a trip from LF_Capacity.conf: pockets ${c.pockets}, packs ${c.packs}, car ${c.car}, pickup ${c.pickup}, van ${c.van}, truck ${c.truck}; chain goods ride the shoulder 1 at a time on foot; ${HAUL.sackMinutes} min a sack to load and unload, van ${HAUL.minutesPerKmVan} min/km, fuel van $${HAUL.fuelPerHour.van}/h, truck $${HAUL.fuelPerHour.truck}/h; on foot is the police rung (at most $${POLICE_TOP}/h), the truck the high tier (at least $${MEDIC_CAP}/h); steady $/h net):`);
  for (const p of h.problems) L.push(`  problem: ${p}`);
  for (const x of h.chains) {
    if (x.unpriced) { L.push(`  HAUL ${x.id}: not priced (${x.unpriced})`); continue; }
    L.push(`  HAUL ${x.id} (${x.kind} goods, ${x.label}, ${x.km} km a trip): ${x.rows.map((r) => `${r.rung} ${r.sacks} sacks $${r.perHour}/h`).join(", ")}`);
  }
  return L;
}
