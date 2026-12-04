// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#include "Session.h"

#include <filesystem>
#include <fstream>
#include <iterator>
#include <string_view>

#include <unistd.h>

namespace Nocti {

namespace {

constexpr std::string_view ChannelFlags[] = {"--channels", "--dangerously-load-development-channels"};

bool namesBot(std::string_view value, const std::string& bot)
{
    const std::string wanted = "server:" + bot;
    std::size_t at = 0;
    while (at <= value.size()) {
        std::size_t end = value.find_first_of(", ", at);
        if (end == std::string_view::npos)
            end = value.size();
        if (value.substr(at, end - at) == wanted)
            return true;
        at = end + 1;
    }
    return false;
}

} // namespace

bool loadsChannel(const std::vector<std::string>& args, const std::string& bot)
{
    if (args.empty() || std::filesystem::path(args.front()).filename() != "claude")
        return true;
    for (std::size_t i = 1; i < args.size(); ++i) {
        const std::string_view arg = args[i];
        for (const std::string_view flag : ChannelFlags) {
            if (arg.starts_with(flag) && arg.size() > flag.size() && arg[flag.size()] == '=') {
                if (namesBot(arg.substr(flag.size() + 1), bot))
                    return true;
            } else if (arg == flag) {
                // Its values run to the next option.
                for (std::size_t j = i + 1; j < args.size() && !args[j].starts_with("-"); ++j) {
                    if (namesBot(args[j], bot))
                        return true;
                }
            }
        }
    }
    return false;
}

std::vector<std::string> parentArgs()
{
    std::ifstream file("/proc/" + std::to_string(::getppid()) + "/cmdline", std::ios::binary);
    if (!file)
        return {};
    const std::string text{std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
    std::vector<std::string> out;
    std::size_t at = 0;
    while (at < text.size()) {
        std::size_t end = text.find('\0', at);
        if (end == std::string::npos)
            end = text.size();
        out.emplace_back(text, at, end - at);
        at = end + 1;
    }
    return out;
}

} // namespace Nocti
