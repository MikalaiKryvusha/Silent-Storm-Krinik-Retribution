# Krinik-Retribution — KAIF 2.11-rc1 to 2.11

**Delivered upstream:** https://github.com/MikalaiKryvusha/KAIF/issues/229

## Chronology

- Installed the stable [v2.11 release](https://github.com/MikalaiKryvusha/KAIF/releases/tag/v2.11) using its downloaded assets. The release manifest and downloaded SHA-256 values matched. Bundle `e2488821f0caafd32d09c390697c917d9b977f257e9f5b8c9aba7f1f970950d7`, installed core `8f2dab6d15591f72e23faf10b1f92526372558101649e11481971552d8754707`, build `0f17a58cd57c`.
- The RC1 template baseline showed 5 files with static-module changes and 81 without them. The real updater reported 8 of 123 shipped files changed, 3 files replaced, 2 modules merged, 0 files added and 118 kept. It generated two module merges and one locally edited hook for review. The live and rehearsal receipts agreed on 11 compared fields.
- `sync --baseline <rc1-dist>` wrote 300 skill copies with zero failures. `check` accepted 123 files and 244 agent artifacts. `npm run kimi:skills` accepted 40 skill files. The closing forecast, experience lint and attribution lint passed. The stale-claims scan found zero current claims of the RC1 version.

## Rakes

- The local RC1 resume hook handled a single newline but missed an explicit cancellation after a blank line. It could also read `cancel resume.log` as a command to cancel the entry ritual. The release cancellation logic fixes both while keeping the local `/skill:resume` invocation. The paired replay printed `Resume hook: 34/34 release cases passed, 10 regression cases failed on local RC1`. The selected cases cover command-line punctuation, blank lines, file arguments and task constraints in Claude and Kimi event shapes. No further workaround was required.
- Inherited advisory, with no gating effect. `check` printed `AGENT_GUIDE.md ~ 36k tokens — over the 25k one Read call returns`. The budget forecast passed on own lines.

## Scope exercised

- Adopted release naming for direct KAIF voice calls. The primary dry run introduced `Krinik-Retribution` and the named dry run introduced `release-judge`. The contour self-test passed 193 checks. The local R6 voice command remains the path for Krinik owner requests. No audible call or owner review window was used.
- `wire-hooks` confirmed 16 existing Claude registrations. Codex project hooks and the existing `[agents]` values kept their hashes. `context-window.mjs --alive` reported a native Codex event in this thread. Kimi wiring confirmed 19 existing registrations and `kimi doctor config` passed. The context-window and test-after-code self-tests exited 0. Fresh Claude and Kimi sessions were outside the checks.
- All 20 test-hook kinds, the working context-window values and six untracked image hashes matched the starting state. Git showed no changes to game code, game tests or owner originals. The project already used `.kaif/skills-canonical/`, so the legacy directory migration was outside this run.

## Wishes for the next version

- None from this migration.

## State at handover to the verifier

- The working marker reports `2.11`, and both the installed core hash and the build match the release. The receipt and checkpoints record the route and gate outputs. The pre-existing context-window edit is kept in the working copy outside the update commit.
- Recalled EXP-0005, “The same Kimi thresholds land at different token counts depending on whether native compaction is enabled,” and EXP-0006, “Match the approved workspace path and check a live event.”

> VERIFIED WITH CAVEATS. Verified stable migration 2.11/build 0f17a58cd57c against efeff31. Core check 123 files + 244 artifacts, Kimi 40 files, audit 20 unchanged test kinds/11 matching receipt fields and pre-update SHA-256 for 6 images/3 app configs, resume 34/34 with 10 RC1 failures, no-sound direct call named Krinik-Retribution, git diff --check clean. R6 section unchanged, owner-reviews cites it, /skill:resume emitted. No game/package/test files or effective test-hook changes; inline voice assertions track the new spec and retain precise phrases/counts. Manifest drops test-after-code from `kept` only, still required/in hashed paths and still referenced by unchanged hook config. Scope caveats: live hook trust/activation and audible playback were not independently exercised, and final report/update-verify are pending in the main session.

## Final verification

- `update-verify` exited 0 and stamped the receipt at `2026-12-10T18:01:50+03:00`. The task, installer scratch, update journal and rehearsal record were absent afterward. `check --gate-budgets` exited 0.
- The verifier counted 11 upstream lines with local wording and 3 without a verbatim match. The resume section retains the local invocation and Russian examples while adding the release cancellation rules. The two voice lines are covered by the project and named-workspace defaults, the interactive page wording and the explicit R6 path for Krinik requests.
