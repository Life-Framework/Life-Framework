import { arrive, clientBox, sessionDir } from "../session.mjs";

// #6305 follow-up: does the chat panel draw for a real player? On a running `up --profile full --clients 2` session
// (island or DebugWorld): both clients arrive, client 1 sends a Global line through the real send path (`chat` verb),
// client 2 must show it in its chat history without touching a key, then client 1 presses the chat key and its input
// line must draw. `chatstate` (LF_HarnessChat.c) reads each panel: open, shown (root and every parent visible), the
// edit line and history opacity, and the visible history lines. Pictures `<name>_b_received`, `<name>_a_open`.
//   node agent-box/session.mjs up --mission island --profile full --clients 2 --wait
//   node agent-box/session.mjs chat-show [--name chat_before] [--clients 1] [--selftest]
// With --clients 1 the second-client beat is skipped (client 1 reads its own line).

// Pure: "panels=1 | open=0 shown=1 edit=0 history=1 lines=2" -> { panels, list: [{ open, shown, edit, history, lines }] }.
export function parseChatState(detail) {
  const text = String(detail ?? "");
  const head = /panels=(\d+)/.exec(text);
  if (!head) return null;
  const list = [];
  for (const m of text.matchAll(/open=(\d) shown=(\d) edit=(-?[\d.]+) history=(-?[\d.]+) lines=(\d+)/g)) {
    list.push({ open: m[1] === "1", shown: m[2] === "1", edit: Number(m[3]), history: Number(m[4]), lines: Number(m[5]) });
  }
  // The drawn texts of every chat panel widget (`  name='text' a=<opacity>`), and how many panel widgets exist.
  const widgets = [...text.matchAll(/ shown=\d opacity=/g)].length;
  const texts = [...text.matchAll(/ (\w+)='([^']*)' a=/g)].map((m) => ({ name: m[1], text: m[2] }));
  return { panels: Number(head[1]), list, widgets, texts };
}

// Layout placeholder strings: drawn, they mean an uninitialised second chat panel (#6305 follow-up: a stale
// ChatHud.layout copy put two ChatPanel overlays in the chat slot).
const PLACEHOLDERS = ["Text widget", "Warning Text"];

// Pure: what is wrong with how the chat draws, as messages; [] when it is one panel with no placeholder text.
export function chatProblems(state) {
  const out = [];
  if (!state) return ["no chat state"];
  const drawn = Math.max(state.panels, state.widgets);
  if (drawn > 1) out.push(`${drawn} chat panels in the HUD (one expected)`);
  for (const t of state.texts) if (PLACEHOLDERS.includes(t.text)) out.push(`placeholder text drawn: ${t.name}='${t.text}'`);
  return out;
}

// Pure: the first panel a player can see, or null.
export function shownPanel(state) {
  return state?.list.find((p) => p.shown) ?? null;
}

export function selftest() {
  const f = [];
  const s = parseChatState("panels=1 | open=1 shown=1 edit=0.85 history=1 lines=3");
  if (!s || s.panels !== 1 || s.list.length !== 1) f.push("one panel is read");
  if (!s || !s.list[0].open || !s.list[0].shown || s.list[0].edit !== 0.85 || s.list[0].lines !== 3) f.push("panel fields are read");
  const hidden = parseChatState("panels=1 | open=1 shown=0 edit=1 history=1 lines=0");
  if (shownPanel(hidden) !== null) f.push("a hidden panel is not shown");
  if (parseChatState("error no_chat_manager") !== null) f.push("an error reads nothing");
  const none = parseChatState("panels=0");
  if (!none || none.panels !== 0 || shownPanel(none) !== null) f.push("no panels reads as none shown");
  const dup = parseChatState("panels=2 | open=0 shown=1 edit=0 history=1 lines=1 | open=0 shown=1 edit=0 history=1 lines=1 || widgets=2 || ChatPanel shown=1 opacity=1 parent=Chat ||   m_MessageText='Text widget' a=1");
  if (chatProblems(dup).length !== 2) f.push("two panels and a placeholder are two problems");
  const one = parseChatState("panels=1 | open=0 shown=1 edit=0 history=1 lines=1 || widgets=1 || ChatPanel shown=1 opacity=1 parent=Chat ||   m_MessageText='Ada: hi' a=1");
  if (chatProblems(one).length !== 0) f.push("one panel with real text is clean");
  return f;
}

async function run(args) {
  if (args.includes("--selftest")) {
    const f = selftest();
    for (const x of f) console.log(`SELFTEST FAIL ${x}`);
    console.log(f.length ? "chat-show selftest: FAIL" : "chat-show selftest: PASS");
    return f.length ? 1 : 0;
  }
  const h = await import("../harness.mjs");
  const dir = sessionDir();
  const on = (n, spec, timeout) => {
    h.setBoxes([clientBox(dir, n)]);
    const r = h.sendCommand(spec, timeout);
    console.log(`client ${n}: ${r.line.replace(/^\d+ /, "")} -> ${r.status} ${r.detail}`);
    return r;
  };
  const wait = (ms) => Atomics.wait(new Int32Array(new SharedArrayBuffer(4)), 0, 0, ms);
  const at = args.indexOf("--name");
  const name = at >= 0 && args[at + 1] ? args[at + 1] : "chat";
  const ci = args.indexOf("--clients");
  const clients = ci >= 0 ? Number(args[ci + 1]) : 2;
  const reader = clients >= 2 ? 2 : 1;
  const state = (n) => parseChatState(on(n, { verb: "chatstate", words: [] }, 10000).detail);
  const fails = [];

  for (let n = 1; n <= clients; n++) arrive(on, n, wait);
  wait(6000);
  for (let n = 1; n <= clients; n++) state(n);

  // Client 1 says something on Global; the reader shows it with no key pressed.
  const line = "Hello from client one, anyone at the square?";
  const sent = on(1, { verb: "chat", channel: "global", text: line }, 10000);
  if (sent.status !== "ok") fails.push(`chat send returned ${sent.status} ${sent.detail}`);
  wait(1500);
  const got = state(reader);
  on(reader, { verb: "capture", mode: "ui", name: `${name}_b_received` }, 25000);
  const seen = shownPanel(got);
  for (const p of chatProblems(got)) fails.push(`client ${reader}: ${p}`);
  if (!seen) fails.push(`client ${reader}: no chat panel is shown after a Global line arrived`);
  else if (seen.lines < 1 || seen.history <= 0) fails.push(`client ${reader}: the chat panel shows no history line (lines=${seen.lines} history=${seen.history})`);

  // Client 1 presses the chat key: the input line draws.
  on(1, { verb: "input", action: "ChatToggle" });
  wait(1200);
  const open = state(1);
  on(1, { verb: "capture", mode: "ui", name: `${name}_a_open` }, 25000);
  const typing = open?.list.find((p) => p.open) ?? null;
  if (!typing) fails.push("client 1: the chat key opened no panel");
  else if (!typing.shown) fails.push("client 1: the chat panel is open but hidden (shown=0), so the input line never draws");
  else if (typing.edit <= 0) fails.push(`client 1: the input line is transparent (edit=${typing.edit})`);
  on(1, { verb: "input", action: "ChatEscape" });

  for (const f of fails) console.log(`FAIL  ${f}`);
  console.log(fails.length ? "chat-show: FAIL" : "chat-show: PASS");
  return fails.length ? 1 : 0;
}

export default {
  name: "chat-show",
  usage: "chat-show [--name <shot prefix>] [--clients 1|2] [--selftest]",
  run: (ctx) => run(ctx?.args ?? []),
};
