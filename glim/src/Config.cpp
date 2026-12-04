// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#include "Config.h"

#include <algorithm>
#include <cctype>
#include <format>
#include <stdexcept>

namespace Glim {

namespace {

const Bots::KnownKeys KnownKeys = {
    "GLIM_TOKEN",       "GLIM_APP_ID",      "GLIM_APP_KEY",      "GLIM_ORG",      "GLIM_FORUMS",   "GLIM_TAG_REPOS",
    "GLIM_ALIASES",     "GLIM_STAFF_ROLES", "GLIM_SOLVED_TAG",   "GLIM_LABELS",   "GLIM_STATE",    "GLIM_POLL_SECONDS",
    "GLIM_TEXT_LIMIT",  "GLIM_FILES_DIR",   "GLIM_FILES_URL",    "GLIM_FILE_MIB", "GLIM_POST_MIB", "GLIM_STAFF_LISTEN",
    "GLIM_ACCESS_TEAM", "GLIM_ACCESS_AUD",  "GLIM_STAFF_EMAILS",
};

} // namespace

Config parseConfig(const Settings& env)
{
    refuseUnknownKeys(env, "GLIM_", KnownKeys);
    const auto get = [&](std::string_view key) {
        return setting(env, key);
    };
    Config config;
    config.token = get("GLIM_TOKEN");
    if (config.token.empty())
        settingError("GLIM_TOKEN", "needed: the Discord bot's token");
    config.appId = get("GLIM_APP_ID");
    if (config.appId.empty() || !std::all_of(config.appId.begin(), config.appId.end(), ::isdigit))
        settingError("GLIM_APP_ID", "needed: the GitHub App's id, a number (its settings page, About)");
    config.appKeyPath = get("GLIM_APP_KEY");
    if (config.appKeyPath.empty() || config.appKeyPath.front() != '/')
        settingError("GLIM_APP_KEY", "needed: the absolute path of the GitHub App's private key (.pem)");
    if (const auto org = get("GLIM_ORG"); !org.empty()) {
        if (!plainName(org))
            settingError("GLIM_ORG", std::format("\"{}\" is not an organization's name", org));
        config.org = org;
    }
    config.forums = settingIds("GLIM_FORUMS", get("GLIM_FORUMS"), "channel");
    if (config.forums.empty())
        settingError("GLIM_FORUMS", "needed: the forum channel ids whose posts it files (#help)");
    config.tagRepos = settingPairs("GLIM_TAG_REPOS", get("GLIM_TAG_REPOS"));
    config.aliases = settingPairs("GLIM_ALIASES", get("GLIM_ALIASES"));
    config.staffRoles = settingIds("GLIM_STAFF_ROLES", get("GLIM_STAFF_ROLES"), "role");
    if (env.contains("GLIM_SOLVED_TAG"))
        config.solvedTag = lower(get("GLIM_SOLVED_TAG"));
    config.labels = words(get("GLIM_LABELS"));
    config.statePath = get("GLIM_STATE");
    if (const auto value = get("GLIM_POLL_SECONDS"); !value.empty())
        config.pollInterval = std::chrono::seconds(settingNumber("GLIM_POLL_SECONDS", value, 60, 3600));
    if (const auto value = get("GLIM_TEXT_LIMIT"); !value.empty())
        config.textLimit = std::size_t(settingNumber("GLIM_TEXT_LIMIT", value, 1024, 60000));
    config.filesDir = get("GLIM_FILES_DIR");
    config.filesUrl = get("GLIM_FILES_URL");
    while (config.filesUrl.ends_with('/'))
        config.filesUrl.pop_back();
    if (!config.filesDir.empty() && config.filesDir.front() != '/')
        settingError("GLIM_FILES_DIR", "an absolute path");
    if (config.filesDir.empty() != config.filesUrl.empty())
        settingError(config.filesDir.empty() ? "GLIM_FILES_DIR" : "GLIM_FILES_URL",
                     "GLIM_FILES_DIR and GLIM_FILES_URL go together");
    if (!config.filesUrl.empty() && !config.filesUrl.starts_with("https://"))
        settingError("GLIM_FILES_URL", "an address that starts with https://");
    if (const auto value = get("GLIM_FILE_MIB"); !value.empty())
        config.fileLimit = std::size_t(settingNumber("GLIM_FILE_MIB", value, 1, 500)) << 20;
    if (const auto value = get("GLIM_POST_MIB"); !value.empty())
        config.postLimit = std::size_t(settingNumber("GLIM_POST_MIB", value, 1, 2000)) << 20;
    config.staffListen = get("GLIM_STAFF_LISTEN");
    config.accessTeam = get("GLIM_ACCESS_TEAM");
    config.accessAud = get("GLIM_ACCESS_AUD");
    for (const auto& email : words(get("GLIM_STAFF_EMAILS")))
        config.staffEmails.insert(lower(email));
    if (!config.staffListen.empty()) {
        if (config.staffListen.find(':') == std::string::npos)
            settingError("GLIM_STAFF_LISTEN", "an address and a port: 10.17.0.7:8090");
        if (config.accessTeam.empty() || !plainName(config.accessTeam))
            settingError("GLIM_ACCESS_TEAM", "needed by GLIM_STAFF_LISTEN: the Zero Trust team's name");
        if (config.accessAud.empty())
            settingError("GLIM_ACCESS_AUD", "needed by GLIM_STAFF_LISTEN: the Access application's AUD tag");
        if (config.filesDir.empty())
            settingError("GLIM_FILES_DIR", "needed by GLIM_STAFF_LISTEN: the issues page reads it");
    }
    return config;
}

} // namespace Glim
