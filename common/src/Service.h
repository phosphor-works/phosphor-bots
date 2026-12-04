// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "Settings.h"

#include <functional>

namespace Bots {

/// Keeps the process's memory and environment, where the tokens are, from
/// debuggers of its own user: PROC_TRACE_CTL on FreeBSD, not dumpable on
/// Linux. False (errno set) when the kernel refused.
bool hideFromDebuggers();

/// Runs @p run on this thread while another waits for SIGTERM, SIGINT or
/// SIGHUP and then calls @p stop. Returns what @p run returned. Call it before
/// any other thread starts: the signals are blocked for every thread made
/// after.
int runUntilSignalled(const char* name, const std::function<int()>& run, const std::function<void()>& stop);

/// What serviceMain() runs: the bot's run() and stop().
struct ServiceBot
{
    std::function<int()> run;
    std::function<void()> stop;
};

/// A service bot's main(): `--version` prints "BOT VERSION"; debuggers are
/// kept out; HTTP is set up; @p start makes the bot from the environment's
/// settings (an exception: its message goes to the log, exit 2); then the bot
/// runs until a signal (runUntilSignalled()).
int serviceMain(int argc, char** argv, const char* bot, const char* version,
                const std::function<ServiceBot(const Settings&)>& start);

} // namespace Bots
