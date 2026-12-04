// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <cstdint>
#include <string_view>

namespace Bots {

/// The time now, in Unix seconds.
std::int64_t unixNow();

/// "2026-11-18T21:00:00Z" (GitHub's and Discord's form) as Unix seconds; 0
/// when it is not that form.
std::int64_t isoSeconds(std::string_view text);

} // namespace Bots
