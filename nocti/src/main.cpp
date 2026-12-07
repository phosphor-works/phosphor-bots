// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

// Nocti: a Claude Code or Antigravity session on Discord as a bot of its own.
// The client starts it as an MCP server on stdio. --bot names the bot (nocti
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
#include <cstdlib>
#include <cstring>
#include <exception>
#include <iostream>
#include <string>

int main(int argc, char** argv)
{
    using namespace Nocti;
    std::string envPath;
    std::string id = DefaultBot;
    bool forceActive = false;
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
        else if (argument == "--active")
            forceActive = true;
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
    const char* activeVar = std::getenv("NOCTI_ACTIVE");
    const SessionActivation session = detectSession(parentArgs(), id, activeVar ? activeVar : "", forceActive);
    config.channel = session.channel;
    config.pull = session.pull;
    config.harness = session.harness;
    const bool active = config.channel || config.pull;
    const std::string instructions = Bot::instructions(config);
    for (const char* client : {"claude-code", "antigravity-client"}) {
        const std::string text = Bot::instructions(config, client);
        if (text.size() > Bot::MaxInstructions) {
            Log::info(id,
                      "the instructions for {} are {} bytes, and clients cut them at about {}: "
                      "make ## voice {} bytes shorter",
                      client, text.size(), Bot::MaxInstructions, text.size() - Bot::MaxInstructions);
            return 2;
        }
    }
    initHttp();
    std::ios::sync_with_stdio(false);

    const Config instructionsConfig = config;
    McpServer::Options mcpOptions;
    mcpOptions.name = config.bot;
    mcpOptions.version = Version;
    mcpOptions.instructions = instructions;
    mcpOptions.channel = config.channel;
    mcpOptions.clients = {"claude-code", "antigravity-client"};
    mcpOptions.permission = config.channel && config.relay;
    mcpOptions.tasks = true;
    mcpOptions.instructionsFor = [instructionsConfig](const std::string& client) {
        return Bot::instructions(instructionsConfig, client);
    };
    McpServer mcp(std::move(mcpOptions), std::cin, std::cout);
    Bot bot(std::move(config), makeCurlTransport(), mcp);
    bot.registerTools();
    // Discord hears nothing until the session is initialized.
    mcp.onInitialized = [&bot] {
        bot.start();
    };
    Log::info(id, "{}",
              !bot.passive() ? "up; waiting for the session"
                  : active   ? "up, but another session holds the bot; waiting for it"
                             : "up, but this session does not activate the bot");
    mcp.run();
    bot.stop();
    return 0;
}
