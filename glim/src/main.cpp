// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

// Glim: files posts of phosphor-works' Discord help forum as GitHub issues,
// when someone mentions it. Its settings come from the environment (the
// service exports its env file): docs/GLIM.md.

#include "Config.h"
#include "Files.h"
#include "GitHubApp.h"
#include "Glim.h"
#include "Http.h"
#include "Service.h"
#include "Version.h"

#include <format>
#include <memory>
#include <stdexcept>

int main(int argc, char** argv)
{
    using namespace Glim;
    return serviceMain(argc, argv, "glim", Version, [](const Settings& settings) {
        Config config = parseConfig(settings);
        std::string error;
        const auto key = readFile(config.appKeyPath, &error);
        if (!key)
            throw std::runtime_error(
                std::format("GLIM_APP_KEY: {}: {}", config.appKeyPath, error.empty() ? "no such file" : error));
        auto app = std::make_shared<GitHubApp>(config.appId, *key, config.org, githubUserAgent("glim", Version),
                                               makeCurlTransport());
        auto bot = std::make_shared<Bot>(std::move(config), makeCurlTransport(), makeCurlTransport(), [app] {
            return app->token();
        });
        return ServiceBot{[bot] {
                              return bot->run();
                          },
                          [bot] {
                              bot->stop();
                          }};
    });
}
