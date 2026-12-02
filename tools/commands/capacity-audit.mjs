// tools\cli capacity-audit: the real native storage of every sold vehicle, pocket and pack, in ore sacks, beside
// the D9 ladder (#5250). Writes docs/balance/capacity-audit.md. Read-only on the game; needs the installed paks.
import { existsSync, mkdirSync, readFileSync, writeFileSync } from "node:fs";
import { dirname, join } from "node:path";
import { buildStamp } from "../lib/install-api.mjs";
import { gameVfs, readText } from "../lib/game-prefab.mjs";
import {
  FOLDER_CLASS, PACK_CLASS, itemPhys, mergeComponents, orderViolations, parsePrefab, renderMd, sacksOf, storages,
} from "../lib/capacity-audit.mjs";

export const help = "capacity-audit [--check]   native storage of every sold vehicle, pocket and pack in ore sacks vs the D9 ladder; writes docs/balance/capacity-audit.md (--check: fail when it is stale)";

const OUT = "docs/balance/capacity-audit.md";
const SACK = "Prefabs/Items/Resources/Sandbag.et";
const GUID_PATH = /"\{[0-9A-Fa-f]{16}\}([^"]+\.et)"/;

// The chain of prefab texts, root first (addon files first, then the game's paks).
function chainOf(root, vfs, path) {
  const texts = [];
  const seen = new Set();
  for (let p = path; p && !seen.has(p.toLowerCase()); ) {
    seen.add(p.toLowerCase());
    const t = readText(root, vfs, p);
    if (!t) {
      if (!texts.length) return null;
      break;
    }
    texts.unshift(t);
    p = parsePrefab(t).parent;
  }
  return texts;
}

function nativeOf(root, vfs, path, sack) {
  const texts = chainOf(root, vfs, path);
  if (!texts) return null;
  const sts = storages(mergeComponents(texts.map(parsePrefab)));
  return totals(sts, sack);
}

// Sacks come from the totals, so a component with no weight limit cannot inflate the count past what its
// siblings' weight allows.
function totals(sts, sack) {
  const volume = sts.reduce((a, s) => a + (s.volume ?? 0), 0) || null;
  const weight = sts.reduce((a, s) => a + (s.weight ?? 0), 0) || null;
  return { volume, weight, sacks: sacksOf({ volume, weight }, sack) };
}

