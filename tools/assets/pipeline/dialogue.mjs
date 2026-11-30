// tools\cli asset dialogue <npc>: one NPC's conversation from a data file to voiced lines in the addon.
// Playbook: docs/asset-pipeline/dialogue.md. Design and findings: docs/architecture/npc-dialogue.md.
//
//   asset dialogue <npc> [--dry-run] [--force <line>|all]     asset dialogue status
//
// A dialogue.json with "patches": "<core npc>" is a pack's patch of that core dialogue (#957):
// dialogue-patch.mjs. Without a "voice" it is text only (no ElevenLabs call, no budget); with one the pack
// owns the recordings: this stage writes the wavs, the audio project and the patch conf into the pack.
// A dialogue.json with "text_only": true is a conversation with no voice at all (the neutral core clerk):
// no recordings, a caption for reading time on every line.
// The source is tools/assets/dialogue/<npc>/dialogue.json (tracked). For every line the stage
//   1. generates speech with ElevenLabs (paid per character, capped by the spec's budget_chars),
//   2. trims, normalises and converts it to the engine format with ffmpeg (mono 44.1 kHz 16-bit),
//   3. writes the .wav, its .meta, the NPC's audio project (.acp) and the mouth envelope,
//   4. writes the dialogue config (.conf) and the caption keys in the string table.
// A line is regenerated only when its text or voice changed: its hash is kept in the tracked
// tools/assets/dialogue/<npc>/elevenlabs.json, so a fresh worktree pays nothing for a line that is
// already in the addon. Raw downloads are kept in tmp/assets/dialogue/<npc>/ by hash, so a run
// that died after paying resumes from the download.
import { createHash } from "node:crypto";
import { existsSync, mkdirSync, readFileSync, readdirSync, unlinkSync, writeFileSync } from "node:fs";
import { dirname, join, resolve } from "node:path";
import { fileURLToPath } from "node:url";
import { spawnSync } from "node:child_process";
import * as eleven from "./elevenlabs.mjs";
import * as piper from "./piper.mjs";
import { freshGuid, readGuid } from "./meta.mjs";
import { CORE, addonFlag, addonOf, addonProblems, assertBoundary, guidsInUse, isCore, stringTable, withAddon } from "./addon.mjs";
import { acpText as soundAcpText } from "./sound.mjs";

const ROOT = resolve(dirname(fileURLToPath(import.meta.url)), "..", "..", "..");
// The addon a dialogue writes into: the spec's `addon`, or `--addon` (#971); the core by default.
const ADDON = (spec) => `addons/${addonOf(spec)}`;
export const MAX_OPTIONS = 4; // the screen has four rows and the keys 1 to 4
export const MAX_BUDGET = 6000; // characters one NPC may ever cost
export const ENVELOPE_MS = 50;

export const specFile = (root, id) => join(root, "tools", "assets", "dialogue", id, "dialogue.json");
export const provenanceFile = (root, id) => join(root, "tools", "assets", "dialogue", id, "elevenlabs.json");
export const cacheDir = (root, id) => join(root, "tmp", "assets", "dialogue", id);

const pascal = (s) => s.split(/[^A-Za-z0-9]+/).filter(Boolean).map((p) => p[0].toUpperCase() + p.slice(1)).join("");
export const lineKey = (spec, id) => `LF-Dialogue_${spec.name}_${pascal(id)}`;
export const replyKey = (spec, id) => `LF-Dialogue_${spec.name}_Say${pascal(id)}`;
export const eventName = (spec, id) => `SOUND_DLG_${spec.id}_${id}`.toUpperCase().replace(/[^A-Z0-9_]/g, "_");
export const soundDir = (spec) => `Sounds/Dialogue/${spec.id}`;
export const wavRes = (spec, id) => `${soundDir(spec)}/${spec.id}_${id}.wav`;
export const acpRes = (spec) => `${soundDir(spec)}/Dialogue_${spec.id}.acp`;
export const confRes = (spec) => `Configs/Dialogue/LF_Dialogue_${spec.name}.conf`;

