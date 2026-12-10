# KAIF bug: the leading-word hook turns the owner's "resume не делай" (do NOT run resume) into an ORDER to run /resume in full

kaif-fp: .kaif/hooks/prompt-resume-word.mjs :: leading-word-ignores-negation :: v2.10
**Delivered upstream:** https://github.com/MikalaiKryvusha/KAIF/issues/222
**Autocapture:** KAIF 2.10 · project Krinik-Retribution · sphere programming · language ru · i18n — · tracking origin · agent system Claude Code (VS Code extension) · OS Windows 11 Pro 10.0.26200 · Node 24.15.0
**Dedup attestation:** searched `bugs/KAIF/` (`ls bugs/KAIF/` → 01 token economy, 02 loop unification — different signals) and origin issues (`gh issue list --repo MikalaiKryvusha/KAIF --state all --search "<q>"` for "resume word negation", "prompt-resume-word", "leading word" → #151 is a false negative of the README smoke probe, #109/#182 unrelated). No match found.

## Expected per canon

`AGENT_GUIDE.md` → "A leading skill word is an order": the first word `resume` is an ORDER to run `/skill:resume`. The rule exists so that an owner who WANTS the ritual gets it — the hook's own field origin: "If I write it, I REQUIRE the agent to run that skill before starting the work." `AGENT_GUIDE.md` → "The owner's word mid-turn", rule 3: "obey a "stop" even in doubt of its author". Nothing in the canon makes a negated leading word an order.

## Got in the field

2026-12-06 12:28 +03:00. The owner had just typed `/resume`; mid-turn he wrote `resume не делай` ("do not run resume"). The hook injected:

```
KAIF: the owner's message OPENS with the word "resume" — that is an ORDER, not a topic (AGENT_GUIDE.md → "A leading skill word is an order"; the owner's word: "if I write it, I REQUIRE the skill to run before the work"). BEFORE any work on the rest of this message run the /skill:resume skill IN FULL: …
```

The agent obeyed the owner and stopped. The injected text, however, cites the owner's authority for the opposite of what he said, and a weaker model would run a full canon read (~ 88 K tokens) against his explicit word.

## Repro (deterministic)

1. Write the event to a file (Cyrillic through a file, never argv): `{"hook_event_name":"UserPromptSubmit","cwd":"<project>","prompt":"resume не делай"}`
2. `node .kaif/hooks/prompt-resume-word.mjs < event.json` → prints the order above, exit 0.
3. The same with `resume don't`, `resume не надо`, `resume отмена` — the predicate `LEADING_RESUME` (line 87) tests only the leading word and the next character; no tail is read.

## Cost and violated invariant

The cost is a near-miss: an order attributed to the owner that inverts his word. Invariant: **owner-decisions** (the owner's word must never be reversed by the machinery speaking in his name), plus **simplicity**: the agent has to arbitrate between the owner and a hook that quotes the owner.

## What in KAIF led to this

The predicate is a first-word match with an anti-noise list (an imperative before the word, a heading colon, a longer word). Negation AFTER the word was never in its test set (s14 +7, mutants M8–M10). A short prompt whose first word is the skill name and whose remaining words cancel it is the natural way to say "not that" in a hurry.

## Local remediation

None: the hook is KAIF machinery and is not edited by hand here. Proposed fix: when the words after the leading `resume` are a negation (`не`, `не надо`, `не делай`, `не запускай`, `отмена`, `no`, `don't`, `do not`, `cancel`, `stop`), stay silent, or inject "the owner CANCELS resume" instead of the order. Add these prompts to the hook's self-test and to the mutants, red on the current version.

## 2026-12-10 · 2.11-rc1 follow-up

The shipped hook suppresses `resume не делай`. It still injected the order on `resume — cancel.` and on a second line that said `cancel resume`. The local hook accepts en and em dash delimiters and recognizes next-line cancellation when it names the resume command. An instruction such as `Do not run tests` on the second line still leaves the resume order active.

To reproduce, pipe a `UserPromptSubmit` JSON event with `cwd` set to the project and `prompt` set to either case into `node .kaif/hooks/prompt-resume-word.mjs`. Repeat with `--emit kimi` for the Kimi envelope. Both cancellation cases should exit silently. The comparative replay gave `34 cases, 14 failures` on the original release hook and `34 cases, 0 failures` after the local patch. [Follow-up delivered to KAIF #222](https://github.com/MikalaiKryvusha/KAIF/issues/222#issuecomment-7584621179).
