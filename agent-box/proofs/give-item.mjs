import { arrive, clientBox, parseState, sessionDir } from "../session.mjs";

// #5318: "Give item" between two real players reaches the receiver's own client. On a running
// `up --clients 2` session, client 1 (A) is granted an item, holds it, stands at client 2 (B) and gives it. B's client must
// list it within a few seconds (`hold` finds it), and A's client must no longer carry it. Runs for a house key and for a
// lockpick (a non-key small item). Before the fix B's `hold` read `not_carried` until a rejoin.
const ITEMS = [
  { name: "HouseKeyItem", prefab: "{3735389521255DBE}Prefabs/Items/HouseKeyItem.et" },
  { name: "LF_Lockpick", prefab: "{6B1D3F5A92C47E08}Prefabs/Items/Fence/LF_Lockpick.et" },
];
const B_BUDGET_MS = 5000;

async function runGiveItem() {
  const h = await import("../harness.mjs");
  const dir = sessionDir();
  const on = (n, spec, timeout) => {
    h.setBoxes([clientBox(dir, n)]);
    const r = h.sendCommand(spec, timeout);
    console.log(`client ${n}: ${r.line.replace(/^\d+ /, "")} -> ${r.status} ${String(r.detail).slice(0, 200)}`);
    return r;
  };
  const wait = (ms) => Atomics.wait(new Int32Array(new SharedArrayBuffer(4)), 0, 0, ms);
  const fails = [];
  const step = (name, ok, detail) => {
    console.log(`${ok ? "PASS" : "FAIL"}  ${name}: ${detail}`);
    if (!ok) fails.push(name);
    return ok;
  };

  for (const n of [1, 2]) arrive(on, n, wait);
  wait(6000);
  const idB = Number(parseState(on(2, { verb: "state" }, 10000).detail).player);
  if (!step("two players", Number.isFinite(idB) && idB > 0, `B player=${idB}`)) return 1;

  for (const item of ITEMS) {
    step(`B carries no ${item.name} yet`, on(2, { verb: "hold", item: item.name }, 10000).status !== "ok", "before the give");
    on(1, { verb: "itemgive", prefab: item.prefab }, 10000);
    wait(1500);
    const held = on(1, { verb: "hold", item: item.name }, 10000);
    step(`A holds ${item.name}`, held.status === "ok", held.detail);
    wait(1500);
    on(1, { verb: "stand", entityName: `Player${idB}` });
    wait(2500);
    const give = on(1, { verb: "use", className: "LF_GiveItemAction", entityName: `Player${idB}` }, 10000);
    const t0 = Date.now();
    let got = on(2, { verb: "hold", item: item.name }, 10000);
    while (got.status !== "ok" && Date.now() - t0 < B_BUDGET_MS) {
      wait(400);
      got = on(2, { verb: "hold", item: item.name }, 10000);
    }
    const ms = Date.now() - t0;
    step(`B's client holds the given ${item.name}`, give.status === "ok" && got.status === "ok", `use ${give.status}; hold ${got.status} after ${ms} ms`);
    wait(1500);
    const left = on(1, { verb: "hold", item: item.name }, 10000);
    step(`A's client no longer carries ${item.name}`, left.status !== "ok", `hold ${left.status} ${left.detail}`);
  }
  console.log(`SUMMARY give-item ${fails.length ? "fail" : "ok"} ${fails.length} failure(s)${fails.length ? ": " + fails.join("; ") : ""}`);
  return fails.length ? 1 : 0;
}

export default { name: "give-item", usage: "give-item   (up --clients 2; gives a held house key and a lockpick from client 1 to client 2)", run: () => runGiveItem() };
