// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#include "EventLoop.h"

#include "Gateway.h"
#include "Log.h"

#include <chrono>

namespace Bots {

EventLoop::EventLoop(std::string token, std::string bot, std::string userAgent)
    : m_token(std::move(token))
    , m_bot(std::move(bot))
    , m_userAgent(std::move(userAgent))
{
}

int EventLoop::run(const Handler& handle, const Step& tick, const Step& started, const Step& stopping)
{
    Gateway gateway(
        m_token, m_bot, m_userAgent,
        [this](GatewayEvent event) {
            post(std::move(event));
        },
        [this](const std::string& reason) {
            {
                const std::lock_guard lock(m_mutex);
                m_fatal = reason;
                m_stop = true;
            }
            m_wake.notify_one();
        });
    gateway.start();
    m_running = true;
    if (started)
        started();
    while (true) {
        std::deque<GatewayEvent> events;
        std::deque<std::function<void()>> jobs;
        {
            std::unique_lock lock(m_mutex);
            m_wake.wait_for(lock, std::chrono::seconds(1), [this] {
                return !m_events.empty() || !m_jobs.empty() || m_stop;
            });
            if (m_stop)
                break;
            events.swap(m_events);
            jobs.swap(m_jobs);
        }
        for (const auto& event : events)
            handle(event);
        for (auto& job : jobs)
            job();
        if (tick)
            tick();
    }
    if (stopping)
        stopping();
    m_running = false;
    // A job still waiting gets its answer: the bot is going.
    std::deque<std::function<void()>> jobs;
    {
        const std::lock_guard lock(m_mutex);
        jobs.swap(m_jobs);
    }
    for (auto& job : jobs)
        job();
    gateway.stop();
    if (!m_fatal.empty()) {
        Log::info(m_bot, "stopped: {}", m_fatal);
        return 1;
    }
    return 0;
}

void EventLoop::stop()
{
    {
        const std::lock_guard lock(m_mutex);
        m_stop = true;
    }
    m_wake.notify_one();
}

void EventLoop::post(GatewayEvent event)
{
    {
        const std::lock_guard lock(m_mutex);
        m_events.push_back(std::move(event));
    }
    m_wake.notify_one();
}

bool EventLoop::queue(std::function<void()> job)
{
    {
        const std::lock_guard lock(m_mutex);
        if (m_stop)
            return false;
        m_jobs.push_back(std::move(job));
    }
    m_wake.notify_one();
    return true;
}

} // namespace Bots
