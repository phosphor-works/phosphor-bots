// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#include "Config.h"

#include <algorithm>
#include <cctype>
#include <format>
#include <stdexcept>

namespace Wisp {

namespace {

constexpr std::string_view Prefix = "WISP_";

const Bots::KnownKeys KnownKeys = {
    "WISP_TOKEN",        "WISP_ORG",           "WISP_REPOS",          "WISP_ALIASES",
    "WISP_DEFAULT_REPO", "WISP_CHANNEL_REPOS", "WISP_CHANNELS",       "WISP_CARDS_PRS",
    "WISP_CARDS_ISSUES", "WISP_FEED",          "WISP_STATE",          "WISP_POLL_SECONDS",
    "WISP_CLOSED_HOURS", "WISP_REPLY_DAYS",    "WISP_MAX_REFERENCES", "WISP_ICON_URL",
};

} // namespace

Config parseConfig(const Settings& env)
{
    refuseUnknownKeys(env, Prefix, KnownKeys);
    const auto get = [&](std::string_view key) {
        return setting(env, key);
    };

    Config config;
    config.token = get("WISP_TOKEN");
    if (config.token.empty())
        settingError("WISP_TOKEN", "needed: the Discord bot's token");
    config.githubToken = get("GITHUB_TOKEN");

    if (const auto org = get("WISP_ORG"); !org.empty()) {
        if (!plainName(org))
            settingError("WISP_ORG", std::format("\"{}\" is not an organization's name", org));
        config.org = org;
    }
    for (auto& repo : words(get("WISP_REPOS"))) {
        if (!plainName(repo))
            settingError("WISP_REPOS", std::format("\"{}\" is not a repository's name", repo));
        config.repos.push_back(std::move(repo));
    }
    config.aliases = settingPairs("WISP_ALIASES", get("WISP_ALIASES"), "alias=Repository");
    if (const auto repo = get("WISP_DEFAULT_REPO"); !repo.empty()) {
        if (!plainName(repo))
            settingError("WISP_DEFAULT_REPO", std::format("\"{}\" is not a repository's name", repo));
        config.defaultRepo = repo;
    }
    for (const auto& pair : words(get("WISP_CHANNEL_REPOS"))) {
        const auto equals = pair.find('=');
        if (equals == std::string::npos || !plainName(pair.substr(equals + 1)))
            settingError("WISP_CHANNEL_REPOS", std::format("\"{}\" is not channel=Repository", pair));
        config.channelRepos[settingId("WISP_CHANNEL_REPOS", pair.substr(0, equals), "channel")] =
            pair.substr(equals + 1);
    }
    config.channels = settingIds("WISP_CHANNELS", get("WISP_CHANNELS"), "channel");

    const auto optionalChannel = [&](std::string_view key) -> std::optional<Snowflake> {
        const auto value = get(key);
        if (value.empty())
            return std::nullopt;
        return settingId(key, value, "channel");
    };
    config.cardsPulls = optionalChannel("WISP_CARDS_PRS");
    config.cardsIssues = optionalChannel("WISP_CARDS_ISSUES");
    config.feed = optionalChannel("WISP_FEED");
    if (config.cardsWanted() && config.githubToken.empty())
        settingError("GITHUB_TOKEN", "needed by the cards and the feed (60 questions an hour without it are too few)");

    config.statePath = get("WISP_STATE");
    config.iconUrl = get("WISP_ICON_URL");
    if (!config.iconUrl.empty() && !config.iconUrl.starts_with("https://"))
        settingError("WISP_ICON_URL", "an address that starts with https://");
    if (const auto value = get("WISP_POLL_SECONDS"); !value.empty())
        config.pollInterval = std::chrono::seconds(settingNumber("WISP_POLL_SECONDS", value, 10, 3600));
    if (const auto value = get("WISP_CLOSED_HOURS"); !value.empty())
        config.closedKeep = std::chrono::hours(settingNumber("WISP_CLOSED_HOURS", value, 0, 24 * 30));
    if (const auto value = get("WISP_REPLY_DAYS"); !value.empty())
        config.replyFollow = std::chrono::hours(24 * settingNumber("WISP_REPLY_DAYS", value, 0, 30));
    if (const auto value = get("WISP_MAX_REFERENCES"); !value.empty())
        config.maxReferences = std::size_t(settingNumber("WISP_MAX_REFERENCES", value, 1, 10));
    return config;
}

} // namespace Wisp
