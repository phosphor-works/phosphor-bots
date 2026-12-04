// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#include "JsonFile.h"

#include "Files.h"
#include "Log.h"

#include <utility>

namespace Bots {

std::optional<nlohmann::json> loadJsonState(const std::string& path, int format)
{
    std::string error;
    const auto text = readFile(path, &error);
    if (!text) {
        if (!error.empty())
            Log::info("state", "{}: {}; starting with nothing kept", path, error);
        return std::nullopt;
    }
    nlohmann::json json = nlohmann::json::parse(*text, nullptr, false);
    if (!json.is_object() || json.value("format", 0) != format) {
        Log::info("state", "{}: not a state this version reads; starting with nothing kept", path);
        return std::nullopt;
    }
    // in_place: a json would also convert itself to an optional, and some versions say it is ambiguous.
    return std::optional<nlohmann::json>(std::in_place, std::move(json));
}

bool saveJsonState(const std::string& path, const nlohmann::json& state)
{
    return writeFileAtomically(path, state.dump() + "\n");
}

} // namespace Bots
