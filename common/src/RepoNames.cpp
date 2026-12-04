// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#include "RepoNames.h"

#include "Settings.h"

namespace Bots {

void RepoNames::add(const std::string& repo)
{
    m_repos[lower(repo)] = repo;
}

void RepoNames::alias(std::string_view name, const std::string& target)
{
    m_aliases[lower(name)] = target;
}

std::optional<std::string> RepoNames::resolve(std::string_view name) const
{
    std::string key = lower(name);
    // An alias may name a tag's name, which names a repository; a loop ends.
    for (int hop = 0; hop < 4; ++hop) {
        if (const auto known = m_repos.find(key); known != m_repos.end())
            return known->second;
        const auto alias = m_aliases.find(key);
        if (alias == m_aliases.end())
            return std::nullopt;
        key = lower(alias->second);
    }
    return std::nullopt;
}

} // namespace Bots
