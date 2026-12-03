# Chat — Design Requirements

> Context file for communication. Written against
> `docs/design.md`.

## Intent

Chat is communication, and communication is inherently UI — this is the one
feature where a UI surface is the correct answer. There is no physical analog
for global chat, and we are not building one.

## Interaction pattern

Rung 4, accepted. Channels exist for roleplay and admin
(`AdminChatChannel`); `LF_RoleplayChat` styles them.

## V1 (shippable)

1. Fix the hard-coded Spanish prefixes and non-localized strings (AGENTS.md
   localization contract).
2. Keep admin chat gated to whitelisted players (see `Whitelist`).

## Iteration path

- **V2** — radio/proximity voice-style channel separation, RP prompts
  (`/me`, `/do`).

## Current state

- The chat panel is the base game's: incoming lines show and fade on their own, the chat key opens the input line.
  `LF_ChatManagerComponent` hid every panel a second after start and nothing showed them again until a menu closed,
  so on the island nobody saw chat at all (#6305 follow-up); it is gone. The stale copies of the base game's
  `ChatHud.layout` and `ChatMessageLine.layout` (same GUIDs) are gone too: with ours, the chat slot held two
  `ChatPanel` overlays and the second drew its layout placeholders (`Text widget`, `Warning Text`) over the first.
  `ChatPanel.layout` stays (it carries the OOC and admin styles). Proof: `node agent-box/session.mjs chat-show`.
- `AdminChatChannel` — admin-only channel, including `!wadd`.
- `LF_RoleplayChat` — OOC (`OOCGlobal`, prefix `/ooc`), OOC Local (`/oocl`),
  Classifieds global (renamed from Twatter, 1989 notice board), and admin styling (`/admin`). VoN display-name hiding and
  ArmaVision admin gating were not ported.
- UI: `Assets/UI/Chat/`, `Configs/Chat/`, `UI/Chat/LF_ChatPanel`.

## Dependencies

- `Whitelist` (admin channel gating).