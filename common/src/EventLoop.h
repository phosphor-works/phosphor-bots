// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "GatewaySession.h"

#include <atomic>
#include <condition_variable>
#include <deque>
#include <functional>
#include <mutex>
#include <string>

namespace Bots {

/// A service bot's thread: the gateway's dispatches, jobs from other threads
/// and the bot's own rounds, one at a time, so that the bot needs no lock of
/// its own.
class EventLoop
{
public:
    using Handler = std::function<void(const GatewayEvent&)>;
    using Step = std::function<void()>;

    /// @p bot names it in the log; @p userAgent: as Discord's.
    EventLoop(std::string token, std::string bot, std::string userAgent);

    /// Connects to the gateway and runs, on this thread: each dispatch through
    /// @p handle, each queued job, and @p tick at least once a second; until
    /// stop(), or until Discord refuses the bot for good. @p started runs once
    /// the gateway starts; @p stopping before the jobs still queued run and the
    /// gateway closes. 0, or 1 when Discord refused the bot (the log says why).
    int run(const Handler& handle, const Step& tick, const Step& started = {}, const Step& stopping = {});
    /// Ends run() (from any thread).
    void stop();
    /// Hands a dispatch to run() (the gateway does; the tests may).
    void post(GatewayEvent event);
    /// Runs @p job on run()'s thread. False when the loop is stopping.
    bool queue(std::function<void()> job);
    /// Whether run() runs: before, a job may run on the caller's thread.
    bool running() const
    {
        return m_running;
    }

private:
    std::string m_token;
    std::string m_bot;
    std::string m_userAgent;
    std::mutex m_mutex;
    std::condition_variable m_wake;
    std::deque<GatewayEvent> m_events;
    std::deque<std::function<void()>> m_jobs;
    std::string m_fatal;
    bool m_stop = false;
    std::atomic<bool> m_running{false};
};

} // namespace Bots
