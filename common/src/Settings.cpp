// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#include "Settings.h"

#include <algorithm>
#include <charconv>
#include <format>
#include <stdexcept>

extern char** environ;

namespace Bots {

void settingError(std::string_view key, std::string_view why)
{
    throw std::runtime_error(std::format("{}: {}", key, why));
}

Settings processEnvironment()
{
    Settings out;
    for (char** entry = environ; entry && *entry; ++entry) {
        const std::string_view text(*entry);
        if (const auto equals = text.find('='); equals != std::string_view::npos)
            out.emplace(std::string(text.substr(0, equals)), std::string(text.substr(equals + 1)));
    }
    return out;
}

void refuseUnknownKeys(const Settings& settings, std::string_view prefix, const KnownKeys& known)
{
    for (const auto& [key, value] : settings) {
        if (key.starts_with(prefix) && !known.contains(key))
            settingError(key, "no such setting");
    }
}

std::string setting(const Settings& settings, std::string_view key)
{
    const auto it = settings.find(std::string(key));
    return it == settings.end() ? std::string() : it->second;
}

std::vector<std::string> words(std::string_view text)
{
    const auto separator = [](char c) {
        return c == ' ' || c == ',' || c == '\t';
    };
    std::vector<std::string> out;
    std::size_t i = 0;
    while (i < text.size()) {
        while (i < text.size() && separator(text[i]))
            ++i;
        const std::size_t start = i;
        while (i < text.size() && !separator(text[i]))
            ++i;
        if (i > start)
            out.emplace_back(text.substr(start, i - start));
    }
    return out;
}

std::string lower(std::string_view text)
{
    std::string out(text);
    std::transform(out.begin(), out.end(), out.begin(), [](char c) {
        return c >= 'A' && c <= 'Z' ? char(c - 'A' + 'a') : c;
    });
    return out;
}

std::string_view trimView(std::string_view text)
{
    const auto space = [](char c) {
        return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\v' || c == '\f';
    };
    while (!text.empty() && space(text.front()))
        text.remove_prefix(1);
    while (!text.empty() && space(text.back()))
        text.remove_suffix(1);
    return text;
}

std::string trim(std::string_view text)
{
    return std::string(trimView(text));
}

long settingNumber(std::string_view key, std::string_view text, long low, long high)
{
    long value = 0;
    const auto [end, ec] = std::from_chars(text.data(), text.data() + text.size(), value);
    if (ec != std::errc{} || end != text.data() + text.size() || value < low || value > high)
        settingError(key, std::format("\"{}\" is not a number from {} to {}", text, low, high));
    return value;
}

bool settingFlag(std::string_view key, std::string_view text)
{
    if (text != "0" && text != "1")
        settingError(key, std::format("\"{}\" is not 0 or 1", text));
    return text == "1";
}

Snowflake settingId(std::string_view key, std::string_view text, std::string_view kind)
{
    const auto value = parseSnowflake(text);
    if (!value) {
        if (kind.empty())
            settingError(key, std::format("\"{}\" is not an id (Developer Mode, right click, Copy ID)", text));
        std::string title(kind);
        title.front() = title.front() >= 'a' && title.front() <= 'z' ? char(title.front() - 'a' + 'A') : title.front();
        settingError(key,
                     std::format("\"{}\" is not a {} id (Developer Mode, right click, Copy {} ID)", text, kind, title));
    }
    return *value;
}

std::set<Snowflake> settingIds(std::string_view key, std::string_view text, std::string_view kind)
{
    std::set<Snowflake> out;
    for (const auto& word : words(text))
        out.insert(settingId(key, word, kind));
    return out;
}

bool plainName(std::string_view text)
{
    return !text.empty() && text.size() <= 100 && std::all_of(text.begin(), text.end(), [](char c) {
        return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' || c == '_'
            || c == '.';
    });
}

std::map<std::string, std::string> settingPairs(std::string_view key, std::string_view text, std::string_view form)
{
    std::map<std::string, std::string> out;
    for (const auto& pair : words(text)) {
        const auto equals = pair.find('=');
        if (equals == std::string::npos || !plainName(pair.substr(0, equals)) || !plainName(pair.substr(equals + 1)))
            settingError(key, std::format("\"{}\" is not {}", pair, form));
        out[lower(pair.substr(0, equals))] = pair.substr(equals + 1);
    }
    return out;
}

} // namespace Bots
