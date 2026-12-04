// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "Discord.h"

#include <map>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace Bots {

/// A bot's settings: environment keys and their values.
using Settings = std::map<std::string, std::string>;
/// The keys a bot knows.
using KnownKeys = std::set<std::string, std::less<>>;

/// Throws std::runtime_error "KEY: why".
[[noreturn]] void settingError(std::string_view key, std::string_view why);

/// The process's environment (a service's env file, as rc.subr exports it).
Settings processEnvironment();

/// Refuses a key that starts with @p prefix and is not in @p known: a typo
/// stops the bot instead of being ignored. An empty prefix checks every key.
void refuseUnknownKeys(const Settings& settings, std::string_view prefix, const KnownKeys& known);

/// The value of @p key, empty when it is not set.
std::string setting(const Settings& settings, std::string_view key);

/// The words of a list: separated by spaces, tabs or commas.
std::vector<std::string> words(std::string_view text);
/// @p text in ASCII lowercase.
std::string lower(std::string_view text);
/// @p text without the white space at its ends.
std::string trim(std::string_view text);
/// The same, as a view of @p text: keep @p text alive while it is used.
std::string_view trimView(std::string_view text);

/// A whole number from @p low to @p high, else settingError.
long settingNumber(std::string_view key, std::string_view text, long low, long high);
/// 0 or 1, else settingError.
bool settingFlag(std::string_view key, std::string_view text);
/// A Discord id, else settingError. @p kind names it in the error ("channel":
/// "a channel id", with Discord's Copy Channel ID).
Snowflake settingId(std::string_view key, std::string_view text, std::string_view kind = {});
/// The ids of a list (words()).
std::set<Snowflake> settingIds(std::string_view key, std::string_view text, std::string_view kind = {});

/// A GitHub-style name: 1 to 100 ASCII letters, digits, '-', '_' and '.'.
bool plainName(std::string_view text);
/// The pairs of a list (words()) written name=Repository, both plain names:
/// the name in lowercase to the repository. @p form names the form in the error.
std::map<std::string, std::string> settingPairs(std::string_view key, std::string_view text,
                                                std::string_view form = "name=Repository");

} // namespace Bots