// What the voice is asked to say: `say` when the line has one (the caption `text` with eleven_v3
// audio tags such as [panicked] added), else the caption itself.
export const voicedText = (line) => (line.say || line.text || "").trim();
// `say` with its [audio tags] removed: what must read the same as the caption.
export const untagged = (say) => say.replace(/\[[a-z][a-z ,'-]*\]/g, " ").replace(/\s+/g, " ").trim();

// A term placeholder in caption text: {police}, {Town}, {currency:sym} (tools/lib/terms.mjs).
export const TERM_PLACEHOLDER = /\{[A-Za-z][A-Za-z0-9]*(?::[a-z0-9]+)?\}/g;

// The voice a line is made with: its own (a Piper line in an ElevenLabs dialogue, #1959) else the spec's.
export const lineVoice = (spec, line) => line?.voice || spec.voice;

export function lineHash(voice, text) {
  if (piper.isPiper(voice)) return createHash("sha1").update(JSON.stringify([voice.engine, voice.id, voice.length_scale ?? 1, text])).digest("hex").slice(0, 16);
  const parts = [voice.id, voice.model || eleven.DEFAULT_MODEL, voice.settings || null, text];
  if (voice.fx) parts.push(voice.fx); // only when set: every older line keeps its hash
  return createHash("sha1").update(JSON.stringify(parts)).digest("hex").slice(0, 16);
}

// A stable 16-hex id for an object inside a generated file, so a rerun does not churn them.
export const stableGuid = (...parts) => createHash("sha1").update(parts.join("|")).digest("hex").slice(0, 16).toUpperCase();

export function loadSpec(root, id) {
  const file = specFile(root, id);
  if (!existsSync(file)) throw new Error(`no dialogue at ${file} (docs/asset-pipeline/dialogue.md "A new NPC")`);
  const raw = JSON.parse(readFileSync(file, "utf8"));
  // A patch may copy the reply list of a node only the core has; runPatch expands it against the core.
  return raw.patches ? raw : expand(raw);
}

// "options_from": "<node>" on a node copies that node's options, so a hub is written once.
export function expand(spec, base = []) {
  for (const n of spec.nodes || []) {
    if (!n.options_from) continue;
    const from = spec.nodes.find((x) => x.id === n.options_from) || base.find((x) => x.id === n.options_from);
    if (!from) throw new Error(`node ${n.id}: options_from '${n.options_from}' does not exist`);
    n.options = (from.options || []).map((o) => ({ ...o }));
  }
  return spec;
}

export function loadProvenance(root, id) {
  const file = provenanceFile(root, id);
  return existsSync(file) ? JSON.parse(readFileSync(file, "utf8")) : { id, service: "ElevenLabs text-to-speech", lines: {} };
}

// A line's own voice is Piper only (the dialogue's voice stays the one that speaks the rest).
export function lineVoiceProblems(id, voice) {
  if (!piper.isPiper(voice)) return [`line ${id}: a line's own voice must be {"engine": "piper", "id": "en_US-ljspeech-high"}; a different ElevenLabs voice for one line is not supported`];
  return piper.voiceProblems(voice, `line ${id} voice`);
}

// The voice and the character budget of a spec that records its lines (a full dialogue or a voiced pack patch).
export function voiceProblems(spec) {
  const out = [];
  if (!spec.voice?.id) out.push("voice.id is missing (docs/asset-pipeline/dialogue.md \"Voices\")");
  out.push(...piper.voiceProblems(spec.voice));
  out.push(...fxProblems(spec.voice));
  for (const [lineId, line] of Object.entries(spec.lines || {})) if (line.voice) out.push(...lineVoiceProblems(lineId, line.voice));
  if (!(spec.budget_chars > 0 && spec.budget_chars <= MAX_BUDGET)) out.push(`budget_chars must be 1 to ${MAX_BUDGET}`);
  return out;
}

// What is wrong with a line's `say` (the text sent to the voice with [audio tags]); nothing when it has none.
export function sayProblems(id, line) {
  const out = [];
  if (line.say === undefined) return out;
  const text = (line.text || "").trim();
  const say = String(line.say).trim();
  if (/[<>{}%]|#[A-Z]/.test(say)) out.push(`line ${id}: say has markup other than [audio tags]`);
  if (untagged(say) !== text.replace(/\s+/g, " ")) out.push(`line ${id}: say without its [audio tags] must read exactly as text (the caption)`);
  if (!/\[[a-z]/.test(say)) out.push(`line ${id}: say adds no [audio tag]; drop it and keep text`);
  if (say.length > 400) out.push(`line ${id}: say must be at most 400 characters`);
  return out;
}

// The lines a spec speaks: all of them, but for the ones a pack patch removes.
export const spokenLines = (spec) => Object.fromEntries(Object.entries(spec.lines || {}).filter(([, l]) => l.op !== "remove"));

// Everything wrong with a dialogue file, as a list. `strings` maps existing string ids to text.
export function specProblems(spec, strings = new Map()) {
  const out = [];
  if (!/^[a-z][a-z0-9_]*$/.test(spec.id || "")) out.push("id must be lowercase letters, digits and underscores");
  if (!/^[A-Z][A-Za-z0-9]*$/.test(spec.name || "")) out.push("name must be PascalCase (it becomes file and key names)");
  if (!/^#/.test(spec.speaker_key || "")) out.push("speaker_key must be a localization key (#...)");
  if (spec.text_only) {
    if (spec.voice || spec.budget_chars) out.push("a text_only dialogue has no voice and no budget_chars; drop them (or drop text_only to record it)");
  } else out.push(...voiceProblems(spec));
  const lines = spec.lines || {};
  const replies = spec.replies || {};
  const nodes = spec.nodes || [];
  const nodeIds = new Set(nodes.map((n) => n.id));
  if (!nodeIds.has(spec.start)) out.push(`start node '${spec.start}' does not exist`);
  if (nodeIds.size !== nodes.length) out.push("two nodes share an id");
  const forKeys = new Set();
  for (const [id, line] of Object.entries(lines)) {
    if (!/^[a-z][a-z0-9_]*$/.test(id)) out.push(`line id '${id}' must be lowercase letters, digits and underscores`);
    const text = (line.text || "").trim();
    if (text.length < 2 || text.length > 320) out.push(`line ${id}: text must be 2 to 320 characters (a longer speech is two lines)`);
    // A text-only line is never spoken, so it may name a term ({police}, {town}, {currency:sym}); the dialogue
    // scene expands it (LF_Terms). A pack's voiced patch of it writes the words the voice says.
    const markup = spec.text_only ? text.replace(TERM_PLACEHOLDER, "") : text;
    if (/[<>{}\[\]%]|#[A-Z]/.test(markup)) out.push(`line ${id}: text has markup or a placeholder; the voice would read it aloud`);
    if (line.say !== undefined && spec.text_only) out.push(`line ${id}: a text_only dialogue has no voice to say it`);
    else out.push(...sayProblems(id, line));
    if (line.for_key) {
      if (!strings.has(line.for_key.replace(/^#/, ""))) out.push(`line ${id}: for_key ${line.for_key} is not in the string table`);
      if (forKeys.has(line.for_key)) out.push(`line ${id}: for_key ${line.for_key} is spoken by two lines`);
      forKeys.add(line.for_key);
    }
  }
  for (const node of nodes) {
    if (node.line && !lines[node.line]) out.push(`node ${node.id}: line '${node.line}' does not exist`);
    const options = node.options || [];
    if (options.length > MAX_OPTIONS) out.push(`node ${node.id}: ${options.length} options; the screen shows ${MAX_OPTIONS}`);
    if (!node.line && !options.length) out.push(`node ${node.id} says nothing and offers nothing`);
    for (const o of options) {
      if (!replies[o.text]) out.push(`node ${node.id}: reply '${o.text}' does not exist`);
      if (o.next && !nodeIds.has(o.next)) out.push(`node ${node.id}: option '${o.text}' leads to unknown node '${o.next}'`);
      for (const hook of [o.action, o.condition]) if (hook && !/^[A-Z][A-Za-z0-9]*$/.test(hook)) out.push(`node ${node.id}: hook '${hook}' must be PascalCase (class LF_DialogueHook_${hook})`);
    }
    // A node with options needs a way out, or the player is held in the scene by its own data.
    if (options.length && !options.some((o) => !o.condition)) out.push(`node ${node.id}: every option has a condition; add one that is always offered`);
  }
  // Every node must be reachable from the start, or it is dead text that still costs characters.
  // A resident's `greet_<word>` node is another way in (#2908, #2998): LF_ResidentTalk opens on it by memory word.
  const entries = [spec.start, ...nodes.map((n) => n.id).filter((id) => /^(?:[a-z0-9_]+_)?greet_(?:refuses|wary|neutral|friendly|regular)$/.test(id))];
  const seen = new Set(entries);
  for (const queue = [...entries]; queue.length;) {
    const at = queue.pop();
    const node = nodes.find((n) => n.id === at);
    for (const o of node?.options || []) if (o.next && !seen.has(o.next)) { seen.add(o.next); queue.push(o.next); }
  }
  for (const n of nodes) if (!seen.has(n.id)) out.push(`node ${n.id} cannot be reached from '${spec.start}'`);
  const used = new Set([...nodes.map((n) => n.line).filter(Boolean), ...Object.entries(lines).filter(([, l]) => l.for_key).map(([id]) => id)]);
  for (const id of Object.keys(lines)) if (!used.has(id)) out.push(`line ${id} is used by no node and answers no key (for_key)`);
  return out;
}

// ---------------------------------------------------------------- string table
// The pack's string table beside a core one, when the pack has one (#325): its text overrides the core's.
export function packStringFile(root) {
  const file = join(root, "addons", "LF_Everon1989", "Language", "lf_everon1989_localization.st");
  return existsSync(file) ? file : null;
}

export function parseStrings(stText) {
  const map = new Map();
  for (const m of stText.matchAll(/Id "([^"]+)"\s*\n\s*Target_en_us "((?:[^"\\]|\\.)*)"/g)) map.set(m[1], m[2]);
  return map;
}

// Append the entries the table lacks and update the English text of the ones this tool owns.
// Never touches another feature's row. Returns the new text.
export function upsertStrings(stText, entries, guid = () => freshGuid(new Set([...stText.matchAll(/\{([0-9A-F]{16})\}/g)].map((m) => m[1])))) {
  let text = stText;
  const esc = (s) => s.replace(/\\/g, "\\\\").replace(/"/g, '\\"');
  const add = [];
  for (const e of entries) {
    const at = text.indexOf(`     Id "${e.id}"\n`);
    if (at < 0) {
      add.push(`    CustomStringTableItem "{${guid()}}" {\n     Id "${e.id}"\n     Target_en_us "${esc(e.text)}"\n     Comment "${esc(e.comment)}"\n    }\n`);
      continue;
    }
    const lineStart = at + `     Id "${e.id}"\n`.length;
    const lineEnd = text.indexOf("\n", lineStart);
    const want = `     Target_en_us "${esc(e.text)}"`;
    if (text.slice(lineStart, lineEnd) !== want) {
      if (!text.slice(lineStart, lineEnd).startsWith("     Target_en_us ")) throw new Error(`string ${e.id}: the row is not Id then Target_en_us; edit it by hand`);
      text = text.slice(0, lineStart) + want + text.slice(lineEnd);
    }
  }
  if (!add.length) return text;
  // New rows go in just before the line that closes the Items block (` }` then `}`), after the last item's own
  // closing brace. Matching "  }\n }\n}" instead also hit inside a last item closed by "    }", and cut its brace off.
  // An empty table (` Items {\n }\n}`, from `pack new`) has the same closing line.
  let tail = text.lastIndexOf("\n }\n}");
  if (tail < 0) throw new Error("string table does not end with the Items block");
  tail += 1;
  return text.slice(0, tail) + add.join("") + text.slice(tail);
}

export function stringEntries(spec) {
  const out = [];
  for (const [id, line] of Object.entries(spec.lines)) {
    const how = spec.text_only ? "text only" : "voiced";
    out.push({ id: lineKey(spec, id), text: line.text.trim(), comment: `Dialogue caption, spoken by the ${spec.id} NPC (${how}; tools/assets/dialogue/${spec.id}). Changing it needs: tools\\cli asset dialogue ${spec.id}` });
  }
  for (const [id, text] of Object.entries(spec.replies)) {
    out.push({ id: replyKey(spec, id), text: text.trim(), comment: `Dialogue reply the player can pick when talking to the ${spec.id} NPC.` });
  }
  return out;
}

// ---------------------------------------------------------------- audio
// Mouth envelope of a mono 16-bit PCM wav: one digit 0 to 9 per ENVELOPE_MS, RMS loudness scaled
// to the line's own loud level, so a quiet voice still opens the mouth.
export function envelope(wav) {
  if (wav.toString("latin1", 0, 4) !== "RIFF" || wav.toString("latin1", 8, 12) !== "WAVE") throw new Error("not a RIFF wav");
  let o = 12, fmt = null, data = null;
  while (o + 8 <= wav.length) {
    const id = wav.toString("latin1", o, o + 4), size = wav.readUInt32LE(o + 4);
    if (id === "fmt ") fmt = { format: wav.readUInt16LE(o + 8), channels: wav.readUInt16LE(o + 10), rate: wav.readUInt32LE(o + 12), bits: wav.readUInt16LE(o + 22) };
    if (id === "data") { data = wav.subarray(o + 8, Math.min(wav.length, o + 8 + size)); break; }
    o += 8 + size + (size & 1);
  }
  if (!fmt || !data) throw new Error("wav has no fmt or data chunk");
  if (fmt.format !== 1 || fmt.channels !== 1 || fmt.bits !== 16) throw new Error(`wav must be mono 16-bit PCM (got format ${fmt.format}, ${fmt.channels} ch, ${fmt.bits} bit)`);
  const samples = data.length >> 1;
  const win = Math.round(fmt.rate * ENVELOPE_MS / 1000);
  const rms = [];
  for (let s = 0; s < samples; s += win) {
    let sum = 0;
    const end = Math.min(samples, s + win);
    for (let i = s; i < end; i++) { const v = data.readInt16LE(i * 2) / 32768; sum += v * v; }
    rms.push(Math.sqrt(sum / (end - s)));
  }
  const sorted = [...rms].sort((a, b) => a - b);
  const loud = sorted[Math.floor(sorted.length * 0.9)] || 1e-6;
  const mouth = rms.map((v) => Math.max(0, Math.min(9, Math.round(Math.pow(Math.min(1, v / loud), 0.7) * 9)))).join("");
  return { seconds: Math.round(samples / fmt.rate * 100) / 100, mouth, rate: fmt.rate };
}

async function ffmpegPath() {
  const film = await import("../../film/film.mjs");
  let ff = film.resolveFfmpeg();
  if (!ff) {
    // The pinned build other worktrees already fetched works as it is.
    const siblings = readdirSync(resolve(ROOT, "..")).filter((d) => d.startsWith("Life-Framework")).map((d) => join(ROOT, "..", d, "tools", "film", ".bin", "ffmpeg.exe"));
    const found = siblings.find((p) => existsSync(p));
    if (found) ff = film.resolveFfmpeg({ ...process.env, FFMPEG_PATH: found });
  }
  if (!ff) throw new Error("ffmpeg not found. Run: node tools/film/film.mjs fetch  (or set FFMPEG_PATH)");
  return ff.path;
}

// Voice effects a spec may name in `voice.fx` (a station broadcaster is not a clean studio take, #5288). The effect
// is baked into the wav; the game plays the file as it is. Part of the line's hash, so a new effect re-makes the line.
export const FX = {
  // A shortwave broadcast: a narrow band, a crushed bit depth, hiss and sparse crackle under the voice, a lead-in
  // of static before the voice and a tail of it after, so a looped line never cuts to silence.
  radio: {
    lead_s: 1.2,
    tail_s: 2.8,
    chain: "highpass=f=420,lowpass=f=3100,acrusher=bits=9:mode=lin:aa=1:mix=0.4,acompressor=threshold=0.06:ratio=8:attack=5:release=60:makeup=2",
    hiss: "anoisesrc=color=pink:amplitude=0.045:sample_rate=44100,highpass=f=500,lowpass=f=4800",
    crackle: "aevalsrc='if(lt(random(0),0.0006),(random(1)-0.5)*1.1,0)':s=44100,lowpass=f=5000",
  },
};

export const fxProblems = (voice, where = "voice") => (voice?.fx && !FX[voice.fx] ? [`${where}.fx '${voice.fx}' is not a known effect (${Object.keys(FX).join(", ")})`] : []);

// mp3 from the service -> trimmed, loudness-normalised mono 44.1 kHz 16-bit wav (with an optional effect).
export function processAudio(ffmpeg, src, dst, fx = "") {
  const trim = "silenceremove=start_periods=1:start_duration=0:start_threshold=-45dB:detection=peak";
  const base = `${trim},areverse,${trim},areverse,loudnorm=I=-20:TP=-2:LRA=11`;
  const out = ["-ar", "44100", "-ac", "1", "-c:a", "pcm_s16le", "-map_metadata", "-1", "-fflags", "+bitexact", "-flags:a", "+bitexact", dst];
  let args;
  if (fx) {
    const f = FX[fx];
    if (!f) throw new Error(`unknown voice effect '${fx}'`);
    const lead = Math.round(f.lead_s * 1000);
    const graph = `[0:a]${base},${f.chain},adelay=${lead}|${lead},apad=pad_dur=${f.tail_s}[v];${f.hiss}[h];${f.crackle}[c];[v][h][c]amix=inputs=3:duration=first:normalize=0:weights=1 0.8 0.5,volume=7dB,alimiter=limit=0.9`;
    args = ["-hide_banner", "-loglevel", "error", "-y", "-i", src, "-filter_complex", graph, ...out];
  } else {
    args = ["-hide_banner", "-loglevel", "error", "-y", "-i", src, "-af", `${base},afade=t=in:d=0.01,apad=pad_dur=0.12`, ...out];
  }
  mkdirSync(dirname(dst), { recursive: true });
  const res = spawnSync(ffmpeg, args, { encoding: "utf8", timeout: 60000, windowsHide: true });
  if (res.error || res.status !== 0) throw new Error(`ffmpeg failed on ${src}: ${res.error?.message || res.stderr.trim().split("\n").pop()}`);
}

// ---------------------------------------------------------------- generated files
const SOUND_CONF = { PC: "F72B05D02F3F135E", XBOX_ONE: "A0776163143143AC", XBOX_SERIES: "382981CA1FC1C8DB", PS4: "89EB939911B4C093", HEADLESS: "D63592CA950AF3A8" };

export function wavMeta(res, guid) {
  const rows = Object.entries(SOUND_CONF).map(([p, g]) => `  WAVResourceClass ${p} : "{${g}}Configs/System/ResourceTypes/${p}/Sound.conf" {\n  }\n`).join("");
  return `MetaFileClass {\n Name "{${guid}}${res}"\n Configurations {\n${rows}  WAVResourceClass PS5 : PC {\n  }\n }\n}\n`;
}

export function simpleMeta(res, guid, cls) {
  const rows = ["XBOX_ONE", "XBOX_SERIES", "PS4", "HEADLESS"].map((p) => `  ${cls} ${p} : PC {\n  }\n`).join("");
  return `MetaFileClass {\n Name "{${guid}}${res}"\n Configurations {\n  ${cls} PC {\n  }\n${rows} }\n}\n`;
}

// The audio project: one event per line, each a bank with its one recording, written by the sound
// pipeline's project writer (sound.mjs acpText) into the SFX bus. The first writer here copied the node
// layout of Sounds/Siren/Vehicles_Siren.acp by hand; the game accepted the events (valid handles) but
// played nothing, so no clerk line was ever heard (found filming the robbery alarms video, #740).
export const VOICE_RANGE = "reload60";
export function acpText(spec, lines) {
  return soundAcpText(lines.map((l) => ({ event: l.event, bus: "sfx", range: spec.voice_range || VOICE_RANGE, volume_db: 0, loop: false, pitch_variance: 0, samples: [l.wav] })));
}

// The dialogue config the game reads (class LF_DialogueConfig, Feature/Dialogue/LF_DialogueConfig.c).
export function confText(spec, lines, acp) {
  const voiced = Boolean(acp);
  const q = (s) => `"${String(s ?? "").replace(/"/g, '\\"')}"`;
  let nodes = "";
  for (const n of spec.nodes) {
    let options = "";
    (n.options || []).forEach((o, i) => {
      options += `    LF_DialogueOption "{${stableGuid(spec.id, "opt", n.id, i)}}" {\n     m_sTextKey ${q("#" + replyKey(spec, o.text))}\n`
        + (o.next ? `     m_sNext ${q(o.next)}\n` : "") + (o.condition ? `     m_sCondition ${q(o.condition)}\n` : "")
        + (o.action ? `     m_sAction ${q(o.action)}\n` : "") + (o.param ? `     m_sParam ${q(o.param)}\n` : "") + "    }\n";
    });
    nodes += `  LF_DialogueNode "{${stableGuid(spec.id, "node", n.id)}}" {\n   m_sId ${q(n.id)}\n` + (n.line ? `   m_sLine ${q(n.line)}\n` : "")
      + (options ? `   m_aOptions {\n${options}   }\n` : "") + "  }\n";
  }
  let rows = "";
  for (const l of lines) {
    rows += `  LF_DialogueLine "{${stableGuid(spec.id, "line", l.id)}}" {\n   m_sId ${q(l.id)}\n   m_sTextKey ${q("#" + lineKey(spec, l.id))}\n`
      + (l.for_key ? `   m_sForKey ${q(l.for_key)}\n` : "") + (voiced ? `   m_sEvent ${q(l.event)}\n   m_fSeconds ${l.seconds}\n   m_sMouth ${q(l.mouth)}\n` : "") + "  }\n";
  }
  return `LF_DialogueConfig {\n m_sId ${q(spec.id)}\n m_sSpeakerKey ${q(spec.speaker_key)}\n${voiced ? ` m_sSoundProject ${q(acp)}\n` : ""} m_fHearRange ${spec.hear_range_m ?? 12}\n m_sStart ${q(spec.start)}\n m_aNodes {\n${nodes} }\n m_aLines {\n${rows} }\n}\n`;
}

// The rows the generated files are built from: spec order, with what the provenance knows.
export function lineRows(spec, prov, addon) {
  return Object.entries(spokenLines(spec)).map(([id, line]) => {
    const p = prov.lines[id] || {};
    const res = wavRes(spec, id);
    const guid = addon ? readGuid(join(addon, res + ".meta")) : null;
    return { id, text: line.text.trim(), for_key: line.for_key || "", event: spec.text_only ? "" : eventName(spec, id), res, wav: guid ? `{${guid}}${res}` : res, seconds: p.seconds ?? 0, mouth: p.mouth ?? "", hash: p.hash };
  });
}

// What the tracked files should hold for this spec, for the validator: { path: text }.
export function expectedFiles(root, spec, prov) {
  const addon = join(root, ADDON(spec));
  const rows = lineRows(spec, prov, addon);
  if (spec.text_only) return { [confRes(spec)]: confText(spec, rows, "") };
  const acpGuid = readGuid(join(addon, acpRes(spec) + ".meta"));
  return { [acpRes(spec)]: acpText(spec, rows), [confRes(spec)]: confText(spec, rows, `{${acpGuid}}${acpRes(spec)}`) };
}

// Lines whose audio in the addon does not match the spec (new, reworded, or a new voice).
export function staleLines(root, spec, prov) {
  if (spec.text_only) return [];
  return Object.entries(spokenLines(spec)).filter(([id, line]) => prov.lines[id]?.hash !== lineHash(lineVoice(spec, line), voicedText(line)) || !existsSync(join(root, ADDON(spec), wavRes(spec, id)))).map(([id]) => id);
}

// ---------------------------------------------------------------- the stage
// Buys and converts the stale lines of a spec that records its lines (a full dialogue, or a pack's voiced patch)
// into the addon that owns the voice: wav + meta per line, the provenance file, lines that left the spec removed,
// the audio project's meta. The caller writes the audio project and the conf from the returned provenance.
function piperCheck(root) {
  if (!piper.piperPath(root)) throw new Error("this dialogue has Piper lines and Piper is not installed. Run: tools\\cli film-make --setup");
}

async function voiceStage(root, id, spec, { dryRun, force, fetchImpl, ffmpeg, convert, log, piperRun }) {
  const addon = join(root, ADDON(spec));
  const spoken = spokenLines(spec);
  const prov = loadProvenance(root, id);
  const dir = cacheDir(root, id);
  const ledger = join(dir, "chars.jsonl");
  const opts = fetchImpl ? { fetchImpl } : undefined;

  const stale = new Set(staleLines(root, spec, prov));
  if (force === "all") Object.keys(spoken).forEach((l) => stale.add(l));
  else if (force) { if (!spoken[force]) throw new Error(`--force ${force}: no such line`); stale.add(force); }
  const todo = [...stale].map((lineId) => {
    const text = voicedText(spoken[lineId]);
    const voice = lineVoice(spec, spoken[lineId]);
    const hash = lineHash(voice, text);
    // A Piper line is free and always made fresh (a forced take is just another run); no download is kept.
    if (piper.isPiper(voice)) return { lineId, text, hash, voice, mp3: join(dir, `${lineId}.${hash}.wav`), paid: false, free: true, chars: 0 };
    const mp3 = join(dir, `${lineId}.${hash}.mp3`);
    // A forced line is a new paid take even when the old download is still there.
    const paid = force && (force === "all" || force === lineId) ? true : !existsSync(mp3);
    return { lineId, text, hash, voice, mp3, paid, chars: paid ? eleven.cost(text, voice.model) : 0 };
  });
  const need = todo.reduce((n, t) => n + t.chars, 0);
  const everSpent = Object.values(prov.lines).reduce((n, l) => n + (l.chars_total || 0), 0);
  log(`dialogue ${id}: ${Object.keys(spoken).length} lines, ${todo.length} to (re)generate, ${need} characters to buy; this NPC has cost ${everSpent} of its ${spec.budget_chars} budget`);
  for (const t of todo) log(`  ${t.free ? "piper   " : t.paid ? "generate" : "resume  "} ${t.lineId} (${t.text.length} chars)`);
  if (everSpent + need > spec.budget_chars) throw new Error(`that would take this NPC to ${everSpent + need} characters, over its budget of ${spec.budget_chars}. Shorten the lines or raise budget_chars on purpose.`);
  if (dryRun) return { dry: true, need };

  let before = null;
  if (need > 0) {
    before = await eleven.balance(opts);
    log(`ElevenLabs (${before.tier}): ${before.used} of ${before.limit} characters used before this run`);
    if (need > before.left) throw new Error(`the account has ${before.left} characters left and this run needs ${need}`);
    const voiceState = await eleven.ensureVoice(spec.voice, opts);
    if (voiceState === "added") log(`added voice ${spec.voice.name} to the account from the voice library`);
  }
  // A Piper line needs the binary and the voice file, and says so before any other work.
  if (todo.some((t) => t.free) && !dryRun && !piperRun) piperCheck(root);
  const ff = todo.length && convert === processAudio ? ffmpeg || await ffmpegPath() : ffmpeg;
  const used = guidsInUse(root);
  let bought = 0;
  for (const t of todo) {
    let requestId = prov.lines[t.lineId]?.hash === t.hash ? prov.lines[t.lineId].request_id : "";
    let billed = 0;
    if (t.free) {
      mkdirSync(dir, { recursive: true });
      piper.speak(root, t.voice, t.text, t.mp3, { run: piperRun });
    } else if (t.paid) {
      const take = await eleven.speak(t.voice, t.text, opts);
      mkdirSync(dir, { recursive: true });
      writeFileSync(t.mp3, take.audio);
      eleven.logChars(ledger, { line: t.lineId, hash: t.hash, chars: take.billed, voice: t.voice.id, request: take.requestId });
      requestId = take.requestId;
      billed = take.billed;
      bought += billed;
    }
    const res = wavRes(spec, t.lineId);
    const wav = join(addon, res);
    convert(ff, t.mp3, wav, t.voice.fx || "");
    if (!existsSync(wav + ".meta")) writeFileSync(wav + ".meta", wavMeta(res, freshGuid(used)));
    const env = envelope(readFileSync(wav));
    const old = prov.lines[t.lineId] || {};
    prov.lines[t.lineId] = {
      hash: t.hash, date: new Date().toISOString().slice(0, 10), voice_id: t.voice.id, voice_name: t.voice.name || t.voice.id, model: t.free ? piper.ENGINE : t.voice.model || eleven.DEFAULT_MODEL, ...(t.free ? { engine: piper.ENGINE } : {}),
      text: t.text, chars: t.text.length, chars_total: (old.chars_total || 0) + billed, request_id: requestId || "", seconds: env.seconds, mouth: env.mouth,
    };
    // Saved after every line: a run that dies keeps what it paid for.
    writeFileSync(provenanceFile(root, id), JSON.stringify(prov, null, 2) + "\n");
    log(`  ${t.lineId}: ${env.seconds} s -> ${ADDON(spec)}/${res}`);
  }

  // Lines that left the spec leave the addon too.
  const sdir = join(addon, soundDir(spec));
  mkdirSync(sdir, { recursive: true });
  for (const f of readdirSync(sdir)) {
    const m = new RegExp(`^${spec.id}_(.+)\\.wav(\\.meta)?$`).exec(f);
    if (m && !spoken[m[1]]) { unlinkSync(join(sdir, f)); log(`  removed ${f} (line no longer in the dialogue)`); }
  }
  for (const lineId of Object.keys(prov.lines)) if (!spoken[lineId]) delete prov.lines[lineId];
  prov.voice = { id: spec.voice.id, name: spec.voice.name, source: piper.isPiper(spec.voice) ? "piper" : spec.voice.public_owner_id ? "voice library" : "premade" };
  writeFileSync(provenanceFile(root, id), JSON.stringify(prov, null, 2) + "\n");

  const acp = join(addon, acpRes(spec));
  if (!existsSync(acp + ".meta")) writeFileSync(acp + ".meta", simpleMeta(acpRes(spec), freshGuid(used), "AudioProjectResourceClass"));
  let after = null;
  if (before) {
    after = await eleven.balance(opts);
    log(`ElevenLabs: ${before.used} -> ${after.used} characters used (${after.used - before.used} this run, ${bought} billed to these lines); ${after.left} left`);
  }
  return { prov, generated: todo.length, chars: bought, before, after };
}

// A voiced patch of a core dialogue (a pack that owns the voice): the stage above, then the audio project in the
// pack and the patch conf carrying each line's event, length and mouth (dialogue-patch.mjs).
export async function runVoicedPatch(root, spec, { dryRun = false, force = "", fetchImpl, ffmpeg, convert = processAudio, log = console.log, piperRun } = {}, patch) {
  const addon = join(root, ADDON(spec));
  const stFile = patch.patchStringFile(root, spec);
  if (!stFile) throw new Error(`${ADDON(spec)} has no Language/*.st; the pack's string table does not exist yet (core-pack-inventory.md, #325)`);
  const stText = readFileSync(stFile, "utf8");
  const known = parseStrings(readFileSync(stringTable(root, { addon: "LifeFramework" }), "utf8"));
  for (const [k, v] of parseStrings(stText)) known.set(k, v);
  const core = patch.loadCoreSpec(root, spec);
  const problems = [...addonProblems(root, spec), ...patch.patchProblems(spec, core, known)];
  if (problems.length) throw new Error("dialogue patch problems:\n  " + problems.join("\n  "));
  const stage = await voiceStage(root, spec.id, spec, { dryRun, force, fetchImpl, ffmpeg, convert, log, piperRun });
  if (stage.dry) return { generated: 0, chars: 0, need: stage.need };
  const conf = join(addon, confRes(spec));
  mkdirSync(dirname(conf), { recursive: true });
  if (!existsSync(conf + ".meta")) writeFileSync(conf + ".meta", simpleMeta(confRes(spec), freshGuid(guidsInUse(root)), "CONFResourceClass"));
  for (const [rel, text] of Object.entries(patch.patchExpectedFiles(root, spec))) writeFileSync(join(addon, rel), text);
  const newSt = upsertStrings(stText, patch.patchStringEntries(spec));
  const stChanged = newSt !== stText;
  if (stChanged) writeFileSync(stFile, newSt);
  log(`wrote ${ADDON(spec)}/${confRes(spec)} and ${ADDON(spec)}/${acpRes(spec)} (${Object.keys(spokenLines(spec)).length} events); list the conf in the pack's mission header m_aLF_ConfigOverlays`);
  if (stChanged) log("string table changed: run tools\\cli regen-localization");
  return { generated: stage.generated, chars: stage.chars, before: stage.before, after: stage.after, stChanged };
}

export async function run(root, id, { dryRun = false, force = "", fetchImpl, ffmpeg, convert = processAudio, log = console.log, piperRun, addon: addonName } = {}) {
  const spec = withAddon(loadSpec(root, id), addonName);
  if (spec.patches) {
    // A pack's patch of a core dialogue (dialogue-patch.mjs, #957): text only, or voiced when the pack owns the voice.
    const patch = await import("./dialogue-patch.mjs");
    const full = { ...spec, addon: addonOf(spec) };
    if (!full.voice) return patch.runPatch(root, full, { dryRun, log });
    return runVoicedPatch(root, full, { dryRun, force, fetchImpl, ffmpeg, convert, log, piperRun }, patch);
  }
  const addon = join(root, ADDON(spec));
  // A full dialogue of a pack (#1962) writes its captions to the pack's own table; the core table is read for existing keys only.
  const ownPack = !isCore(spec);
  const stFile = stringTable(root, ownPack ? { addon: CORE } : spec);
  if (!existsSync(stFile)) throw new Error(`${ADDON(spec)} has no ${stFile}; a pack's string table does not exist yet (core-pack-inventory.md, #325)`);
  const stText = readFileSync(stFile, "utf8");
  const packFile = ownPack ? (await import("./dialogue-patch.mjs")).patchStringFile(root, { addon: addonOf(spec) }) : packStringFile(root);
  if (ownPack && !packFile) throw new Error(`${ADDON(spec)} has no Language/*.st; the pack's string table does not exist yet (core-pack-inventory.md, #325)`);
  const packText = packFile ? readFileSync(packFile, "utf8") : "";
  const known = parseStrings(stText);
  for (const [k, v] of parseStrings(packText)) known.set(k, v);
  const problems = [...addonProblems(root, spec), ...specProblems(spec, known)];
  if (problems.length) throw new Error("dialogue problems:\n  " + problems.join("\n  "));

  let stage = { prov: { lines: {} }, generated: 0, chars: 0, before: null, after: null };
  if (spec.text_only) {
    log(`dialogue ${id}: ${Object.keys(spec.lines).length} lines, text only: no recordings, 0 characters to buy`);
    if (dryRun) return { generated: 0, chars: 0, need: 0 };
  } else {
    stage = await voiceStage(root, id, spec, { dryRun, force, fetchImpl, ffmpeg, convert, log, piperRun });
    if (stage.dry) return { generated: 0, chars: 0, need: stage.need };
  }
  const conf = join(addon, confRes(spec));
  mkdirSync(dirname(conf), { recursive: true });
  if (!existsSync(conf + ".meta")) writeFileSync(conf + ".meta", simpleMeta(confRes(spec), freshGuid(guidsInUse(root)), "CONFResourceClass"));
  for (const [rel, text] of Object.entries(expectedFiles(root, spec, stage.prov))) writeFileSync(join(addon, rel), text);
  // A line whose key lives in the pack's table (its flavour text) is written there; the core keeps its neutral row.
  const entries = stringEntries(spec);
  const inPack = ownPack ? new Set(entries.map((e) => e.id)) : new Set(parseStrings(packText).keys());
  const newSt = upsertStrings(stText, entries.filter((e) => !inPack.has(e.id)));
  const newPack = packFile ? upsertStrings(packText, entries.filter((e) => inPack.has(e.id))) : packText;
  const stChanged = newSt !== stText || newPack !== packText;
  if (newSt !== stText) writeFileSync(stFile, newSt);
  if (newPack !== packText) writeFileSync(packFile, newPack);

  assertBoundary(root, spec);
  const wrote = spec.text_only ? `${ADDON(spec)}/${confRes(spec)} (${Object.keys(spec.lines).length} text-only lines)` : `${ADDON(spec)}/${confRes(spec)} and ${ADDON(spec)}/${acpRes(spec)} (${Object.keys(spec.lines).length} events)`;
  log(`wrote ${wrote}`);
  if (stChanged) log("string table changed: run tools\\cli regen-localization");
  return { generated: stage.generated, chars: stage.chars, before: stage.before, after: stage.after, stChanged };
}

function status(root) {
  const base = join(root, "tools", "assets", "dialogue");
  if (!existsSync(base)) return 0;
  for (const id of readdirSync(base).filter((d) => existsSync(specFile(root, d)))) {
    const spec = loadSpec(root, id), prov = loadProvenance(root, id);
    if (spec.text_only) { console.log(`${id}: text only, no recordings, no characters spent`); continue; }
    if (spec.patches && !spec.voice) { console.log(`${id}: patch of '${spec.patches}' in ${addonOf(spec)}, text only, no characters spent`); continue; }
    const total = Object.values(prov.lines).reduce((n, l) => n + (l.chars_total || 0), 0);
    const stale = staleLines(root, spec, prov);
    console.log(`${id}: voice ${spec.voice.name}, ${Object.keys(spec.lines).length} lines, ${total} of ${spec.budget_chars} characters spent, ${stale.length ? "stale: " + stale.join(", ") : "up to date"}`);
  }
  return 0;
}

export async function main(flags) {
  const [id, ...rest] = flags;
  if (id === "status") return status(ROOT);
  if (!id || id.startsWith("--")) {
    console.log("usage: tools\\cli asset dialogue <npc> [--dry-run] [--force <line>|all] [--addon <name>]\n       tools\\cli asset dialogue status\nplaybook: docs/asset-pipeline/dialogue.md");
    return id ? 2 : 0;
  }
  const dryRun = rest.includes("--dry-run");
  if (!dryRun) {
    const wt = await import("../../wt.mjs");
    if (wt.isMainCheckout(ROOT)) { console.log("FAIL  asset dialogue runs only in a worktree"); return 1; }
  }
  const f = rest.indexOf("--force");
  await run(ROOT, id, { dryRun, force: f >= 0 ? rest[f + 1] || "" : "", addon: addonFlag(rest) });
  return 0;
}
