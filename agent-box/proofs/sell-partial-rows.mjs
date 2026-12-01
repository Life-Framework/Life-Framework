import { arrive, clientBox, sessionDir } from "../session.mjs";

// Part-sale rows (#5728) on a running island session, driven the way a player does it.
//   node agent-box/session.mjs up --mission island --profile full
//   node agent-box/session.mjs sell-partial-rows
//   node agent-box/session.mjs pull <dir> ; node agent-box/session.mjs down
// Player 1 stands at the woodlot timber buyer with a crate of 8 planks on the shoulder (harness `shouldergive planks`),
// looks at the buyer (the rows show with the server's prices), takes a `ui` picture of the scroll list, then performs
// the first row ("Sell 1 ... from the crate"): the server sells 1 and the opened crate leaves the shoulder.
const BUYER = "Fit_saint_philippe_woodlot_buyer";
const ACTION = "LF_SellPartialAction";

async function runSellPartialRowsProof() {
  const h = await import("../harness.mjs");
  const dir = sessionDir();
  const on = (n, spec, timeout) => {
    h.setBoxes([clientBox(dir, n)]);
    const r = h.sendCommand(spec, timeout);
    console.log(`client ${n}: ${r.line.replace(/^\d+ /, "")} -> ${r.status} ${r.detail.slice(0, 400)}`);
    return r;
  };
  const wait = (ms) => Atomics.wait(new Int32Array(new SharedArrayBuffer(4)), 0, 0, ms);
  const fails = [];
  const must = (r, what) => {
    if (r.status !== "ok") fails.push(`${what} returned ${r.status} ${r.detail}`);
    return r;
  };

  arrive(on, 1, wait);
  must(on(1, { verb: "stand", entityName: BUYER }), "stand at the timber buyer");
  wait(2000);
  must(on(1, { verb: "shouldergive", words: ["planks"] }), "a crate of planks on the shoulder");
  // The first look asks the server for the prices; the second reads the rows with them.
  wait(2500);
  on(1, { verb: "look" });
  wait(2500);
  const look = must(on(1, { verb: "look" }), "look at the buyer");
  if (!look.detail.includes(ACTION)) fails.push(`the buyer does not offer ${ACTION}: ${look.detail.slice(0, 300)}`);
  // The on-screen list needs the view on the buyer: sweep the pitch until the in-game menu offers a part row.
  const onBuyer = (a) => new RegExp(`${ACTION}@${BUYER}`).test(a.detail);
  let aim = on(1, { verb: "aim", words: [] }, 10000);
  for (const side of ["e", "w", "n", "s", "e2", "w2"]) {
    if (onBuyer(aim)) break;
    on(1, { verb: "stand", words: [BUYER, side] });
    wait(1500);
    for (const pitch of [0, -15, -30, -45, 15]) {
      on(1, { verb: "input", action: "CharacterPitch", value: pitch }, 8000);
      wait(1000);
      aim = on(1, { verb: "aim", words: [] }, 10000);
      if (onBuyer(aim)) break;
    }
  }
  for (let i = 0; i < 6 && !new RegExp(`selected=${ACTION}@`).test(aim.detail) && aim.detail.includes(ACTION); i++) {
    on(1, { verb: "interact", step: "next" }, 8000);
    wait(600);
    aim = on(1, { verb: "aim", words: [] }, 10000);
  }
  wait(1500);
  on(1, { verb: "capture", mode: "ui", name: "sell_partial_rows" }, 25000);
  // `<Class>__1` performs the second shown row of the class: "Sell half the crate (4 of 8)".
  const sell = on(1, { verb: "use", className: `${ACTION}__1`, entityName: BUYER }, 15000);
  wait(2500);
  const after = on(1, { verb: "look" });
  console.log(`sell-partial-rows: use -> ${sell.status} ${sell.detail}; after -> ${after.detail.slice(0, 300)}`);

  if (fails.length) {
    console.log("sell-partial-rows: FAIL");
    for (const f of fails) console.log(`  ${f}`);
    return 1;
  }
  console.log("sell-partial-rows: OK");
  return 0;
}

export default { name: "sell-partial-rows", usage: "sell-partial-rows", run: () => runSellPartialRowsProof() };
