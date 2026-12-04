// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#include "Time.h"

#include <chrono>
#include <cstdio>
#include <ctime>
#include <string>

namespace Bots {

std::int64_t unixNow()
{
    return std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch())
        .count();
}

std::int64_t isoSeconds(std::string_view text)
{
    const std::string copy(text);
    std::tm tm{};
    if (std::sscanf(copy.c_str(), "%4d-%2d-%2dT%2d:%2d:%2d", &tm.tm_year, &tm.tm_mon, &tm.tm_mday, &tm.tm_hour,
                    &tm.tm_min, &tm.tm_sec)
        != 6)
        return 0;
    tm.tm_year -= 1900;
    tm.tm_mon -= 1;
    return std::int64_t(timegm(&tm));
}

} // namespace Bots
