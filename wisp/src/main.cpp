// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

// Wisp: phosphor-works' Discord bot. Its settings come from the environment
// (the service exports its env file): docs/WISP.md.

#include "Config.h"
#include "Http.h"
#include "Service.h"
#include "Version.h"
#include "Wisp.h"

#include <memory>

int main(int argc, char** argv)
{
    using namespace Wisp;
    return serviceMain(argc, argv, "wisp", Version, [](const Settings& settings) {
        auto bot = std::make_shared<Bot>(parseConfig(settings), makeCurlTransport(), makeCurlTransport());
        return ServiceBot{[bot] {
                              return bot->run();
                          },
                          [bot] {
                              bot->stop();
                          }};
    });
}
