// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <map>
#include <optional>
#include <string>
#include <string_view>

namespace Bots {

/// The repositories a bot knows, by name in any case, and the other names
/// people use for them (aliases, forum tags).
class RepoNames
{
public:
    /// A repository, in GitHub's spelling.
    void add(const std::string& repo);
    /// Another name for @p target: a repository, or another alias.
    void alias(std::string_view name, const std::string& target);
    /// GitHub's spelling of the repository @p name names, through at most a
    /// few aliases; nothing when it names none it knows.
    std::optional<std::string> resolve(std::string_view name) const;

private:
    std::map<std::string, std::string> m_repos; ///< lowercase -> GitHub's spelling
    std::map<std::string, std::string> m_aliases; ///< lowercase -> its target
};

} // namespace Bots
