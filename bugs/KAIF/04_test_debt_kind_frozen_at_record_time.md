# KAIF bug: test-after-code freezes a debt's kind at the moment it is recorded — a harness the project registers later never clears the files already in debt

kaif-fp: .kaif/hooks/test-after-code.mjs#cleared :: debt-kind-frozen-at-record-time :: v2.10
**Delivered upstream:** https://github.com/MikalaiKryvusha/KAIF/issues/223
**Autocapture:** KAIF 2.10 · project Krinik-Retribution · sphere programming · language ru · i18n — · tracking origin · agent system Codex (field), Claude Code (ticket) · OS Windows 11 Pro 10.0.26200 · Node 24.15.0
**Dedup attestation:** searched `bugs/KAIF/` (01–03, different signals) and origin issues (`gh issue list --repo MikalaiKryvusha/KAIF --state all --search "test-after-code"` → #206 "test-after-code reports Vitest runs as not run and never clears their debt": the same symptom, a different mechanism — #206 is default run detection; this one is the kind lookup in `cleared()`). Filed separately and linked.

## Expected per canon

`.kaif/kaif.json` → `testHook.kinds` lets a project name its own harness: a kind's `files` patterns say which edits are its debt, and its `runs` patterns say which command clears that debt. A project that registers its real harness expects the next matching run to clear the debt of the matching files.

## Got in the field

Krinik-Retribution, 2026-12-06. Codex edited `tools/scene-data.mjs`, `tools/build.mjs`, `port/saved-scene/*.cpp|h` and others while only generic kinds existed, so the hook recorded them as `{"kind": "code"}`. At 11:59 +03:00 Codex added project kinds to `.kaif/kaif.json` (`scene-data`, `entrance-build`, `saved-scene`, `terrain-view`, `actor-view`, `native-scene`). Their runs (for example `node tools/build.mjs web-terrain <save>`) still did not clear the existing entries: `cleared()` looks the rule up by the kind STORED in the debt (`rules.kinds.find((x) => x.name === d.kind)`), and the stored kind stays `code`. `node .kaif/hooks/test-after-code.mjs --status` kept reporting 12 files.

## Repro (deterministic)

1. With no project kinds, edit `tools/scene-data.mjs` → `.kaif/test-debt.json` records `"kind": "code"`.
2. Add `testHook.kinds["scene-data"] = { files: ["^tools/scene-data\\.mjs$"], runs: ["^\\s*node\\s+tools/build\\.mjs\\s+web-terrain\\s+\\S"] }`.
3. Run `node tools/build.mjs web-terrain <save>` → the entry stays in `--status`.

## Cost and violated invariant

The agent sees debt it has in fact paid, and the hook's "run it before you stop" nags turn into noise. A noisy guard teaches the agent to ignore it. Invariant: **honest-green**, which a guard can also break from the red side.

## What in KAIF led to this

`cleared()` trusts the kind stored at record time instead of re-classifying the file against the CURRENT rules. The project's rules can change during a session, and here they did.

## Local remediation

Codex patched the deployed hook on 2026-12-06 11:59 +03:00: a debt stored as `code` (not a `deploy:` key) is re-classified with `kindOf(key, rules)` before the lookup, and a self-test case "new harness rule clears only its matching old generic debt" was added (`node .kaif/hooks/test-after-code.mjs --selftest` → `selftest: all ok`, run 2026-12-06 12:07 +03:00). The patch is a local divergence from the shipped hook; reconcile it at the next `/kaif-update`.
