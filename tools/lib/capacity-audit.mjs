// tools/lib/capacity-audit.mjs - the pure half of `tools\cli capacity-audit` (#5250): read a prefab's native
// storage through its ancestry, convert it to ore sacks, compare with the D9 ladder, check the vehicle order.
//
// Unit of a sack: the Sandbag prefab (the carry system's sandbag family), its own Weight and ItemVolume.
// Native sacks of one storage = min(floor(MaxCumulativeVolume / sack volume), floor(m_fMaxWeight / sack weight)).

// D9 ladder (docs/roadmap/scopes/work/experience-scope.md "Capacity ladder"). rank orders the vehicle classes.
export const TARGETS = {
  pockets: { sacks: 10, bed: 0 },
  "small-pack": { sacks: 10, bed: 0 },
  "large-pack": { sacks: 20, bed: 0 },
  car: { sacks: 4, bed: 0, rank: 1 },
  pickup: { sacks: 6, bed: 2, rank: 2 },
  van: { sacks: 8, bed: 6, rank: 3 },
  truck: { sacks: 16, bed: 12, rank: 4 },
  helicopter: { sacks: 4, bed: 0 },
};

export const PACK_CLASS = {
  Backpack_Kolobok: "small-pack",
  Backpack_Veshmeshok: "small-pack",
  Backpack_ALICE_Medium: "large-pack",
  Backpack_M70_Swiss: "large-pack",
};

// Vehicle folder -> capacity class, for a lot entry with no m_sCapacityClass.
export const FOLDER_CLASS = {
  T601: "car", V2101: "car", S105: "car", UAZ469: "pickup", UAZ452: "van", S1203: "van",
  Ural4320: "truck", M923A1: "truck", UH1H: "helicopter",
};

// Pure: a prefab's text -> { parent, comps: [{ cls, id, props: {key: value} }] } (the entity's own components).
export function parsePrefab(text) {
  const lines = text.split("\n");
  const head = /^\S+\s*:\s*"\{[0-9A-Fa-f]{16}\}([^"]+)"/.exec(lines[0]);
  const comps = [];
  let depth = 0;
  let inComps = false;
  let cur = null;
  for (let i = 0; i < lines.length; i++) {
    const l = lines[i].trim();
    if (!l) continue;
    if (l.endsWith("{")) {
      if (depth === 1 && l === "components {") inComps = true;
      else if (inComps && depth === 2) {
        const m = /^(\w+)\s*(?:"\{?([0-9A-Fa-f]+)\}?")?\s*\{$/.exec(l);
        cur = { cls: m ? m[1] : l, id: m && m[2] ? m[2].toUpperCase() : null, props: {} };
        comps.push(cur);
      }
      depth++;
      continue;
    }
    if (l === "}") {
      depth--;
      if (inComps && depth === 1) inComps = false;
      if (cur && depth === 2) cur = null;
      continue;
    }
    if (cur && depth === 3) {
      const m = /^(\w+)\s+(.+)$/.exec(l);
      if (m) cur.props[m[1]] = m[2];
    }
  }
  return { parent: head ? head[1] : null, comps };
}

// Pure: merge a root-first chain of parsed prefabs; a component is one thing by id, a later prop wins.
export function mergeComponents(chain) {
  const byKey = new Map();
  for (const p of chain) {
    for (const c of p.comps) {
      const key = c.id ?? c.cls;
      const have = byKey.get(key);
      if (have) Object.assign(have.props, c.props);
      else byKey.set(key, { cls: c.cls, id: c.id, props: { ...c.props } });
    }
  }
  return [...byKey.values()];
}

const num = (v) => {
  if (v === undefined || v === null || String(v).trim() === "") return null;
  const n = Number(String(v).trim());
  return Number.isFinite(n) ? n : null;
};

