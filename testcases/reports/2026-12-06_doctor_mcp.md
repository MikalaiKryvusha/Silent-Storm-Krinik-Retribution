# Doctor MCP stdio lifecycle

## 1. Work

Reproduce and correct the intermittent preflight failure in [bug 07](../../bugs/07_DONE_doctor_mcp_stdio_lifecycle.md).

## 2. Contour

Windows local checkout, Node 24.15.0. Four installed tools and a separate local Node fixture. The workspace path and server launch arguments match the normal `npm run doctor` route.

## 3. Runs

| Moment | Command | Observation |
|---|---|---|
| 2026-12-06 02:05 +03:00 | `npm run doctor` | Exit 1. Serena logged `no tools/list answer (exit 0)`. |
| 2026-12-06 02:17 +03:00 | `node --test tests/doctor_mcp.mjs` with the old buffered subprocess | 0/4. The delayed peer rejected the premature request and returned exit 3. |
| 2026-12-06 02:18 +03:00 | `node --test tests/doctor_mcp.mjs` with the sequenced probe | 4/4. A delayed response, premature normal exit, invalid tool list and request deadline were all observed. |
| 2026-12-06 02:19 +03:00 | `npm run doctor`, three consecutive runs | 17/17 tool rows green each time, exit 0. |
| 2026-12-06 02:21 +03:00 | `node --test tests/doctor_mcp.mjs` then `npm run doctor` | 6/6 cases and 17/17 tool rows. Added controls for a server ping with a matching ID and shutdown timeout after a valid tools response. |

## 4. Checks

Hygiene: ran the lifecycle regression cases against the old and new implementations. The timeout case completed around 1 second.

Functional run: invoked `npm run doctor` using the regular project tool resolution. Read the resulting tool rows on all three runs. REA reported 263 tools, KUIPS 6, Context7 2, and Serena 28 on each run.

## 5. Found

The socket-free stdio client previously sent normal-operation messages before receiving `initialize` and could close its child input before the final response. The phased exchange fixed the reproduced preflight error. [MCP lifecycle](https://modelcontextprotocol.io/specification/2025-06-18/basic/lifecycle)

## 6. Traces

- `tests/doctor_mcp.mjs` reproduces the delayed exchange and failure paths.
- `npm run doctor` exercises the four installed MCP servers.

## 7. Verdict

Pass. Local regression cases and installed tool probes completed.
