# Bug 07 — `doctor` can close stdio before the MCP tool list arrives

**Status:** ✅ DONE · **Severity:** S2 · **Version/build:** `1a4d6d9`, Node 24.15, Windows, Serena 2.1.0 · **When/context:** 2026-12-06 02:05 +03:00, FileIO preflight

## Goal and acceptance

Achieve a repeatable MCP preflight. The probe shall send `initialize` and wait for its response before sending `notifications/initialized` and `tools/list`. It shall keep stdin open until the tool list arrives. `npm run doctor` shall report all 17 tool rows green in consecutive runs. A subprocess that fails to return a tools array shall produce a failed probe.

## Symptom and reproduction

Run `npm run doctor` in the project directory with the usual tool paths and the installed Serena. The preflight intermittently returns exit 1 with `BROKEN Serena (MCP) no tools/list answer (exit 0)`. An exact five-run repeat of the old subprocess invocation returned only response ID 1 in runs 1 and 5. The other three returned response ID 2 with 28 tools. All five child runs exited 0.

## Root cause and evidence

`tools/doctor.mjs` feeds three MCP messages to `spawnSync(..., { input })` in one buffer. The client sends the tool request before receiving the initialize response and closes stdin immediately. An explicit wait for response 1, followed by the notification and tool request on the still-open pipe, produced response 2 for REA, KUIPS, Context7 and Serena on the same machine. [MCP 2025-06-18 lifecycle](https://modelcontextprotocol.io/specification/2025-06-18/basic/lifecycle) · [stdio framing](https://modelcontextprotocol.io/specification/2025-06-18/basic/transports#stdio)

## Fix plan

- [x] Prove that a deterministic local stdio peer rejects the original sequence and accepts a client that observes both responses.
- [x] Update the shared probe and report premature exit, malformed results and timeout.
- [x] Run the local cases and repeat the normal `npm run doctor` on all installed MCP servers.

## Reflection

The probe should treat the handshake as request and response pairs on a live pipe. The child process's exit 0 only describes its termination. It gives no evidence that the peer responded to the second request.

The probe also replies to a server `ping` during initialization. Inbound requests and responses can have the same ID. It distinguishes a timeout during the exchange from a timeout after receiving the tools. [MCP ping requirements](https://modelcontextprotocol.io/specification/2025-06-18/basic/utilities/ping)

TWINS-MECH: a one-shot subprocess can close its request channel before a delayed response arrives. Searched for buffered stdin passed to spawn, direct tool-list calls and subprocess handshakes.

TWINS: searched `notifications/initialized|no tools/list answer|mcpToolCount` in `tools/` and `tests/`. The four doctor callers share the replacement and the fixture is the only intentional server-side implementation.

| Consumer of the old helper | Disposition |
|---|---|
| REA, KUIPS, Context7, Serena (`tools/doctor.mjs`) | switched to the common asynchronous probe |
| Local helper in `tools/doctor.mjs` | removed |

**Decisions made without the owner:** `[AI]` Kept the existing 90-second overall budget and added a one-second stalled-subprocess case to exercise cleanup.

## ✅ STATUS: DONE (2026-12-06 02:21 +03:00)

Hygiene: six deterministic cases passed, including independent red baselines for the original race, overlapping ping ID and stalled shutdown.

Functional run: `npm run doctor` returned exit 0 with all 17 tool rows green. The installed MCP tools returned 263, 6, 2 and 28 tools. [Run report](../testcases/reports/2026-12-06_doctor_mcp.md)
