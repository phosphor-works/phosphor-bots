// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <optional>
#include <string>

#include <nlohmann/json.hpp>

namespace Bots {

/// The state a bot kept at @p path: a JSON object whose "format" is
/// @p format. Nothing when it is missing, cannot be read or is of another
/// format; the log says which, and the bot starts with nothing kept.
std::optional<nlohmann::json> loadJsonState(const std::string& path, int format);

/// Writes @p state to @p path atomically (writeFileAtomically), mode 600.
bool saveJsonState(const std::string& path, const nlohmann::json& state);

} // namespace Bots
