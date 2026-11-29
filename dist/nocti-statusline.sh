#!/bin/sh
# SPDX-FileCopyrightText: 2026 Phosphor Works Team
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Prints a bot's line ("nocti: work until 18:00, approves Sam until 26/11 14:07")
# for Claude Code's status line, while a session runs the bot. The first
# argument names the bot (--bot), nocti when none. A running bot writes the line
# again each 5 minutes, so a line older than 10 is a stopped one's. Claude
# Code's JSON on stdin is not needed.
bot="${1:-nocti}"
case "$bot" in
    *[!a-z0-9-]* | -* | "") exit 0 ;;
esac
line="${XDG_STATE_HOME:-$HOME/.local/state}/$bot/line"
if [ -n "$(find "$line" -mmin -10 2>/dev/null)" ]; then
    cat "$line"
fi
exit 0
