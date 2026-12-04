// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#include "EventLoop.h"

#include <gtest/gtest.h>

using Bots::EventLoop;

TEST(EventLoop, AStoppedLoopTakesNoJob)
{
    EventLoop loop("t", "test", "agent");
    EXPECT_FALSE(loop.running()) << "before run(), a job runs on the caller's thread";
    EXPECT_TRUE(loop.queue([] { }));
    loop.stop();
    EXPECT_FALSE(loop.queue([] { })) << "a bot that stops answers at once";
}
