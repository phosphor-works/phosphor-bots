// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#include "Session.h"

#include <gtest/gtest.h>

using Nocti::loadsChannel;

TEST(Session, TheDevelopmentFlagNamesTheBot)
{
    EXPECT_TRUE(loadsChannel({"/opt/claude-code/bin/claude", "--dangerously-load-development-channels", "server:nocti"},
                             "nocti"));
    EXPECT_FALSE(loadsChannel({"/opt/claude-code/bin/claude", "--dangerously-load-development-channels", "server:phee"},
                              "nocti"))
        << "another bot's channel";
}

TEST(Session, SeveralChannelsInOneFlag)
{
    EXPECT_TRUE(loadsChannel({"claude", "--channels", "server:phee", "server:nocti", "--model", "opus"}, "nocti"));
    EXPECT_TRUE(loadsChannel({"claude", "--channels=server:phee,server:nocti"}, "nocti"));
    EXPECT_TRUE(
        loadsChannel({"claude", "--dangerously-load-development-channels", "server:phee server:nocti"}, "nocti"));
    EXPECT_FALSE(loadsChannel({"claude", "--channels", "server:phee", "--resume", "server:nocti"}, "nocti"))
        << "the values end at the next option";
    EXPECT_FALSE(loadsChannel({"claude", "--channels", "server:nocti-two"}, "nocti"));
}

TEST(Session, ClaudeCodeWithoutTheFlag)
{
    EXPECT_FALSE(loadsChannel({"/opt/claude-code/bin/claude", "--dangerously-skip-permissions"}, "nocti"));
    EXPECT_FALSE(loadsChannel({"claude"}, "nocti"));
}

TEST(Session, NothingKnownKeepsTheBot)
{
    EXPECT_TRUE(loadsChannel({}, "nocti")) << "no command line";
    EXPECT_TRUE(loadsChannel({"/usr/bin/node", "cli.js"}, "nocti")) << "not Claude Code itself";
}
