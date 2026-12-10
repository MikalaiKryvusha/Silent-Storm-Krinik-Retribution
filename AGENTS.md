# Agent rules

This project is KAIF-wrapped and uses Superpowers. Before every task read `AGENT_GUIDE.md` (the canon) and `STATUS.md` (current state); think per `PHILOSOPHY.md`; write requirements per `REQUIREMENTS_FRAMEWORK.md`; test per `TESTING_FRAMEWORK.md`; debug per `BUG_FIXING_FRAMEWORK.md`; execute tasks per the fable loop (`/skill:fable-method`, `/skill:fable-judge`).

**Work TOKEN-ECONOMICALLY and, by default, in ONE thread** — the owner's standing rule R4 in `HOUSE_RULES.md`. It overrides any skill that says "don't spare tokens" or "fan out": no parallel loop branches and no fork of the whole conversation. When parallelism is truly needed, give the subagent a short brief on a fresh context. The entire session may have at most one active subagent. For Codex subagents use `gpt-6.2-astra` with `high` reasoning effort. Check the day's spend with `python -I tools/codex_token_usage.py`.

Invoke every relevant project or Superpowers skill before acting on the task. The source for project skills is `.kaif/skills-canonical/`. Codex loads `.agents/skills/` and Kimi loads `.kimi-code/skills/`. Superpowers skills come from the enabled `superpowers` Kimi plugin. Do not substitute a remembered skill for its current file.

## Codex conventions

- Start a fresh Codex chat with `$resume`. Review the project's registrations in Codex Settings → Hooks and check that the new chat receives a hook event.
- Follow the five Codex context-window stages in [the KAIF hooks guide](.kaif/hooks/README.md#codex-installation-and-update). For the current thread, use `node .kaif/hooks/context-window.mjs --measure`.

## Kimi Code conventions

- Invoke project skills explicitly as `/skill:<name>`. Start a fresh work session with `/skill:resume`; Kimi's unprefixed session-history command is a different feature.
- A message that opens with the word `resume` (or its Russian alias) is an ORDER to run `/skill:resume` in full before the rest of the message (`AGENT_GUIDE.md` → "A leading skill word is an order").
- Monitor context occupancy throughout the session. Use the Kimi defaults in [the KAIF hooks guide](.kaif/hooks/README.md#what-ships-here). The hook reads `token_counting.measured` from the current session's `wire.jsonl` on `UserPromptSubmit` and `PostToolUse`, with `Stop.usage` as fallback. After compaction, re-read the core documents and refresh `.kaif/refresh-marker.json`.
- Close a normal work session through `/skill:end-chat-soft`; use `/skill:end-chat-force` only for urgent closure. Write the handover to `STATUS.md` and `FAREWELL_MESSAGE_FROM_THE_PREVIOUS_CHAT.md` so the next `/skill:resume` can restore the work.
- Project MCP servers live in `.kimi-code/mcp.json`. They become available in a new trusted session; `/reload` refreshes skills and plugin configuration.
