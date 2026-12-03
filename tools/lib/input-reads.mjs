// Which world and pack data a check reads without declaring it (tools/validation/validate-check-input-reads.mjs).
// Incremental `validate` skips a check whose declared `inputs:` are unchanged (docs/worktrees.md "Incremental validate").
// On 2026-12-03 two island-polish PRs (#6509 a robbable store safe in Place_levie_shop.layer, #6519 the Montignac pub)
// passed GitHub's validate and turned main red in economy-limits-selftest and economy-crime-selftest: the first never
// listed the main-world layers it counts store safes in; the second listed them on a header line the parser dropped.
// This reads the path literals in a check's import closure and reports each one in a watched family (the Everon
// layers, the pack Market and Crime confs, the town kits) that no declared glob covers.
import { existsSync, readFileSync } from "node:fs";
import { importClosure } from "./import-closure.mjs";
import { globToRegExp, parseInputs } from "./validate-incremental.mjs";

// A literal path in a family is read data when it names one of these folders or files.
export const WATCHED = /(?:Worlds\/MainWorld\/[^"'`]*_Layers|\/Configs\/(?:Market|Crime)\b|tools\/town\/kits)/;
// The files whose path literals are reads: the economy libs and command (a check's own scratch fixtures are not).
export const ECONOMY_OWNER = /^tools\/(?:lib\/economy[^/]*|commands\/economy)\.mjs$/;
// A repo path written as a string: addons/..., tools/town/..., server/...
const LITERAL = /["'`]((?:addons|tools\/town|server)\/[A-Za-z0-9_./{}-]*)["'`]/g;
// A folder literal is read as every file in it; try the file types the pack keeps there.
const SAMPLES = ["x.layer", "x.conf", "x.et", "x.json", "x.c"];

/** Repo path literals (no wildcard, no template hole) in `text` that fall in a watched family. */
export function watchedLiterals(text) {
  const out = new Set();
  for (const m of text.matchAll(LITERAL)) {
    const lit = m[1];
    if (lit.includes("{") || !WATCHED.test(lit)) continue;
    out.add(lit.replace(/\/$/, ""));
  }
  return [...out].sort();
}

/** Does a declared glob cover the literal (a file) or something inside it (a folder)? */
export function covers(globs, lit) {
  const res = globs.map((g) => globToRegExp(g));
  const isFile = /\.[A-Za-z0-9]+$/.test(lit);
  const candidates = isFile ? [lit] : SAMPLES.map((s) => `${lit}/${s}`);
  return res.some((r) => candidates.some((c) => r.test(c)));
}

/**
 * The watched literals in the import closure of `rel` (a .mjs check) that its header does not cover: [{ file, literal }].
 * A check that declares `always` or no header runs every time and reads nothing undeclared.
 */
export function undeclaredReads(root, rel, cache = new Map()) {
  const full = `${root}/${rel}`;
  if (!existsSync(full)) return [];
  const declared = parseInputs(readFileSync(full, "utf8"));
  if (!declared) return [];
  const globs = declared.filter((g) => g !== "imports" && !/^ttl=/.test(g));
  const closure = new Set(importClosure(root, rel, cache));
  // Only an economy check is held to this: it reads the pack's money rows through the libs above.
  if (!/^tools\/validation\/economy-/.test(rel) && ![...closure].some((f) => ECONOMY_OWNER.test(f))) return [];
  const missing = [];
  for (const file of closure) {
    if (!ECONOMY_OWNER.test(file) && file !== rel) continue;
    for (const literal of watchedLiterals(readFileSync(`${root}/${file}`, "utf8"))) {
      if (!covers(globs, literal)) missing.push({ file, literal });
    }
  }
  return missing;
}