// Pure: every merged component that sets a storage limit -> { cls, volume, weight }.
export function storages(comps) {
  const out = [];
  for (const c of comps) {
    const volume = num(c.props.MaxCumulativeVolume);
    const weight = num(c.props.m_fMaxWeight);
    if (volume === null && weight === null) continue;
    out.push({ cls: c.cls, volume, weight });
  }
  return out;
}

// Pure: the item's own Weight and ItemVolume (nested in its attributes) from merged text of the chain.
export function itemPhys(texts) {
  let weight = null;
  let volume = null;
  for (const t of texts) {
    const w = /^\s*Weight\s+(\S+)/m.exec(t);
    const v = /^\s*ItemVolume\s+(\S+)/m.exec(t);
    if (w) weight = num(w[1]);
    if (v) volume = num(v[1]);
  }
  return { weight, volume };
}

// Pure: sacks one storage holds. A missing limit does not bound; no limit at all is 0.
export function sacksOf(st, sack) {
  const lim = [];
  if (st.volume !== null && sack.volume > 0) lim.push(Math.floor(st.volume / sack.volume));
  if (st.weight !== null && sack.weight > 0) lim.push(Math.floor(st.weight / sack.weight));
  return lim.length ? Math.min(...lim) : 0;
}

// Pure: vehicle rows whose class order is broken. A lower class out-carrying a higher one is a violation:
// the most any car/pickup row holds must not exceed the least any van/truck row holds (rows are
// { prefab, cls, sacks }). Classes with no rank (pockets, packs, helicopter) are not compared.
export function orderViolations(rows) {
  const ranked = rows.filter((r) => TARGETS[r.cls]?.rank);
  const out = [];
  for (const lo of ranked) {
    for (const hi of ranked) {
      if (TARGETS[lo.cls].rank < TARGETS[hi.cls].rank && lo.sacks > hi.sacks) {
        out.push(`${lo.cls} ${lo.name ?? lo.prefab} (${lo.sacks} sacks) out-carries ${hi.cls} ${hi.name ?? hi.prefab} (${hi.sacks} sacks)`);
      }
    }
  }
  return out;
}

// Pure: the markdown fixture.
export function renderMd({ rows, sack, violations, build }) {
  const L = [];
  L.push("# Capacity audit (written by `tools\\cli capacity-audit`, do not edit)");
  L.push("");
  L.push(`Native storage of every sold vehicle, pack and pocket, in ore sacks, beside the D9 ladder target (#5250, epic #4144).${build ? ` Game build ${build}.` : ""}`);
  L.push("");
  L.push(`One sack = the Sandbag prefab: weight ${sack.weight}, volume ${sack.volume}. Vanilla sacks = min(floor(MaxCumulativeVolume / ${sack.volume}), floor(m_fMaxWeight / ${sack.weight})) summed over the prefab's storage components; gap = vanilla - target. The cargo bed (units) is a separate LF component, so the bed column is the D9 target only.`);
  L.push("");
  L.push("| Class | Prefab | Volume | Weight | Vanilla sacks | D9 target | Gap | Bed target |");
  L.push("|---|---|---:|---:|---:|---:|---:|---:|");
  for (const r of rows) {
    const t = TARGETS[r.cls];
    const target = t ? t.sacks : null;
    const gap = target === null ? "-" : r.sacks - target;
    L.push(`| ${r.cls} | ${r.name ?? r.prefab} | ${r.volume ?? "-"} | ${r.weight ?? "-"} | ${r.sacks} | ${target ?? "-"} | ${gap} | ${t ? t.bed : "-"} |`);
  }
  L.push("");
  L.push("## Order check");
  L.push("");
  if (violations.length) {
    L.push(`${violations.length} violation(s): a lower vehicle class out-carries a higher one in vanilla storage.`);
    L.push("");
    for (const v of violations) L.push(`- ${v}`);
  } else L.push("Car <= pickup <= van <= truck holds for every sold prefab.");
  L.push("");
  return L.join("\n");
}
