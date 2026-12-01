// Writes the child prefabs of the prison coverall, one per booking number (spec.json "variants", #5662):
//   Prefabs/Characters/Uniforms/LF/PrisonCoverall_<number>.et   inherits PrisonCoverall.et, wears the variant's
//   texture (PrisonCoverall_Worn_<number>.emat, built by `tools\cli asset run prison-coverall --only import`) and
//   carries that number in LF_PrisonNumberComponent.m_iPrintedNumber, so the number on the chest and the number the
//   booking reports are one value.
//   node tools/assets/prison-coverall/variants.mjs            (same bytes every run; GUIDs are kept once drawn)
//   node tools/assets/prison-coverall/variants.mjs --check    prints the pack conf's m_aOutfitVariants block to stdout
// The base PrisonCoverall.et is hand-edited since #5662 (the number component, the hover): never run the asset
// pipeline's `prefab` stage over it.
import { existsSync, mkdirSync, readFileSync, writeFileSync } from "node:fs";
import { dirname, join, resolve } from "node:path";
import { fileURLToPath } from "node:url";
import { readGuid, freshGuid } from "../pipeline/meta.mjs";
import { guidsInUse } from "../pipeline/addon.mjs";
import { resourceMeta } from "../pipeline/prefab.mjs";

const HERE = dirname(fileURLToPath(import.meta.url));
const ROOT = resolve(HERE, "..", "..", "..");
const PACK = join(ROOT, "addons", "LF_Everon1989");
export const BASE_PREFAB = "{7A480CA08C3CE1BC}Prefabs/Characters/Uniforms/LF/PrisonCoverall.et";
const BASE_ID = "5104869D194C6243"; // the vanilla coverall's entity id, as in the base prefab
const NUMBER_COMPONENT = "{A9B73320F2A5D6CB}"; // LF_PrisonNumberComponent on the base prefab
const CLOTH_COMPONENT = "{5104869D194C627A}"; // BaseLoadoutClothComponent, the vanilla one's GUID

export const variantPrefabPath = (id) => `Prefabs/Characters/Uniforms/LF/PrisonCoverall_${id}.et`;
const ematPath = (id) => `Assets/Characters/Uniforms/LF/PrisonCoverall/Data/PrisonCoverall_Worn_${id}.emat`;

// The prefab text of one variant. Pure.
export function variantPrefab(id, ematRef) {
  return [
    `GameEntity : "${BASE_PREFAB}" {`,
    ` ID "${BASE_ID}"`,
    " components {",
    `  LF_PrisonNumberComponent "${NUMBER_COMPONENT}" {`,
    `   m_iPrintedNumber ${Number(id)}`,
    "  }",
    `  BaseLoadoutClothComponent "${CLOTH_COMPONENT}" {`,
    "   WornMaterialsOverride {",
    `    "${ematRef}"`,
    "   }",
    "  }",
    " }",
    "}",
    "",
  ].join("\n");
}

// The pack conf block listing every variant prefab. Pure.
export function variantListText(refs) {
  return [" m_aOutfitVariants {", ...refs.map((r) => `  "${r}"`), " }"].join("\n") + "\n";
}

export function writeVariants() {
  const spec = JSON.parse(readFileSync(join(HERE, "spec.json"), "utf8"));
  const used = guidsInUse(ROOT);
  const refs = [];
  for (const v of spec.variants || []) {
    const emat = ematPath(v.id);
    const ematGuid = readGuid(join(PACK, emat + ".meta"));
    if (!ematGuid) throw new Error(`no ${emat}.meta: run \`tools\\cli asset run prison-coverall --only import --addon LF_Everon1989\` first`);
    const res = variantPrefabPath(v.id);
    const file = join(PACK, res);
    const guid = readGuid(file + ".meta") || freshGuid(used);
    mkdirSync(dirname(file), { recursive: true });
    writeFileSync(file, variantPrefab(v.id, `{${ematGuid}}${emat}`));
    if (!existsSync(file + ".meta")) writeFileSync(file + ".meta", resourceMeta(res, guid, "EntityTemplateResourceClass"));
    refs.push(`{${guid}}${res}`);
  }
  return refs;
}

if (process.argv[1] && resolve(process.argv[1]) === fileURLToPath(import.meta.url)) {
  const refs = writeVariants();
  console.log(`wrote ${refs.length} variant prefab(s)`);
  if (process.argv.includes("--check")) process.stdout.write(variantListText(refs));
}
