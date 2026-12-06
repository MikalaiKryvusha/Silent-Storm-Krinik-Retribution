"""Per-session token usage of Codex rollouts for one day — the receipt behind a usage-limit question.

Reads `~/.codex/sessions/YYYY/MM/DD/*.jsonl` (Codex writes a `token_count` event after every model
request) and prints, per session: model and effort, UTC span, tool calls, total tokens, the
per-request input context (first / median / max) and identical repeated calls; then the day's sum.
A session with many requests and a large per-request context is what spends a usage limit: every
request re-sends the whole conversation. Parallel threads multiply it (EXPERIENCE.md EXP-0022).

Usage: python -I tools/codex_token_usage.py [YYYY-MM-DD] [--since HH:MM]
       (both in local time: the sessions folder is the local day; --since keeps sessions active after it)

[TESTED: 2026-12-06 · run on the 2026-12-06 rollouts with --since 10:00; four parallel
 gpt-6.2-astra medium threads 10:35-12:00 +03:00 printed 135.8M + 96.2M + 78.3M + 82.4M total
 tokens, matching the raw token_count events; the night sessions (21:04-01:11 UTC) were excluded]
"""

import collections
import datetime
import glob
import io
import json
import os
import statistics
import sys


def session_usage(path):
    """Fold one rollout file into its usage summary; tolerate a truncated last line."""
    usage = None
    models = collections.Counter()
    calls = collections.Counter()
    contexts = []
    first = last = None
    with open(path, encoding="utf-8") as stream:
        for line in stream:
            try:
                event = json.loads(line)
            except ValueError:
                continue  # Codex may still be writing the last line.
            stamp = event.get("timestamp")
            if stamp:
                first = first or stamp
                last = stamp
            payload = event.get("payload") or {}
            kind = event.get("type")
            if kind == "turn_context":
                effort = payload.get("effort") or (payload.get("reasoning") or {}).get("effort")
                models[f"{payload.get('model')} {effort}"] += 1
            elif kind == "response_item" and payload.get("type") in ("function_call", "custom_tool_call"):
                calls[str(payload.get("arguments") or payload.get("input"))] += 1
            elif kind == "event_msg" and payload.get("type") == "token_count":
                info = payload.get("info") or {}
                if info.get("total_token_usage"):
                    usage = info["total_token_usage"]
                request = (info.get("last_token_usage") or {}).get("input_tokens")
                if request:
                    contexts.append(request)
    return usage, models, calls, contexts, first, last


def main(argv):
    sys.stdout = io.TextIOWrapper(sys.stdout.buffer, encoding="utf-8")
    day = datetime.date.today().isoformat()
    since = ""
    rest = list(argv)
    while rest:
        arg = rest.pop(0)
        if arg == "--since" and rest:
            since = rest.pop(0)
        else:
            day = arg
    folder = os.path.join(os.path.expanduser("~"), ".codex", "sessions", *day.split("-"))
    # Codex stamps events in UTC while the folder is the local day: compare full UTC instants,
    # never bare HH:MM (a 21:04 UTC session of the local night would pass a 07:00 filter).
    cutoff = ""
    if since:
        local = datetime.datetime.fromisoformat(f"{day}T{since}").astimezone()
        cutoff = local.astimezone(datetime.timezone.utc).strftime("%Y-%m-%dT%H:%M")
    totals = collections.Counter()
    for path in sorted(glob.glob(os.path.join(folder, "*.jsonl"))):
        usage, models, calls, contexts, first, last = session_usage(path)
        if not usage or (cutoff and (last or "")[:16] < cutoff):
            continue
        repeats = sum(count - 1 for count in calls.values() if count > 1)
        context = (f"context first {contexts[0]} median {int(statistics.median(contexts))} max {max(contexts)}"
                   if contexts else "context n/a")
        print(f"{os.path.basename(path)[8:27]}  {', '.join(models) or 'model n/a'}  "
              f"{(first or '')[11:16]}-{(last or '')[11:16]} UTC  calls {sum(calls.values())} "
              f"(identical repeats {repeats})  total {usage.get('total_tokens', 0):,}  "
              f"cached {usage.get('cached_input_tokens', 0):,}  out {usage.get('output_tokens', 0):,}  {context}")
        for key, value in usage.items():
            totals[key] += value or 0
    print("SUM " + "  ".join(f"{key} {value:,}" for key, value in sorted(totals.items())))


if __name__ == "__main__":
    main(sys.argv[1:])
