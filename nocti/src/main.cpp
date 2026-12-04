// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

// Nocti: a Claude Code session on Discord as a bot of its own. Claude Code
// starts it as an MCP server on stdio (.mcp.json). --bot names the bot (nocti
// when none); its settings come from ~/.config/<bot>/<bot>.env, or the file
// --env names: docs/NOCTI.md.

#include "Config.h"
#include "Http.h"
#include "Log.h"
#include "McpServer.h"
#include "Nocti.h"
#include "Service.h"
#include "Session.h"
#include "Version.h"

#include <cerrno>
#include <cstdio>
#include <cstring>
#include <exception>
#include <iostream>
#include <string>

int main(int argc, char** argv)
{
    using namespace Nocti;
    std::string envPath;
    std::string id = DefaultBot;
    for (int i = 1; i < argc; ++i) {
        const std::string argument = argv[i];
        if (argument == "--version") {
            std::printf("nocti %s\n", Version);
            return 0;
        }
        if (argument == "--env" && i + 1 < argc)
            envPath = argv[++i];
        else if (argument == "--bot" && i + 1 < argc)
            id = argv[++i];
    }
    if (!validBot(id)) {
        Log::info("nocti", "--bot: \"{}\" is not 1 to 32 lowercase letters, digits and dashes", id);
        return 2;
    }
    if (!hideFromDebuggers()) {
        Log::info(id, "could not keep debuggers out: {}", std::strerror(errno));
        return 1;
    }
    Config config;
    try {
        config = loadConfig(envPath.empty() ? defaultEnvPath(id) : envPath, id);
    } catch (const std::exception& error) {
        Log::info(id, "{}", error.what());
        return 2;
    }
    config.channel = loadsChannel(parentArgs(), id);
    const bool channel = config.channel;
    const std::string instructions = Bot::instructions(config);
    if (instructions.size() > Bot::MaxInstructions) {
        Log::info(id,
                  "the instructions with the persona's voice are {} bytes, and Claude Code cuts them at about {}: "
                  "make ## voice {} bytes shorter",
                  instructions.size(), Bot::MaxInstructions, instructions.size() - Bot::MaxInstructions);
        return 2;
    }
    initHttp();
    std::ios::sync_with_stdio(false);

    McpServer mcp({config.bot, Version, instructions, true, {"claude-code"}, config.relay}, std::cin, std::cout);
    Bot bot(std::move(config), makeCurlTransport(), mcp);
    bot.registerTools();
    // Discord hears nothing until the session is initialized.
    mcp.onInitialized = [&bot] {
        bot.start();
    };
    Log::info(id, "{}",
              !bot.passive() ? "up; waiting for the session"
                  : channel  ? "up, but another session holds the bot; waiting for it"
                             : "up, but this session does not load the bot as a channel");
    mcp.run();
    bot.stop();
    return 0;
}
