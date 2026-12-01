// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <string>
#include <string_view>

/// The bot's agent card (RFC 0001 of agent-tools, section 9): a Markdown file whose first lines are what the bot
/// answers to `introduce`.
namespace Nocti::Card {

/// The most lines an introduction shows.
inline constexpr int MaxLines = 6;

/// What `/<command> introduce` and an `[ask] introduce` answer: the card's link, when it names one that its first
/// lines do not show, then its first lines, MaxLines at most. A line is a paragraph or a list item, its wrapped
/// lines joined; headings and blank lines are skipped. It fits in @p limit bytes. Empty for a card with no text.
std::string introduction(std::string_view card, std::size_t limit = 2000);

/// Whether @p text is an `[ask] introduce`: its first line, past the mentions before it, is that header.
bool asksIntroduce(std::string_view text);

} // namespace Nocti::Card
