# KAIF improvement request: unify the four autonomous loop skills — one common body in its best form, differences kept only where a loop functionally needs them

kaif-fp: .kaif/skills-canonical/{autoloop,dayloop,nightloop,guarded-loop}/SKILL.md :: duplicated-loop-bodies-drift :: v2.10
**Delivered upstream:** https://github.com/MikalaiKryvusha/KAIF/issues/220
**Autocapture:** KAIF 2.10 · project Krinik-Retribution · sphere programming · language ru · i18n — · tracking origin · agent system Claude Code (ticket), Codex (field episode) · OS Windows 11 Pro 10.0.26200 · Node 24.15.0
**Dedup attestation:** searched `bugs/KAIF/` (`ls bugs/KAIF/` → only `01_token_economy_parallel_threads.md`, a different signal: token spend) and open origin issues (`gh issue list --repo MikalaiKryvusha/KAIF --state open --search "<q>"` for "autoloop dayloop nightloop", "loop skills", "guarded-loop", "unify loops" → related, not the same: #219 token economy of loops (this project), #182 "work autonomously" enters the day loop at once and a Stop guard refuses a voluntary stop, #174 waiting the clock before a named end time). None proposes unifying the loop skills. No match found.

## Gap

KAIF 2.10 ships four loop skills — `autoloop` (127 lines), `dayloop` (118), `nightloop` (98), `guarded-loop` (116) — plus the vendored `fable-loop`, which is not a loop: it executes ONE item inside any of them. The four repeat one body: pick an item → `fable-method`/`fable-loop` → mandatory judge pass → one-step commit → short report → the owner's word mid-loop. That body is written four times, and the copies have drifted into contradictions:

- `autoloop` → "When to STOP": "The autonomous pool is exhausted (everything left needs the human/resources)." `dayloop` → "Backlog empty / nothing to do": "**still don't pause and don't wait**, keep working: Polish/refactor/tests/docs".
- `autoloop` takes only "tasks verifiable WITHOUT the human and without those resources". `dayloop` → "Pick ANY backlog task — scale unlimited (a big one is fine)".
- `dayloop`/`nightloop` → Notes: "This is an INTENSIVE mode: don't spare tokens/time". `autoloop` and `guarded-loop` do not say it.
- Only `guarded-loop` survives a hang or a dropped connection, and only it bounds restarts ("after ~3 consecutive restarts with NO forward progress … STOP"). Only `autoloop`, `dayloop` and `nightloop` may be entered on the agent's own initiative.

The project owner never reviewed three of the four. A reader who trusts the names cannot tell which rules differ on purpose and which differ by drift.

## Field evidence

Krinik-Retribution, 2026-12-06. Codex entered `/dayloop` and spent the owner's weekly usage limit in about an hour ([#219](https://github.com/MikalaiKryvusha/KAIF/issues/219)). The owner then had the agent read all four loops and table what each orders the agent (Krinik-Retribution `researches/15_autonomous_loops_directives.md`, 29 theses). The owner's words, verbatim (12:23–12:26 +03:00):

> и можем ли мы сократить цисло автоциклов? я не понимаю, зачем их 5 штук
> я понимаю fable - мы заимствовали его
> я понимаю guarded - я хотел, чтобы агент переживал обрывы интернета
> я на веру принял и не изучал auto, day, night
> нужно унифицировать описания циклов, фундаментальные правила и договоренности привести к одному наилучшему виду
> оставить только там различия, где они принципиально и функционально нужны в разных циклах
> пиши это импрувментом в ориджин KAIF

## Proposed change (smallest that closes the gap)

1. **One common body, written once**, in the best form found across the four:
   - item selection: the explicit autonomy boundary (`autoloop`), only items verifiable without the human; an item fits one chat, and a heavy one is planned first (`/plan-epic`);
   - a human-level fork never stalls the loop: it goes to an interview or homework, and the loop takes the next item (`dayloop`/`nightloop`);
   - execution by `fable-method`/`fable-loop`, the mandatory judge pass, the one-step commit, the short report, the owner's word mid-loop;
   - **stop when the pool is empty**, with a report and a list of proposed tasks; dayloop's "polish/refactor anyway" goes away;
   - the boundary contract: a named boundary starts `/end-chat-soft`; the `BOUNDARY:` line comes from a clock probe; the boundary is written ("armed until") (`nightloop`/`guarded-loop`);
   - the budget rules of #219: one thread by default, the context-window hook obeyed, the refresh read economically and skipped when the context is full, no "don't spare tokens".
2. **Differences only where a loop functionally needs them.** What genuinely differs is:
   - **the boundary**: until the pool is empty · until a wake time (night) · for N hours;
   - **the watchdog**: heartbeat + external wake-up + cooldown + escalation cap.
   The owner's purpose for the guarded loop is surviving internet drops. A drop can hit any loop, so the watchdog belongs to the common body and is ON by default; a loop may switch it off where the harness already guarantees wake-ups.
   Packaging is the KAIF owner's choice: one loop skill whose aliases set the boundary ("работай сам" → pool, "ночной цикл" → 09:00, "на 3 часа" → 3 h), or four thin skills that include the common body and state only their boundary. Either way the trigger phrases owners already use keep working.
3. **Each remaining difference states why it exists**, one line per difference, so a later reader can tell a purposeful difference from drift.

### Appendix — the agent's proposals from the same logs, NOT yet ruled on by the owner

1. At any moment at most ONE item's work is uncommitted, with a local wip commit at each refresh point. At the limit, 13 work streams were left uncommitted in one tree.
2. Keep the handover line (`PARKED:` in STATUS) current after every item, and watch the remaining quota so the handover happens before zero. A usage limit kills the chat with no harness-side handover.
3. An owner's decision is written into its document as the FIRST action, before any work on it. Codex said it was "fixing it via fix-vision", worked for two minutes, hit the limit, and none of five decisions reached a document.
4. Only the main thread talks to the owner. At the owner's word, subagents park and the main thread decides. All three branches reacted to one owner message and started three separate pieces of work on one topic.

Related tension: #182 asks for a Stop guard that refuses a voluntary stop. The owner's rule here makes the context-window hook a legitimate stop, unless the owner explicitly ordered to ignore it. The two should be reconciled in the same change.

## Expected effect and its check

- One body: a `diff` between any two loop skills shows only their stated differences (boundary · watchdog switch), each with its one-line reason.
- The contradictions above are gone: `grep -n "still don't pause\|don't spare tokens\|scale unlimited" .kaif/skills-canonical/*loop*/SKILL.md` returns nothing.
- Invariants served: **simplicity** (one body instead of four copies), **honest-green** (no drift between copies), **autonomy** (every loop survives a dropped connection).

## Local remediation

None in the skills: the deployed skills are KAIF machinery and are not edited by hand here. The owner's rule `HOUSE_RULES.md` R4 already overrides theses 7, 8 and 12–14 for this project; see #219.
