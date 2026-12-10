# EXPERIENCE — the agent's accumulated experience

> The agent's growing log of lessons. **Externalized memory of *what works and what doesn't*** — so a
> fresh, context-less session (or an autonomous loop) never repeats a dead end. Consult it BEFORE a task;
> append to it AFTER a meaningful attempt (success **or** failure). Grep, don't scroll.
>
> **Tags live inline on every entry** (not in a central list) — so one grep finds the experiences directly:
> `grep '#loop' EXPERIENCE.md` · `grep -i '#context\|#build' EXPERIENCE.md` · `grep '❌' -A4 EXPERIENCE.md`
> · `grep 'EXP-0007' EXPERIENCE.md`. Reuse an existing tag where one fits (grep to see what's in use).
>
> **Entry format (keep it short and grep-friendly).** Newest on top. Every entry starts with a stable id,
> an ISO date, an outcome marker (`✅` / `❌` / `❌→✅`), and inline `#tags`:
>
> ```
> ### EXP-0001 · 2026-01-01 · ✅ · #tag #area
> class: <slug from the class list below — the UNIT OF RECURRENCE>
> **Context:** one line — what was being done.
> **Tried / did:** the approach, briefly.
> **Result:** ✅/❌ — what happened.
> **Lesson:** the reusable takeaway (the reason this entry exists).   → link: bugs/NN · ideas/NN · plans/NN
> **Repro:** the ready-to-run command/check that verifies or applies the lesson — a weak session
>   executes a pasted command reliably, an essay it won't act on. REQUIRED since 2.1: a lesson
>   with no Repro line is not accepted (field-proven: lessons with a Repro command get executed,
>   essay-lessons get read and ignored). If the lesson genuinely has no command, say what to
>   OBSERVE instead — but say it as an action.
> **Trigger:** for class-level lessons — the decision point that must invoke this lesson, as
>   "writing X → run Y" (the lesson names WHERE it applies, instead of hoping to be remembered).
> **Not for:** the lesson's validity range — where it does NOT apply. A documented lesson is still a
>   hypothesis; applied outside its range it kills good ideas.
> ```
>
> **A lesson that repeats is a lesson that failed as text.** When the same class recurs in NEW code
> after its entry was recorded, the journal has proven insufficient — the lesson MUST become
> executable (a linter rule, a guard, a gate), and the entry gains the line
> `mechanized: <the tool>`. Two strikes → a mechanism, never a third reminder.
>
> **The deadline is RUN, not remembered** (2.7, epic EL; origin issue #69 — a field audit of one
> project's journal: 14 of 15 failure classes recurred AFTER their lesson was written, five lessons
> written 6–17 times in different words, 5.8 % mechanized): `node .kaif/tools/kaif-experience-lint.mjs
> check` reads the `class:` field as the UNIT of recurrence and reddens on the SECOND failure entry of
> one class with no `mechanized:`, naming the class and both entries by id. Two fates clear it, both
> WRITTEN: name the guard in the entry (`mechanized: <the tool>`), or re-check the price once for the
> WHOLE class and declare it — `<!-- class-ok: <slug> — <why it is not cheaply possible> -->` (an empty
> declaration is itself a finding; the declared classes are printed on the summary line and that list
> only shrinks). A third record is never a fate. It also warns when
> `mechanized:` names a command this project does not contain, and when a slug is outside the list
> below; `--shrink EXP-NNNN` collapses a MECHANIZED entry to one line pointing at its guard (shows by
> default, `--yes` writes — the text itself stays in the git history). The command belongs in the
> closing ritual (`/end-chat-soft`).
>
> **The class list of this journal** — a CONTROLLED list, not a closed one: pick a slug from it, and
> when a lesson genuinely brings a new class, add the slug here in the same write (the linter warns
> about an unlisted slug, it never refuses). The starter list below is what a field audit had already
> measured (origin issue #69) — replace and grow it with your project's own classes.
>
> <!-- classes: question-already-answered, guard-not-proven-against-threat, shown-as-link,
>      claim-before-evidence, owner-decision-not-applied, text-in-agents-world,
>      etalon-from-dirty-tree, shell-lied, escaping-layer, twins-missed,
>      field-dropped-in-rebuild, source-pin-drift, premature-process-input-close, vm-work-queued,
>      graphics-command-without-readback, asynchronous-probe-completion, alpha-transfer-masked-by-compositing,
>      pass-overwritten-before-readback, density-change-without-css-resize, cross-target-lint-flags,
>      emulated-density-drift, inline-javascript-tokenization, missing-browser-capability-before-bridge,
>      parallel-full-context-threads, orientation-not-checked, windows-command-length, wasm-inline-call-arity,
>      loose-mesh-excluded-by-package-lookup -->
>
> | Class slug | The failure it names |
> |---|---|
> | `question-already-answered` | the owner is asked what his own past word, the goal doc or a run already decided |
> | `guard-not-proven-against-threat` | a guard shipped without being seen red on the threat it claims to stop |
> | `shown-as-link` | showing replaced by a link or a path instead of the thing itself |
> | `claim-before-evidence` | a claim written wider than the observation behind it |
> | `owner-decision-not-applied` | a decision the owner gave is recorded and not carried into the artifact |
> | `text-in-agents-world` | text written for the agent's own world instead of the owner's |
> | `etalon-from-dirty-tree` | a reference/etalon captured from a tree that was not clean |
> | `shell-lied` | the shell or the tool swallowed/rewrote what was passed to it |
> | `escaping-layer` | one escaping level lost between the tool and the file |
> | `twins-missed` | one of two layers/copies moved and the twin stayed behind |
> | `field-dropped-in-rebuild` | a field or section silently lost when an artifact was regenerated |
> | `source-pin-drift` | a staging receipt depends on mutable checkout or remote config |
> | `premature-process-input-close` | a subprocess handshake closes stdin before the last expected response |
> | `vm-work-queued` | a host reads execution state after the VM has only scheduled the work |
> | `graphics-command-without-readback` | the command is recorded without proving the target changed |
> | `asynchronous-probe-completion` | a browser probe reads output before the asynchronous native operation has finished |
> | `alpha-transfer-masked-by-compositing` | a composited screenshot hides a change in raw texture alpha or transparent RGB |
> | `pass-overwritten-before-readback` | a later pass hides a fault in an earlier GPU state before the test samples it |
> | `density-change-without-css-resize` | a backing buffer keeps its old density when viewport CSS bounds stay fixed |
> | `cross-target-lint-flags` | static analysis silently parses an adapter with host rather than target headers |
> | `emulated-density-drift` | a browser test infers raster size from requested DPR or silently resets a CDP override |
> | `inline-javascript-tokenization` | C++ formatting can split JavaScript-only tokens inside a macro |
> | `missing-browser-capability-before-bridge` | a browser API is absent and the native bridge throws before its callback |
> | `parallel-full-context-threads` | parallel agent threads each carry the whole conversation, so one hour costs N hours of a long context |
> | `orientation-not-checked` | decoded pictures handed over without checking which way is up |
> | `windows-command-length` | repeated command arguments outgrow the Windows shell command line |
> | `loose-mesh-excluded-by-package-lookup` | the renderer skips an unpacked mesh because the package index lacks its key |
>
> The `#tags` are **trigger-tags**: before a task, grep by the task's tags and QUOTE the relevant
> lessons in your report (id + one line) — or state "no relevant lessons". An unquoted recall is
> unverifiable; `/fable-judge` checks for this line.
>
> Skill: `/experience` (capture a lesson · recall relevant lessons).

## Entries

### EXP-0027 · 2026-12-10 · ❌→✅ · #native #geometry #windows
class: loose-mesh-excluded-by-package-lookup
**Context:** The native cinematic showed a head above the pavement while the save contained a live unit and its body geometry IDs.
**Result:** An archive of the playable hero's parts did not restore the figure in the camera view. Indexing the parts for all units in the saved world restored the body. Adding the hero-selection map's six animated-object meshes restored the lineup.
**Lesson:** For this Win32 build, inspect the package lookup that decides whether to add a skinned part. Resolve the visible scene's bodies from `CWorld::units` before trusting a package built from just the local player. [Run and source](bugs/13_native_campaign_body_parts.md)
mechanized: tools/package-static-geometry.py --units-from-save

### EXP-0026 · 2026-12-10 · ❌→✅ · #wasm #browser
class: wasm-inline-call-arity
**Context:** The menu's WASM callback sent selection state and the intro-script result through one `EM_ASM` call.
**Result:** The emitted callback bound `$0` through `$15`. Accessing `$16` interrupted the Campaign transition in Chromium.
**Lesson:** Send the menu state and script result through separate callbacks when their combined arity exceeds the emitted signature. Re-run the actual menu transition after changing the bridge.
**Repro:** `node tests/browser_mvp.mjs --intro` in headed Chromium opens Campaign and reads the script result after hero confirmation. [Run](testcases/reports/2026-12-10_browser_main_menu.md)
mechanized: tests/browser_mvp.mjs

### EXP-0025 · 2026-12-10 · ❌→✅ · #wasm #build #windows
class: windows-command-length
**Context:** The browser link command preloaded each generated actor resource with its own long absolute path.
**Tried / did:** Added the squad files to those flags, then replaced the per-file actor flags with one staged-directory mapping.
**Result:** The first link failed with `The command line is too long`. The directory mapping linked and Chromium rendered both companions.
**Lesson:** Bundle a staged resource tree with one Emscripten preload mapping and keep each input as a link dependency. Ninja's response file for the objects does not shorten all separately expanded flags.
**Repro:** Build the scene and run `node tests/browser_mvp.mjs --squad` in headed Chromium. [Run](testcases/reports/2026-12-10_browser_squad.md)
**Trigger:** Adding a batch of local WebAssembly resources on Windows.
**Not for:** Bundling resources that need separate virtual roots or distribution rules.
mechanized: platform/web/CMakeLists.txt

### EXP-0024 · 2026-12-10 · ✅ · #browser #webgpu #scenery
class: graphics-command-without-readback
**Context:** The browser loaded static meshes and submitted instanced draws for a saved scene.
**Tried / did:** Compared the canvas before, during and after withholding only those draw calls in the browser test.
**Result:** The 11 batches still represented 224 instances across two captures, even when two tree variants exchanged three instances. Withholding the draws changed the frame and restoring them recovered the pixel hash.
**Lesson:** Check the rendered effect of the layer and measure the invariant independently from the per-capture resource variants.
**Repro:** `$env:KR_BROWSER_HEADED='1'; node tests/browser_mvp.mjs --entrance` after building a captured Entrance save with scenery. [Run](testcases/reports/2026-12-10_browser_scenery.md)
**Trigger:** Adding an independent draw layer to a browser scene with saved objects.
**Not for:** Full visual parity between WebGPU and Win32.
mechanized: tests/browser_mvp.mjs

### EXP-0023 · 2026-12-06 · ❌→✅ · #texture #mmp #assets
class: orientation-not-checked
**Context:** `tools/extract-raster-assets.py` wrote Nival MMP textures to PNG for the owner's upscaling.
**Tried / did:** checked the decoder by a reference SHA-256 of 1971 and by looking at an inventory sheet, a starry sky and a 48×48 icon.
**Result:** ❌ every PNG was upside down — MMP stores rows bottom-up. The reference hash was also taken in file order, and none of the images looked at had an obvious "up"; the owner spotted it on the software cursors. ✅ after flipping rows: portrait 5890 «Abala» upright.
**Lesson:** a hash in storage order and an image without a natural up cannot catch a vertical or horizontal flip. Check one asymmetric subject — a face or text — by eye before handing pictures to a person.
**Repro:** `python -I tools/extract-raster-assets.py`, then open `assets-local/raster/png/Textures/5890.png` — a face, upright.
**Trigger:** writing or changing any decoder that turns game data into pictures (textures, fonts, frames).
**Not for:** data the engine uploads as stored (the WebGPU path keeps file order; its UVs compensate).
none-cheap: no automatic "which way is up" test without a labelled reference image; the Repro is the check.

### EXP-0022 · 2026-12-06 · ❌ · #loop #tokens #codex #subagents
class: parallel-full-context-threads
**Context:** Codex dayloop 10:52–12:00 +03:00 ran gpt-6.2-astra medium as one main thread plus three forked branches (movement, squad, props); the owner's weekly limit went from 40 % to 0 % in about an hour.
**Tried / did:** each fork inherited the main conversation and re-read the full KAIF canon; every model request re-sends the whole context.
**Result:** ❌ ≈ 403 M tokens in 1 h 37 min — 1 356 tool calls × a per-request context that grew from 24 K to 444–512 K (medians 244–293 K). No errors, no compaction, no loop; reasoning was 94 K of 403 M, so the effort level was not the cost — context × requests × threads was.
**Lesson:** In an autonomous loop run ONE thread by default. Parallelism is a budget decision: a subagent gets a short self-contained brief on a fresh context (never a fork of the whole conversation), at most one at a time unless the owner names more, and the loop checks spend before spawning. The model is not the lever: one Sol xhigh thread spent ≈ 90–95 M/h and one Astra medium thread ≈ 97 M/h. Chat length is — every request re-sends the context, so close long chats at a natural cut. Owner's rule: `HOUSE_RULES.md` R4 · KAIF improvement #219.
**Repro:** `python -I tools/codex_token_usage.py 2026-12-06 --since 10:00` prints the four threads and the 402.85 M sum.
**Trigger:** entering `/dayloop` · `/nightloop` · `/autoloop` or spawning a fork/subagent → run the Repro for today first and count threads × median context.
**Not for:** a single short subagent with a narrow brief (≈ 2–5 M tokens per run in the night logs).
none-cheap: a guard that reddens on threads over budget needs a spend receipt inside the loop skills themselves; proposed upstream as KAIF #219 items 5–6. Locally the owner's rule R4 and the Repro command carry it.

### EXP-0021 · 2026-12-06 · ❌→✅ · #browser #webgpu #wasm
class: missing-browser-capability-before-bridge
**Lesson:** Guard the request method before entering Emdawn, then use the adapter callback for the supported-API/no-adapter path. Link the same predicate into each generated entry point and exercise both fault conditions separately.
**Repro:** `npm run test:browser` in headed mode and `node tools/test-ngfx-wasm.mjs` each measure missing API and null-adapter behavior.
**Trigger:** Adding a native-to-browser graphics acquisition entry point.
**Not for:** Full browser or physical GPU compatibility claims.
mechanized: platform/web/webgpu_capability.cpp

### EXP-0019 · 2026-12-06 · ❌→✅ · #browser #dpr #playwright
class: emulated-density-drift
**Lesson:** Calculate raster dimensions using measured `window.devicePixelRatio` before rounding. Run temporary CDP density overrides after the ordinary coordinate cases and keep that session attached until the context closes. Detaching restored the physical density in the failing headed probe.
**Repro:** `npm run test:browser` in headed mode covers DPR 1, 1.25 and 2 plus the live transition at fixed CSS dimensions.
**Trigger:** Extending browser regression to fractional density or CDP device metrics.
**Not for:** Claims about physical touch devices.
mechanized: tests/browser_mvp.mjs

### EXP-0020 · 2026-12-06 · ❌→✅ · #wasm #emscripten #build
class: inline-javascript-tokenization
**Lesson:** A C++ analyzer accepts JavaScript-only punctuation that formatting can split inside `EM_JS`. Run the actual Emscripten link after changing inline JS and use expressions that survive C++ tokenization.
**Repro:** `npm run build:web` parses the generated JS during the link. `npm run test:browser` exercises the embedded capability predicate.
**Trigger:** Formatting or editing a browser macro in C++.
**Not for:** Standalone JavaScript modules played directly in the browser.
mechanized: tools/build.mjs

### EXP-0018 · 2026-12-06 · ✅ · #lint #emscripten
class: cross-target-lint-flags
**Lesson:** Feed the installed Emscripten front-end flags to Clang analysis so WebGPU adapters use the same target, sysroot and package includes. Use pinned staged headers as include roots and keep third-party translation units outside the authored lint scope.
**Repro:** `npm run lint` analyzes the five authored adapter units, comparing staging receipts for the required headers.
**Trigger:** Adding static analysis for an adapter that targets WebAssembly or includes staged sources.
**Not for:** Full analysis of the upstream engine or native-only Windows adapters.
mechanized: tools/lint-adapters.mjs

### EXP-0017 · 2026-12-06 · ❌→✅ · #browser #dpr #layout
class: density-change-without-css-resize
**Lesson:** A fresh browser page at each DPR can miss stale backing pixels on a live density change. Change DPR in the active page and verify that backing dimensions change while CSS bounds stay fixed.
**Repro:** `node tools/test-virtual-layout.mjs` measures the active viewport while changing DPR to 1.25 and 2, then compares it against independent raster reductions.
**Trigger:** Changing canvas sizing, DPR observation or UI scale for both initial load and resizing.
**Not for:** Claims about physical touch hardware or an accepted product layout.
mechanized: tools/test-virtual-layout.mjs

### EXP-0016 · 2026-12-06 · ❌→✅ · #ngfx #webgpu #stencil
class: pass-overwritten-before-readback
**Lesson:** Preserve a separate readback region per GPU state transition. A second stencil pass can overwrite evidence of the first compare. Disabled depth writes need a later enabled comparison to become observable.
**Repro:** `node tools/test-ngfx-wasm.mjs` measures four stencil regions and a separate depth-write patch at both DPRs.
**Trigger:** Adding dependent passes whose early results can disappear before readback.
**Not for:** Claims about depths or stencil states beyond the selected modes.
mechanized: tools/test-ngfx-wasm.mjs

### EXP-0015 · 2026-12-06 · ✅ · #ngfx #webgpu #texture
class: alpha-transfer-masked-by-compositing
**Lesson:** Prove texture copy with raw RGBA readback and asymmetric quadrant data, including nonzero RGB at alpha zero. The same fixture exposes a flipped UV axis and unwanted premultiplication.
**Repro:** `node tools/test-ngfx-wasm.mjs` reports the four copy quadrants and the omitted, missing-source and aliased-source controls at both DPRs.
**Trigger:** Adding a texture sampling or render-target copy path whose alpha feeds a later operation.
**Not for:** Claims about filtered scaling or the browser's final page compositing.
mechanized: tools/test-ngfx-wasm.mjs

### EXP-0014 · 2026-12-06 · ✅ · #ngfx #wasm #webgpu
class: asynchronous-probe-completion
**Lesson:** Emdawn `main` queues a device request. Await a receipt after the error scope and buffer mapping instead of using the return from `callMain` as the test outcome.
**Repro:** `node tools/test-ngfx-wasm.mjs` observes draw readback and separate validation and resource errors at both DPRs.
**Trigger:** Adding an Emscripten probe that starts asynchronous WebGPU work from C++.
**Not for:** The synchronous FileIO and Lua command paths.
mechanized: tools/wasm-probe.mjs

### EXP-0013 · 2026-12-06 · ✅ · #webgpu #ngfx
class: graphics-command-without-readback
**Lesson:** For a packed-color blend probe, choose unequal RGB channels and observe direct offscreen readback. A draw-omission control proves the color needs a draw. A missing-index control checks that the validation signal works.
**Repro:** `node tools/test-ngfx-reference.mjs` prints all three observations at DPR 1 and 2.
**Trigger:** Adding an indexed color-blend path or changing packed vertex formats.
**Not for:** Full-scene reference images, depth/stencil or alpha preservation.
mechanized: tools/test-ngfx-reference.mjs

### EXP-0012 · 2026-12-06 · ✅ · #wasm #lua #staging
class: vm-work-queued
**Lesson:** In this Lua fork, `lua_dostring` reports parsing and queues execution. Drive `lua_executeThreads` before reading the result. Exercise malformed source with the same exception configuration as the success path.
**Repro:** `node tools/test-port-lua.mjs` compares real Win32 and Chromium output for values 42 and 48 and parser exit 3.
**Trigger:** Reusing the pinned VM for an authored script or a later host integration.
**Not for:** Contemporary Lua APIs whose string execution is synchronous.
mechanized: tools/test-port-lua.mjs

### EXP-0011 · 2026-12-06 · ❌→✅ · #mcp #doctor #windows
class: premature-process-input-close
**Lesson:** A stdio MCP peer can stop on EOF after replying to initialization. Sequence requests after their prerequisites and begin shutdown after reading the tools receipt. Keep server-request and client-response IDs separate by message kind.
**Repro:** `node --test tests/doctor_mcp.mjs` exercises the delayed peer, overlapping ping ID and timeouts. `npm run doctor` exercises the installed servers.
**Trigger:** Adding a long-lived stdio protocol check to toolchain preflight.
**Not for:** One-shot tools expecting EOF as the end of one input document.
mechanized: tests/doctor_mcp.mjs

### EXP-0010 · 2026-12-06 · ❌→✅ · #wasm #staging #fileio
class: source-pin-drift
**Lesson:** Read upstream staging inputs by pinned Git blob with replace refs disabled. Report the accepted origin URL instead of resolving a checkout's mutable remote config.
**Repro:** `node tools/test-port-fileio.mjs --stage-only` prints a receipt built twice from the same commit, recording the original and staged hashes and each applied rule.
**Trigger:** Turning a third-party checkout into a replayable staging input.
**Not for:** Snapshots intended to include edits in the current upstream worktree.
mechanized: tools/test-port-fileio.mjs

### EXP-0009 · 2026-12-06 · ❌→✅ · #browser #input #projection
class: twins-missed
**Lesson:** When raised scene geometry covers a different ground tile on screen, test a press on the visible object. Share draw and hit geometry to keep the press aligned.
**Repro:** Run C9 with `$env:KR_BROWSER_HEADED='1'; npm run test:browser`.
mechanized: tests/browser_mvp.mjs

### EXP-0008 · 2026-12-06 · ❌→✅ · #browser #input #resize
class: guard-not-proven-against-threat
**Lesson:** Exercise a viewport change between touch start and release. A completed tap can otherwise reuse CSS coordinates against a different board layout.
**Repro:** Run C9 with `$env:KR_BROWSER_HEADED='1'; npm run test:browser` after `npm run build:web`.
mechanized: tests/browser_mvp.mjs

### EXP-0007 · 2026-12-06 · ❌→✅ · #browser #input #dpr
class: claim-before-evidence
**Lesson:** Compare rendered input at the same CSS position across two DPRs and assert the backing sizes separately. Allow a small tolerance for the reported DPR.
**Repro:** Run `$env:KR_BROWSER_HEADED='1'; npm run test:browser` after `npm run build:web`.
mechanized: tests/browser_mvp.mjs

### EXP-0006 · 2026-12-06 · ✅ · #kaif #codex #windows
class: claim-before-evidence
**Context:** Verifying newly approved Codex hooks after the KAIF 2.10 update.
**Tried / did:** Compared both drive-letter spellings in Codex App Server `hooks/list`. Started an ephemeral CLI chat with the approved spelling.
**Result:** The 18 project hashes matched. The lowercase drive had 18 trusted hooks, the uppercase drive had zero. The new chat returned exit 0 from `--alive`.
**Lesson:** On this Windows setup, the drive-letter spelling affects Codex hook trust. Match the approved workspace path and check a live event.
**Repro:** Query both paths with `hooks/list`, then run `node .kaif/hooks/context-window.mjs --alive` in a fresh Codex chat opened at the approved path.
**Trigger:** Codex reports no hook event after the project hooks were approved.
**Not for:** Kimi or Claude hook approval.
mechanized: .kaif/hooks/context-window.mjs --alive

### EXP-0005 · 2026-12-05 · ✅ · #kaif #kimi #context-window
class: owner-decision-not-applied
**Context:** Updating the project from the KAIF 2.10 prerelease to the stable release.
**Tried / did:** Compared the released window hook with the current Kimi configuration and the project's threshold fixtures.
**Result:** With `auto_compact = false`, Kimi reports the project's cut at 80% and soft closure at 85% of the full window.
**Lesson:** The same Kimi thresholds land at different token counts depending on whether native compaction is enabled.
**Repro:** `node .kaif/hooks/context-window.mjs --selftest`.
**Trigger:** Updating the Kimi window hook or changing its compaction settings.
**Not for:** Codex, which measures its own current thread.
mechanized: .kaif/hooks/context-window.mjs --selftest

### EXP-0004 · 2026-12-05 · ❌→✅ · #browser #windows #input
class: claim-before-evidence
**Context:** Checking how the WebAssembly adapter forwards wheel input.
**Tried / did:** Compared the core delta with the number sent to Playwright.
**Result:** Chromium delivered about −360 CSS pixels for a −120 wheel action. The core matched the DOM event.
**Lesson:** Compare platform wheel input with the event delivered to the canvas. Dispatch a DOM wheel event when the test needs an exact delta and mode.
**Repro:** In Git Bash run `KR_BROWSER_HEADED=1 npm run test:browser` after rebuilding the web target.
mechanized: tests/browser_mvp.mjs

### EXP-0003 · 2026-11-21 · ❌→✅ · #kimi #hooks #context-window #compaction
class: claim-before-evidence
**Context:** Kimi auto-compacted at a displayed 85 % before KAIF started the soft closure.
**Tried / did:** read the official `loop_control`/`token_counting` contract and the live wire; moved Kimi measurement from Stop-only usage to fresh `token_counting.measured` on prompt/tool events.
**Result:** ❌→✅ — 85 % now fires during the turn once; compaction invalidates old counts and a fresh 80 % rearms the cut step. → link: bugs/03
**Lesson:** provider usage, the displayed context count and the internal compaction trigger are different observables; adapt to the actual event stream, not to Claude's transcript shape.
**Repro:** `node .kaif/hooks/context-window.mjs --selftest` — the two Kimi wire cases pass; disabling wire reads makes both red.
**Trigger:** changing context monitoring → inspect `token_counting.measured`, `usage.record` and `context.apply_compaction` in the live wire before choosing a hook event.
**Not for:** inferring Kimi's exact reserved compaction threshold; the docs do not disclose it for this configuration.
mechanized: .kaif/hooks/context-window.mjs --selftest

### EXP-0002 · 2026-11-21 · ❌→✅ · #kimi #hooks #windows
class: shell-lied
**Context:** adapting KAIF skills/hooks and the voice/browser harness to Kimi on Windows.
**Tried / did:** treated copied Claude skills, shell commands and headless browser behavior as working by default; then added
native validators, real Kimi invocation, MCP handshakes and a headed browser run.
**Result:** ❌→✅ — all 37 copied descriptions failed YAML parsing before normalization; after it Kimi listed and invoked them.
Windows console/voice and headless WebGPU assumptions also failed until replaced by observed Kimi/Windows-specific paths.
**Lesson:** an adapter is done at the live client event, not at file copying: parse the payload, call the real path, read the result.
On Windows pass text through files, hide Python with pythonw, and use headed WebGPU where headless has no adapter. → link: plans/01
**Repro:** `npm run kimi:skills && npm run doctor && KR_BROWSER_HEADED=1 npm run test:browser`.
**Trigger:** adapting any agent mechanism → run its native schema and one real event before activation.
**Not for:** claiming every future Kimi/Chrome version behaves identically; re-probe after upgrades.
mechanized: tools/check-kimi-skills.mjs + tools/doctor.mjs + tests/browser_mvp.mjs

### EXP-0001 · 2026-11-21 · ❌ · #kaif #install #checkpoint
class: claim-before-evidence
**Context:** KAIF adaptation — writing the two project maps, then `checkpoint maps`.
**Tried / did:** sent the two map Writes and the checkpoint in ONE batch; one Write was refused ("file modified since
read" — an earlier `sed` had renamed its H1), but the checkpoint had already recorded `maps done`.
**Result:** ❌ — the checkpoint stood true for ~2 minutes while the external map was still the template; caught by
reading the tool results, fixed by Read → Write.
**Lesson:** a checkpoint (or any "done" mark) goes in a LATER call than the writes it vouches for, after their results
are read; and a file edited by a shell command must be Read again before a Write tool call.   → link: (none)
**Repro:** `grep -c "<project root>/" PROJECT_STRUCTURE_EXTERNAL_MAP.md` prints `0` before `checkpoint maps` is run.
**Trigger:** about to run `node .kaif/kaif-core.mjs checkpoint <item>` → first read the results of the writes it covers.
**Not for:** checkpoints that execute their own gate (`placeholders`, `project-name`) — those verify themselves.
mechanized: node .kaif/kaif-core.mjs check
