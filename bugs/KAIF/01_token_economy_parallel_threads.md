# KAIF improvement request: token economy — autonomous loops run ONE thread by default; a parallel subagent gets a short clean-context brief under a thread cap (today `/dayloop` says "don't spare tokens")

kaif-fp: .kaif/skills-canonical/dayloop/SKILL.md :: parallel-threads-unbounded-token-spend :: v2.10
**Delivered upstream:** https://github.com/MikalaiKryvusha/KAIF/issues/219
**Autocapture:** KAIF 2.10 · project Krinik-Retribution · sphere programming · language ru · i18n — · tracking origin · agent system Codex (gpt-6.2-astra, effort medium) in VS Code; ticket filed by Claude Code · OS Windows 11 Pro 10.0.26200 · Node 24.15.0
**Dedup attestation:** searched `bugs/KAIF/` (`ls bugs/KAIF/` → the directory did not exist; this is the first local ticket) and open origin issues (`gh issue list --repo MikalaiKryvusha/KAIF --state open --search "<q>"` for "token budget parallel subagents", "dayloop tokens", "subagent budget", "usage limit", "spend", "parallel", "fork", "economy" → related but different signals: #166 every subagent restores the full canon, #168 the subagent-brief contract, #179 `/resume` costs ≈ 143 k tokens, #188 the context-budget closure thresholds). None names the cost of parallel threads or the loop skills' "don't spare tokens". No match found.

## Gap

KAIF 2.10 tells a loop agent to spend freely and to fan out, and gives the spend no default bound:

- `.kaif/skills-canonical/dayloop/SKILL.md` → Notes: "This is an INTENSIVE mode: don't spare tokens/time, maximize useful autonomous work."
- `.kaif/skills-canonical/fable-loop/SKILL.md` → step 2: "Spawn the evidence gatherers as parallel subagents in ONE message, never sequentially"; step 3: independent items "may fan out to parallel subagents"; verification: "1-3 parallel subagents".
- `.kaif/_subagent-brief-template.md` → §5: "the project owner's budget: <the number from the project's house rules, or "not set">". A deployment whose house rules hold no number runs with "not set", which in practice means unbounded; no document says what one extra thread costs.
- `.kaif/hooks/subagent-preamble.mjs`: every subagent first reads the ten canon documents IN FULL. That is right for correctness (#166), and it also means each thread starts from a large context, before the task adds anything to it.
- Nothing in the canon distinguishes a FORK that carries the whole conversation (Codex forks do) from a fresh-context subagent with a short brief. The forks did not start from zero: each one began with the whole conversation already in its context.

The missing fact: every model request re-sends the thread's whole context, so the cost of a loop is roughly **threads × requests × context per request**. Effort level and reasoning are a rounding error next to it. And because the context grows with every step, one thread's cost grows faster than its length. A long chat should be closed with a handover and restarted fresh at a natural cut, not kept alive at 450–700 K tokens per request.

Model choice moves the bill far less than threads and chat length do. Measured on the same project: one gpt-6.2-sol xhigh thread spent ≈ 90–95 M tokens per hour (≈ 460 K per call, ≈ 195 calls/h, 2 h). One gpt-6.2-astra medium thread spent ≈ 97 M per hour (≈ 336 K per call, ≈ 290 calls/h, 1 h 24 min). Per token, one model may count against the usage limit differently from another; the logs do not show that weighting.

## Field evidence

Krinik-Retribution, 2026-12-06. At 10:52 +03:00 the owner said "Работай автономно в дневном цикле". Codex
(gpt-6.2-astra, medium) entered `/dayloop` and forked three branches (movement, squad, static props)
next to the main thread. The owner's weekly limit, which was above 40 % that morning, reached 0 % at
about 12:00, and Codex now refuses work until 2026-12-12 17:02. The owner's words, verbatim:

> утром показывало более 40% недельного лимита доступно
> повайбкодил вот час где-то, и 0% стало
> как это возможно???

The local receipt, `python -I tools/codex_token_usage.py 2026-12-06 --since 10:00` (it reads the
`token_count` events of `~/.codex/sessions/2026/12/06/*.jsonl`):

```
2026-12-06T10-23-12  gpt-6.2-sol xhigh     07:23-07:34 UTC  calls  56  total  10,259,537  context first 25943 median 170640 max 207067
2026-12-06T10-35-29  gpt-6.2-astra medium  07:35-08:59 UTC  calls 404  total 135,750,133  context first 24095 median 292841 max 502132
2026-12-06T10-52-18  gpt-6.2-astra medium  07:52-08:59 UTC  calls 342  total  96,165,105  context first 24095 median 264874 max 511958
2026-12-06T10-52-23  gpt-6.2-astra medium  07:52-08:59 UTC  calls 301  total  78,326,026  context first 24095 median 244160 max 444214
2026-12-06T10-52-27  gpt-6.2-astra medium  07:52-09:00 UTC  calls 309  total  82,351,441  context first 24095 median 247613 max 449180
SUM cached_input_tokens 399,995,392  input_tokens 402,348,975  output_tokens 503,267  reasoning_output_tokens 93,771  total_tokens 402,852,242
```

What the logs rule out: no errors, no compaction, and no loop. The most repeated call is `git push`, 15 times, one per dayloop commit. Reasoning was 94 K of 403 M tokens, so the medium effort did not drive the cost.
The three branches account for 257 M of the 403 M. For comparison, the night before, a single
gpt-6.2-sol xhigh thread spent 191 M in two hours.

The owner's resulting standing rule, verbatim (2026-12-06 12:11 and 12:13 +03:00):

> запиши это в руководства агента Codex по этому проекту. Сформулируй такую мысль, что работать нуно ЭКОНОМНО ПО ТАКЕНАМ, и желаетльно в одном потоке!

> Если параллельность нужна, давать субагенту короткое ТЗ на чистом контексте и ограничивать число одновременных потоков.
> Да, и неси это импрувментом в KAIF. Codex должен был работать по KAIF 2.10, и, как я понимаю, этого KAIF ему не пояснил

## Proposed change (smallest that closes the gap)

1. **Loop skills** (`dayloop`, `nightloop`, `autoloop`, `guarded-loop`): replace "don't spare tokens/time" with
   "maximize useful work PER TOKEN: one thread by default; the owner's usage limit is the fuel of autonomy —
   burning it in an hour stops the project for days".
2. **`AGENT_GUIDE.md`, at the call point of the five-part subagent brief** (the fable-loop paragraph; the
   vendored fable skills stay byte-identical): "Parallel threads are a budget decision. Default budget: ONE
   extra thread at a time when the house rules set none. A subagent gets a fresh context and the five-part
   brief, never a fork of the whole conversation. Before a spawn, say in the chat: threads alive × median
   context per request." The fable-loop fan-out width is bounded by that budget.
3. **`.kaif/_subagent-brief-template.md` §5**: "or "not set"" → "or the KAIF default: 1".
4. **House-rules skeleton**: a "Token budget" row (threads cap; where the spend receipt comes from).
4a. **Context refresh / closing rules**: name chat length as a cost. Every request pays for the whole
   context, so a long-lived thread is closed at a natural cut through `/end-chat-soft` and resumed in a
   fresh chat. The bounding question is when the per-request context makes the next hour cost more than a
   cold `/resume` (#179 measures that entry at ≈ 143 K).
5. **A shipped spend receipt**, `.kaif/tools/kaif-token-usage.mjs`, per agent system: Codex reads the
   `token_count` events in `~/.codex/sessions`, Claude Code and Kimi read their own transcripts. The loop runs it
   before spawning and at its periodic refresh, and `/end-chat-soft` prints it. The local Python sketch is
   `tools/codex_token_usage.py` in this project.
6. **`/fable-judge` hunt**: "parallel threads over budget" (more live threads than the budget, or a fork of the
   whole conversation where a brief would do).

## The owner's consolidated proposal (2026-12-06 12:22 +03:00)

The thesis numbers refer to the table of what the KAIF 2.10 loop skills order the agent (Krinik-Retribution `researches/15_autonomous_loops_directives.md`):
№3 "enter a loop on your own initiative" (autoloop · dayloop · nightloop) · №7 "INTENSIVE mode: don't spare tokens/time" (dayloop · nightloop) · №8 "context overflow / risk of the limit are NOT stop conditions; don't assess the context left; grind to the limit" (all four loops) · №9 "re-read the core every hour / before a heavy item" (all four loops). The owner's words, verbatim:

> Сводный импрувмент в KAIF:
>
> - №3 нужно добавить в guarded
> - №7 - убрать из всех автоциклов
> - №8 - убрать из всех автоциклов. Слушать хук автопереполнения контекста.
> ИСКЛЮЧЕНИЕ: ТОЛЬКО ЕСЛИ ПОЛЬЗОВАТЕЛЬ ЯВНО СКАЗАЛ РАБОТАТЬ БЕЗ ОСТАНОВКИ И ИГНОРИРОВАТЬ ХУК ПЕРЕПОЛНЕНИЯ КОНТЕКСТНОГО ОКНА.
> №9 - не весь канон, а как сделано в KAIF 2.10 - экономно, и не перечитывать если контекст чата переполнен

Rendered as changes:

1. `guarded-loop`: add the own-initiative entry that `autoloop`, `dayloop` and `nightloop` already have (autonomous pool open, no interactive task, environment ready).
2. `dayloop`, `nightloop` (and any loop that carries it): delete "This is an INTENSIVE mode: don't spare tokens/time".
3. `autoloop`, `dayloop`, `nightloop`, `guarded-loop`: delete the "context overflow / turn exhausted / risk of hitting the limit are NOT stop conditions … grind to the limit" block. In its place, obey the context-window hook: at its closing level, finish to a natural cut and close with a handover. The single exception is the owner's explicit word to work without stopping and to ignore the context-overflow hook.
4. The loops' periodic refresh: re-read economically the way KAIF 2.10 does elsewhere (the slice the task needs; Codex already stops automatic refresh at 75 %), and skip the re-read when the chat context is full — close with a handover instead.

Local remediation for items 3–4: `HOUSE_RULES.md` R4 items 7–8.

## Expected effect and its check

Rerun the same kind of `/dayloop` hour. The spend receipt shows one thread, or no more threads than the budget allows. Each request
then carries one context instead of four, so tokens per hour drop roughly by the number of threads
removed (here ≈ 400 M → ≈ 135 M). Invariants served: **autonomy** (the owner's usage limit is what powers
the loops) and **owner-work-safety** (the limit ran out mid-session; the in-flight work was left uncommitted
in four places, and the owner's UI decisions went unrecorded).

## Local remediation

- `HOUSE_RULES.md` R4 — the owner's standing rule: token economy, one thread by default, a short clean-context
  brief and a cap on simultaneous threads when parallelism is needed. `AGENTS.md` carries the rule's line for
  Codex and Kimi.
- `EXPERIENCE.md` EXP-0022 (class `parallel-full-context-threads`) with the Repro command.
- `tools/codex_token_usage.py` — the spend receipt for Codex; `[TESTED]` against the raw events of 2026-12-06.
- Not mutation-proved: this is a rule and a measurement, not a guard that reddens by itself. The guard would be item 6.