// Blocks of `LF_VehiclePriceEntry` in a conf: [{ prefab, spawn, op, cls }].
function lotEntries(file) {
  const out = [];
  for (const blk of readFileSync(file, "utf8").split(/LF_VehiclePriceEntry\s+"\{/).slice(1)) {
    const get = (k) => new RegExp(`${k}\\s+"([^"]*)"`).exec(blk)?.[1] ?? null;
    const ref = (k) => GUID_PATH.exec(new RegExp(`${k}\\s+"[^\\n]*`).exec(blk)?.[0] ?? "")?.[1] ?? null;
    out.push({ prefab: ref("m_Prefab"), spawn: ref("m_SpawnPrefab"), op: get("m_sOp") ?? "add", cls: get("m_sCapacityClass") });
  }
  return out.filter((e) => e.prefab);
}

const folderOf = (p) => p.split("/").slice(-2, -1)[0];
const leafOf = (p) => p.split("/").pop().replace(/\.et$/i, "");

export async function main(args) {
  const root = process.cwd();
  const vfs = await gameVfs().catch((e) => {
    console.error(`capacity-audit: the game's paks cannot be read: ${e.message}`);
    return null;
  });
  if (!vfs) return 1;
  const stext = chainOf(root, vfs, SACK);
  const sack = stext ? itemPhys(stext) : null;
  if (!sack || !sack.weight || !sack.volume) {
    console.error(`capacity-audit: no Weight/ItemVolume on ${SACK}`);
    return 1;
  }

  const rows = [];
  const add = (cls, prefab, label) => {
    const n = nativeOf(root, vfs, prefab, sack);
    if (!n) {
      console.error(`capacity-audit: cannot resolve ${prefab} (${label})`);
      return;
    }
    rows.push({ cls, prefab, name: leafOf(prefab), ...n });
  };

  // Pockets: the vanilla character's own storage (the addon modded base only adds the hand slot).
  const chPath = "Prefabs/Characters/Core/Character_Base.et";
  const vanillaChar = vfs.exists(chPath) ? vfs.readTextFile(chPath) : null;
  const pk = vanillaChar ? storages(mergeComponents([parsePrefab(vanillaChar)])) : [];
  rows.push({
    cls: "pockets", prefab: chPath, name: "Character_Base (vanilla)",
    ...totals(pk, sack),
  });

  // Vehicles: core lots, then the pack overlay (add / patch / remove by m_Prefab).
  const lots = new Map();
  const lotFiles = ["addons/LifeFramework/Configs/Vehicles/LF_VehiclePrices.conf", "addons/LF_Everon1989/Configs/Vehicles/LF_VehiclePrices_Everon1989.conf"];
  for (const f of lotFiles) {
    if (!existsSync(join(root, f))) continue;
    for (const e of lotEntries(join(root, f))) {
      const key = e.prefab.toLowerCase();
      if (e.op === "remove") lots.delete(key);
      else lots.set(key, { ...(lots.get(key) ?? {}), ...Object.fromEntries(Object.entries(e).filter(([, v]) => v !== null)) });
    }
  }
  for (const e of lots.values()) {
    const cls = e.cls ?? FOLDER_CLASS[folderOf(e.prefab)] ?? "other";
    add(cls, e.spawn ?? e.prefab, "lot");
  }
  // The helicopter has no lot yet (Chapter F): audited so the ladder row has a measured side.
  add("helicopter", "Prefabs/Vehicles/Helicopters/UH1H/UH1H_civ_base.et", "unsold, D9 row");

  // Clothing and packs on sale: every catalogue prefab that carries storage.
  const cats = ["Clothing", "Packs"].map((n) => join(root, `addons/LF_Everon1989/Configs/Catalogue/LF_Catalogue_${n}_Everon1989.conf`));
  const seenCloth = new Set();
  for (const cat of cats.filter((f) => existsSync(f))) {
    for (const m of readFileSync(cat, "utf8").matchAll(/m_Prefab\s+"\{[0-9A-Fa-f]{16}\}([^"]+\.et)"/g)) {
      if (seenCloth.has(m[1])) continue;
      seenCloth.add(m[1]);
      const n = nativeOf(root, vfs, m[1], sack);
      const cls = PACK_CLASS[leafOf(m[1])] ?? "other";
      if (!n || (cls === "other" && n.sacks < 1)) continue; // pockets under one sack are not a carry option
      rows.push({ cls, prefab: m[1], name: leafOf(m[1]), ...n });
    }
  }
  const clsOrder = ["pockets", "small-pack", "large-pack", "car", "pickup", "van", "truck", "helicopter", "other"];
  rows.sort((a, b) => clsOrder.indexOf(a.cls) - clsOrder.indexOf(b.cls) || a.name.localeCompare(b.name));

  const md = renderMd({ rows, sack, violations: orderViolations(rows), build: buildStamp().buildid });
  const out = join(root, OUT);
  if (args.includes("--check")) {
    const have = existsSync(out) ? readFileSync(out, "utf8") : "";
    if (have !== md) {
      console.error(`capacity-audit: ${OUT} is stale; run tools\\cli capacity-audit`);
      return 1;
    }
    return 0;
  }
  mkdirSync(dirname(out), { recursive: true });
  writeFileSync(out, md);
  const v = orderViolations(rows);
  console.log(`capacity-audit: ${rows.length} rows -> ${OUT}; order violations: ${v.length}`);
  for (const x of v.slice(0, 8)) console.log(`  ${x}`);
  return 0;
}
