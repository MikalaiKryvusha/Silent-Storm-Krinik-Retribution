# Bug 11 — Updating actor state replaces the structured HUD

**Build:** `2689589` before the HUD changes.

**Environment:** Windows 11, headed Chromium, local Entrance build.

**Evidence:** The HUD probe reported zero separate AP elements on the baseline.

**Severity:** S2

## Description

The actor-state callback replaced the container's text and removed its separate name, AP and turn fields. Their CSS grid and independent font sizes could no longer apply.

## Steps to reproduce

1. Open a browser build of Entrance in Chromium.
2. Observe the lower-left actor panel. Run `node tests/browser_mvp.mjs --hud` with `KR_BROWSER_HEADED=1` to check the individual fields.

## Expected result

The name, points and mode have their own fields. They retain their styles when stance and points change.

## Actual result

The old callback wrote to the parent element's `textContent`. The probe found no separate AP element.

## Status · DONE · 2026-12-10

The callback now updates the leaf fields and keeps the command label and its target pose in sync. The status banner's text writes target its plain-text container.

Hygiene: Static analysis passed.

Functional run: The player panel retained its fields and showed the expected AP and stance after a click in both desktop viewport sizes. [Run report](../testcases/reports/2026-12-10_entrance_hud.md)
