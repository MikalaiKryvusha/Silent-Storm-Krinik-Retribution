# Test run report — Voice request rendering

**Created:** 2026-12-10 16:03 +03:00 · **Run by:** Codex · **Build:** `00e840a` with the local voice command

## 1. Work

Verify the entry point specified by [R6](../../HOUSE_RULES.md#r6-зови-владельца-голосом-когда-требуется-его-участие).

## 2. Contour

Windows 11, local Silero Russian voice, Glass chime, FFmpeg and a UTF-8 test phrase. The test selects file output.

## 3. Runs

| Moment (+03:00) | Command | Result |
|---|---|---|
| 2026-12-10 16:01 | `node tools/call-owner.mjs --file build/voice-synthesis-check.txt --out build/voice-synthesis-check.wav` | 0, emitted a 6.56 s, 48 kHz mono PCM WAV. |
| 2026-12-10 16:02 | `ffmpeg -hide_banner -i build/voice-synthesis-check.wav -af volumedetect -f null NUL` | Signal measured at −23.6 dB mean and −1.0 dB peak. |

## 4. Checks

Hygiene: FFprobe identified the audio stream. FFmpeg measured the signal.

Functional run: Rendered the actual Russian phrase with the installed Silero and Glass engine via the project command. Read the resulting WAV duration and level. Playback is a separate mode for the owner's next call.

## 5. Found

None.

## 6. Traces

`build/voice-synthesis-check.wav`.

## 7. Verdict

Pass on local voice rendering.
