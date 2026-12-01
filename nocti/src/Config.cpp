// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#include "Config.h"

#include "Card.h"
#include "Files.h"
#include "Outbound.h"

#include <cctype>
#include <charconv>
#include <cstdlib>
#include <filesystem>
#include <format>
#include <stdexcept>

#include <sys/stat.h>

namespace Nocti {

namespace {

const std::set<std::string> KnownKeys = {
    "NOCTI_TOKEN",          "NOCTI_OWNER",       "NOCTI_TRUSTED",        "NOCTI_CHANNELS",       "NOCTI_DIRECT",
    "NOCTI_DIRECT_MINUTES", "NOCTI_GREET_HOURS", "NOCTI_GREET_PER_HOUR", "NOCTI_RELAY",          "NOCTI_NAME",
    "NOCTI_COMMAND",        "NOCTI_PERSONA",     "NOCTI_ROLES",          "NOCTI_AGENT_CHANNELS", "NOCTI_AGENT_FLOOR",
    "NOCTI_ADMIN_ROLE",     "NOCTI_CARD"};

[[noreturn]] void fail(const std::string& what)
{
    throw std::runtime_error(what);
}

std::string trim(std::string text)
{
    text.erase(0, text.find_first_not_of(" \t\r"));
    text.erase(text.find_last_not_of(" \t\r") + 1);
    return text;
}

std::set<Snowflake> ids(const std::string& key, const std::string& value)
{
    std::set<Snowflake> out;
    std::size_t at = 0;
    while (at <= value.size()) {
        const auto comma = value.find(',', at);
        const std::string word = trim(value.substr(at, comma == std::string::npos ? std::string::npos : comma - at));
        if (!word.empty()) {
            const auto id = parseSnowflake(word);
            if (!id)
                fail(std::format("{}: \"{}\" is not an id (Developer Mode, right click, Copy ID)", key, word));
            out.insert(*id);
        }
        if (comma == std::string::npos)
            break;
        at = comma + 1;
    }
    return out;
}

std::string environment(const char* name)
{
    const char* value = std::getenv(name);
    return value ? value : "";
}

std::string home()
{
    const std::string value = environment("HOME");
    if (value.empty())
        fail("HOME is not set");
    return value;
}

/// Discord's rule for a command's name, kept to ASCII.
bool validCommand(const std::string& command)
{
    if (command.empty() || command.size() > 32)
        return false;
    for (const char c : command)
        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_'))
            return false;
    return true;
}

/// A name that cannot ping, format or break a line: 1 to 32 bytes.
bool validName(const std::string& name)
{
    if (name.empty() || name.size() > 32 || name.front() == ' ' || name.back() == ' ')
        return false;
    for (const char c : name)
        if (static_cast<unsigned char>(c) < 0x20 || c == 0x7f || c == '@' || c == '#' || c == ':' || c == '`'
            || c == '<' || c == '>' || c == '{' || c == '}' || c == '*' || c == '_' || c == '~' || c == '|')
            return false;
    return true;
}

} // namespace

bool validBot(const std::string& bot)
{
    if (bot.empty() || bot.size() > 32 || bot.front() == '-')
        return false;
    for (const char c : bot)
        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-'))
            return false;
    return true;
}

std::map<std::string, std::string> parseEnvText(const std::string& text)
{
    std::map<std::string, std::string> out;
    std::size_t at = 0;
    int number = 0;
    while (at < text.size()) {
        const auto end = text.find('\n', at);
        const std::string line = trim(text.substr(at, end == std::string::npos ? std::string::npos : end - at));
        at = end == std::string::npos ? text.size() : end + 1;
        ++number;
        if (line.empty() || line.front() == '#')
            continue;
        const auto equals = line.find('=');
        if (equals == std::string::npos || equals == 0)
            fail(std::format("line {}: not NAME=VALUE", number));
        const std::string key = trim(line.substr(0, equals));
        std::string value = trim(line.substr(equals + 1));
        if (value.size() >= 2 && (value.front() == '"' || value.front() == '\'') && value.back() == value.front())
            value = value.substr(1, value.size() - 2);
        if (out.contains(key))
            fail(std::format("line {}: {} is set twice", number, key));
        out[key] = value;
    }
    return out;
}

Config parseConfig(const std::map<std::string, std::string>& values, const std::string& bot)
{
    if (!validBot(bot))
        fail(std::format("--bot: \"{}\" is not 1 to 32 lowercase letters, digits and dashes", bot));
    for (const auto& [key, value] : values) {
        if (!KnownKeys.contains(key))
            fail(std::format("{}: no such setting", key));
    }
    const auto get = [&](const char* key) {
        const auto it = values.find(key);
        return it == values.end() ? std::string() : it->second;
    };
    Config config;
    config.bot = bot;
    config.name = bot;
    config.name.front() = char(std::toupper(static_cast<unsigned char>(config.name.front())));
    config.command = bot;
    if (const auto name = get("NOCTI_NAME"); !name.empty()) {
        if (!validName(name))
            fail(std::format("NOCTI_NAME: \"{}\" is not 1 to 32 bytes with no control letter nor any of @#:`<>{{}}*_~|",
                             name));
        config.name = name;
    }
    if (const auto command = get("NOCTI_COMMAND"); !command.empty()) {
        if (!validCommand(command))
            fail(std::format("NOCTI_COMMAND: \"{}\" is not 1 to 32 lowercase letters, digits, dashes and underscores",
                             command));
        config.command = command;
    }
    config.personaPath = get("NOCTI_PERSONA");
    config.cardPath = get("NOCTI_CARD");
    config.token = get("NOCTI_TOKEN");
    if (config.token.empty())
        fail("NOCTI_TOKEN: needed, the Discord bot's token");
    const auto owner = parseSnowflake(get("NOCTI_OWNER"));
    if (!owner)
        fail("NOCTI_OWNER: needed, the owner's Discord user id");
    config.owner = *owner;
    config.trusted = ids("NOCTI_TRUSTED", get("NOCTI_TRUSTED"));
    config.trusted.erase(config.owner);
    config.channels = ids("NOCTI_CHANNELS", get("NOCTI_CHANNELS"));
    config.roles = ids("NOCTI_ROLES", get("NOCTI_ROLES"));
    config.agentChannels = ids("NOCTI_AGENT_CHANNELS", get("NOCTI_AGENT_CHANNELS"));
    if (const auto list = get("NOCTI_AGENT_CHANNELS"); !config.agentChannels.empty()) {
        const auto first = trim(list.substr(0, list.find(',')));
        config.firstAgentChannel = parseSnowflake(first).value_or(*config.agentChannels.begin());
    }
    if (const auto role = get("NOCTI_ADMIN_ROLE"); !role.empty()) {
        const auto id = parseSnowflake(role);
        if (!id)
            fail(std::format("NOCTI_ADMIN_ROLE: \"{}\" is not an id (Developer Mode, right click, Copy ID)", role));
        config.adminRole = *id;
    }
    if (const auto direct = get("NOCTI_DIRECT"); !direct.empty()) {
        if (direct != "0" && direct != "1")
            fail(std::format("NOCTI_DIRECT: \"{}\" is not 0 or 1", direct));
        config.direct = direct == "1";
    }
    if (const auto minutes = get("NOCTI_DIRECT_MINUTES"); !minutes.empty()) {
        int value = 0;
        const auto [end, ec] = std::from_chars(minutes.data(), minutes.data() + minutes.size(), value);
        if (ec != std::errc{} || end != minutes.data() + minutes.size() || value < 10 || value > 120)
            fail(std::format("NOCTI_DIRECT_MINUTES: \"{}\" is not a number from 10 to 120", minutes));
        config.directMinutes = value;
    }
    const auto ranged = [&](const char* key, int low, int high, int& into) {
        const auto text = get(key);
        if (text.empty())
            return;
        int value = 0;
        const auto [end, ec] = std::from_chars(text.data(), text.data() + text.size(), value);
        if (ec != std::errc{} || end != text.data() + text.size() || value < low || value > high)
            fail(std::format("{}: \"{}\" is not a number from {} to {}", key, text, low, high));
        into = value;
    };
    ranged("NOCTI_GREET_HOURS", 1, 720, config.greetHours);
    ranged("NOCTI_GREET_PER_HOUR", 0, 100, config.greetPerHour);
    ranged("NOCTI_AGENT_FLOOR", 0, 100, config.agentFloor);
    if (const auto relay = get("NOCTI_RELAY"); !relay.empty()) {
        if (relay != "0" && relay != "1")
            fail(std::format("NOCTI_RELAY: \"{}\" is not 0 or 1", relay));
        config.relay = relay == "1";
    }
    return config;
}

std::string defaultEnvPath(const std::string& bot)
{
    const std::string base = environment("XDG_CONFIG_HOME");
    return std::format("{}/{}/{}.env", base.empty() ? home() + "/.config" : base, bot, bot);
}

Config loadConfig(const std::string& path, const std::string& bot)
{
    struct stat status{};
    if (::stat(path.c_str(), &status) != 0)
        fail(std::format("{}: no such file (see docs/NOCTI.md, Install)", path));
    if (status.st_mode & 077)
        fail(std::format("{}: mode {:o}, which other users may read; chmod 600 it", path, status.st_mode & 0777));
    std::string error;
    const auto text = readFile(path, &error);
    if (!text)
        fail(std::format("{}: {}", path, error));
    Config config;
    try {
        config = parseConfig(parseEnvText(*text), bot);
    } catch (const std::runtime_error& problem) {
        fail(std::format("{}: {}", path, problem.what()));
    }
    if (!config.personaPath.empty()) {
        std::filesystem::path persona = config.personaPath;
        if (persona.is_relative())
            persona = std::filesystem::path(path).parent_path() / persona;
        config.persona = loadPersona(persona.string());
    }
    if (!config.cardPath.empty()) {
        std::filesystem::path card = config.cardPath;
        if (card.is_relative())
            card = std::filesystem::path(path).parent_path() / card;
        const auto cardText = readFile(card.string(), &error);
        if (!cardText)
            fail(std::format("NOCTI_CARD: {}: {}", card.string(), error));
        const std::string introduction = Card::introduction(*cardText);
        if (introduction.empty())
            fail(std::format("NOCTI_CARD: {}: no text to introduce the bot with", card.string()));
        // introduce goes out with no one's check mark, as a direct post does.
        const auto hits = Outbound::check(introduction, config.token, environment("HOME"));
        if (!hits.empty())
            fail(std::format("NOCTI_CARD: {}: its introduction hits the outbound rule {} (line {}, column {})",
                             card.string(), hits[0].rule, hits[0].line, hits[0].column));
        config.card = *cardText;
    }
    const std::string state = environment("XDG_STATE_HOME");
    const std::string cache = environment("XDG_CACHE_HOME");
    config.stateDir = (state.empty() ? home() + "/.local/state" : state) + "/" + bot;
    config.cacheDir = (cache.empty() ? home() + "/.cache" : cache) + "/" + bot;
    return config;
}

} // namespace Nocti
