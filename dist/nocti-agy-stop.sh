#!/bin/sh
# SPDX-FileCopyrightText: 2026 Phosphor Works Team
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Antigravity Stop hook for a nocti bot. Keeps discord_next armed when a turn
# finishes idle while the bot is running. The first argument names the bot
# (--bot), nocti when none. Reads the hook JSON on stdin and prints {} or a
# continue decision on stdout.
bot="${1:-nocti}"
case "$bot" in
    *[!a-z0-9-]* | -* | "")
        printf '{}\n'
        exit 0
        ;;
esac
line="${XDG_STATE_HOME:-$HOME/.local/state}/$bot/line"
if [ -z "$(find "$line" -mmin -10 2>/dev/null)" ]; then
    printf '{}\n'
    exit 0
fi
exec python3 -I -c '
import json, sys
try:
    data = json.load(sys.stdin)
except Exception:
    print("{}")
    sys.exit(0)
if (
    data.get("terminationReason") == "NO_TOOL_CALL"
    and data.get("fullyIdle") is True
    and not data.get("continuationActive")
):
    print(json.dumps({
        "decision": "continue",
        "reason": "Call discord_next with the last seq so you stay listening on Discord.",
    }))
else:
    print("{}")
'
