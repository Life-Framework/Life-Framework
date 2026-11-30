// Pure helpers for validate-townboard-sign.mjs and its selftest.
//
// `LF_TownBoard.et` is the config-driven town map: it always draws the town cards and ignores
// `LF_SignComponent.m_sSignId`. A row that gives it any other sign id prints the town map where the
// author meant a notice or a price list (the lighthouse supply boards, the fuel depot board).
// The one id it may carry is `town_map`: the arrival quest step `sign.read:town_map` and
// `LF_Places.Find(PLACE_KIND, "town_map")` look the board up by it.

export const TOWNBOARD_PREFAB = "Prefabs/Props/Signs/LF_TownBoard.et";
export const TOWNBOARD_GUID = "EE587A113AF85FC5";
export const ALLOWED_SIGN_ID = "town_map";

const isTownBoardRef = (text) => text.includes(TOWNBOARD_PREFAB) || text.includes(TOWNBOARD_GUID);

// Entity or prefab-header lines in a .layer/.et that instantiate or inherit the town board, with
// the sign ids set inside that block. Returns [{ line, id }] for each wrong id (1-based line of the
// m_sSignId).
export function layerTownBoardSignIds(text) {
  const lines = text.split("\n");
  const bad = [];
  for (let i = 0; i < lines.length; i++) {
    const head = lines[i];
    if (!head.includes(":") || !isTownBoardRef(head) || !head.includes("{")) continue;
    let depth = 0;
    for (let j = i; j < lines.length; j++) {
      const l = lines[j];
      const m = /^\s*m_sSignId\s+"([^"]*)"/.exec(l);
      if (m && m[1] !== ALLOWED_SIGN_ID) bad.push({ line: j + 1, id: m[1] });
      for (const ch of l) {
        if (ch === "{") depth++;
        else if (ch === "}") depth--;
      }
      if (depth <= 0) {
        i = j;
        break;
      }
    }
  }
  return bad;
}

// Kit JSON rows: any object whose prefab is the town board and that sets m_sSignId anywhere under it.
export function kitTownBoardSignIds(json) {
  const bad = [];
  const sawId = (node, rowId, out) => {
    if (Array.isArray(node)) return node.forEach((n) => sawId(n, rowId, out));
    if (!node || typeof node !== "object") return;
    for (const [k, v] of Object.entries(node)) {
      if (k === "m_sSignId" && typeof v === "string") {
        const id = v.replace(/^"(.*)"$/, "$1");
        if (id !== ALLOWED_SIGN_ID) out.push({ row: rowId, id });
      } else sawId(v, rowId, out);
    }
  };
  const walk = (node) => {
    if (Array.isArray(node)) return node.forEach(walk);
    if (!node || typeof node !== "object") return;
    if (typeof node.prefab === "string" && isTownBoardRef(node.prefab)) sawId(node, node.id || node.name || "?", bad);
    for (const v of Object.values(node)) walk(v);
  };
  walk(json);
  return bad;
}
