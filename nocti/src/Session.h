// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <string>
#include <vector>

namespace Nocti {

/// Whether the Claude Code session whose command line is @p args loads the bot
/// @p bot as a channel: `server:BOT` after `--channels` or
/// `--dangerously-load-development-channels`. Claude Code tells an MCP server
/// nothing of it, so its command line is all there is. True when @p args is
/// not Claude Code's, or empty: then nothing is known, and the bot behaves as
/// before.
bool loadsChannel(const std::vector<std::string>& args, const std::string& bot);

/// The command line of this process's parent (Linux, /proc); empty when it
/// cannot be read.
std::vector<std::string> parentArgs();

} // namespace Nocti
