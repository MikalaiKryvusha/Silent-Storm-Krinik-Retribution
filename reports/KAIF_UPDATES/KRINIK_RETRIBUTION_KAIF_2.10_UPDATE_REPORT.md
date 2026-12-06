# Krinik-Retribution — KAIF 2.10 update

**Delivered upstream:** https://github.com/MikalaiKryvusha/KAIF/issues/221

## Chronology

- The previous marker reported 2.9 with prerelease 2.10 and build `e8d580590713`. GitHub release `v2.10` is stable. The loader verified the SHA-256 digests of the release core and bundle.
- The fresh bootstrap ran on a Git archive, then on the working copy with the rehearsal receipt. Both runs reported 13 files replaced, 7 modules merged, 8 files added, and 97 kept. The task named 25 modules and three hook files for review.
- Merged the template changes around the local Kimi instructions and moved skill sources to `.kaif/skills-canonical/`. Enabled the native Kimi mirror. `kaif check` counted 118 framework files and 232 client artifacts. `npm run kimi:skills` accepted 38 skills.
- `wire-hooks` found all 16 Claude registrations already present. `wire-hooks --codex` added 18 project registrations.

## Migration findings

- Kimi window sizing, resolved locally. The active configuration contains `[loop_control]` and `auto_compact = false`. Release 2.10 still used the simulated compaction point on that path. The project keeps its configured 75%, 80%, 85%, and 92% thresholds against the full window when native compaction is disabled. `context-window.mjs --selftest` now includes `Kimi with native compaction disabled: project thresholds use the full window`.
- Rendering, recovered without changing project files. Concurrent `diff --render` calls shared `.kaif/install/DIFF-BUNDLE.md`. A call failed with `ENOENT: no such file or directory, unlink`. Serial rendering completed.

## Verification

- An isolated replay ran the registered Codex prompt and automatic pre-compaction commands. `--alive` exited 1 before the prompt and 0 after it. The pre-compaction hook returned `continue=false`.
- Kimi window and dispatcher self-tests passed. `npm run doctor` reported `all tools OK`. `npm run test:native` reported `100% tests passed, 0 tests failed out of 1`.
- The guide's creed and prayer, owner settings, game sources, and the untracked WASM plan were compared to the starting state. The plan's SHA-256 still matches `a9b154c47d7dd55835a2d685280be1666a5a061019fd1da1bfff9ff4ab6afd21`.
- Codex client trust and live events in a fresh Codex or Kimi chat remain unobserved by this run. The browser test was outside this update's verification scope.

## Wishes for the next release

- Derive the Kimi threshold denominator from whether native compaction is enabled.
- Give each `diff --render` invocation a private temporary path.

## Final state

- Policy applied. Merge compatible rules and collect any unresolved conflict with local behavior in one owner review. Verification waits for the recorded decision. The Kimi window behavior remains compatible through its existing configuration, so this migration leaves no unresolved policy conflict.
- `update-verify` passed, removed its temporary installer files, and stamped `verifiedAt` in the receipt. The module audit also identified the project's existing localized headings and customized template lines.

> VERIFIED WITH CAVEATS - Stable KAIF 2.10, project and owner data preserved, mirror and hook checks reproduced. Fresh client trust and live hook delivery were not observed.

## Live Codex follow-up — 2026-12-05 23:56 Minsk time

After the owner enabled hooks, Codex App Server `hooks/list` listed all 18 project hooks as trusted for
`d:\work\ai_sandbox\Silent-Storm-Krinik-Retribution` and all 18 as untrusted for the same path with
`D:`. Both spellings resolved to the same directory and had identical registration hashes.
A new ephemeral Codex CLI thread launched with the approved lowercase path completed a turn, wrote a
hook event at `2026-12-05T20:56:54.096Z`, and returned exit 0 from `context-window.mjs --alive`
for that thread. The existing chat still returned exit 1.

## Context-window thresholds accepted

`[OWNER]` «новые пороги схежки за контекстным окном из КАИФ 2.10 принимаем» · 2026-12-05 · project chat.

Removed the four project percentage overrides from the live marker and recovery snapshot. Codex uses
75%, 80%, 85%, 90% and 95% of the measured thread window. Kimi uses 70%, 75%, 80% and 90% of the full
1,048,576-token window with native compaction disabled. Claude Code uses 75%, 80%, 85% and 92%.
