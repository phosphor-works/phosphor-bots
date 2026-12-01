// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#include "People.h"

#include <gtest/gtest.h>

#include <filesystem>

#include <unistd.h>

using namespace Nocti;

TEST(People, Levels)
{
    std::int64_t now = 1'000'000;
    People people(1, {2}, "", [&] {
        return now;
    });
    EXPECT_EQ(people.level(1), Level::Owner);
    EXPECT_EQ(people.level(2), Level::Trusted);
    EXPECT_EQ(people.level(3), Level::Stranger);
    people.allow(3, "Sam", 3600);
    EXPECT_EQ(people.level(3), Level::Allowed);
    EXPECT_EQ(people.describe(3), "allowed until " + utcTime(now + 3600));
    now += 3600;
    EXPECT_EQ(people.level(3), Level::Stranger) << "the allow ran out";
}

TEST(People, Weights)
{
    std::int64_t now = 1'000'000;
    People people(1, {2}, "", [&] {
        return now;
    });
    people.allow(3, "Sam", 0);
    for (int i = 0; i < 10; ++i)
        EXPECT_TRUE(people.take(3));
    EXPECT_FALSE(people.take(3)) << "10 an hour for someone allowed";
    EXPECT_EQ(people.heard(3), "10 of 10 this hour");
    now += 3600;
    EXPECT_TRUE(people.take(3));
    for (int i = 0; i < 100; ++i)
        EXPECT_TRUE(people.take(1)) << "the owner is never limited";
    EXPECT_FALSE(people.take(9)) << "a stranger has no weight";
}

TEST(People, KeptBetweenRuns)
{
    const auto path = std::filesystem::temp_directory_path() / ("nocti-people-" + std::to_string(::getpid()) + ".json");
    {
        People people(1, {2}, path.string());
        people.untrust(2);
        people.trust(4);
        people.allow(5, "Kim", 0);
    }
    People again(1, {2}, path.string());
    EXPECT_EQ(again.level(2), Level::Stranger) << "untrusted though NOCTI_TRUSTED lists them";
    EXPECT_EQ(again.level(4), Level::Trusted);
    EXPECT_EQ(again.level(5), Level::Allowed);
    EXPECT_EQ(std::filesystem::status(path).permissions() & std::filesystem::perms::all,
              std::filesystem::perms::owner_read | std::filesystem::perms::owner_write);
    std::filesystem::remove(path);
}

TEST(People, IceAndStrikes)
{
    std::int64_t now = 1'000'000;
    People people(1, {2}, "", [&] {
        return now;
    });
    people.allow(3, "Sam", 0);
    EXPECT_FALSE(people.freeze(1)) << "never the owner";
    EXPECT_FALSE(people.freeze(2)) << "never someone he trusts";
    EXPECT_EQ(people.freeze(3), now + 7200) << "2 hours the first time";
    EXPECT_TRUE(people.iced(3));
    now += 7200;
    EXPECT_FALSE(people.iced(3));
    EXPECT_EQ(people.freeze(3), now + 86400) << "a day after another within 7 days";
    EXPECT_EQ(people.strikes(3), 2);
    EXPECT_TRUE(people.unfreeze(3));
    EXPECT_FALSE(people.iced(3));
    EXPECT_EQ(people.strikes(3), 2) << "the strikes stay";
    now += 8 * 86400;
    EXPECT_EQ(people.strikes(3), 0);
    EXPECT_EQ(people.freeze(9), now + 7200) << "a stranger too";
}

TEST(People, AnAgentHasItsOwnWeight)
{
    std::int64_t now = 1'000'000;
    People people(1, {2}, "", [&] {
        return now;
    });
    EXPECT_FALSE(people.makeAgent(6, "Bot", 3));
    EXPECT_EQ(people.level(6), Level::Agent);
    EXPECT_EQ(people.describe(6), "agent");
    for (int i = 0; i < 3; ++i)
        EXPECT_TRUE(people.take(6));
    EXPECT_FALSE(people.take(6)) << "its weight, not 30 nor 10";
    EXPECT_EQ(people.heard(6), "3 of 3 this hour");
    people.allow(7, "Other", 0);
    EXPECT_TRUE(people.makeAgent(6, "Bot", 50)) << "it replaces the weight";
    EXPECT_EQ(people.weight(6), 50);
    people.makeAgent(7, "Other", 5);
    EXPECT_EQ(people.level(7), Level::Agent) << "an agent's weight wins over an allow";
    EXPECT_TRUE(people.removeAgent(7));
    EXPECT_EQ(people.level(7), Level::Allowed);
    EXPECT_FALSE(people.removeAgent(7));
    EXPECT_EQ(people.makeAgent(8, "Big", 1000), std::nullopt);
    EXPECT_EQ(people.weight(8), MaxAgentWeight);
}

TEST(People, AgentsAreKeptBetweenRuns)
{
    const auto path = std::filesystem::temp_directory_path() / ("nocti-agents-" + std::to_string(::getpid()) + ".json");
    {
        People people(1, {}, path.string());
        people.makeAgent(6, "Bot", 12);
        people.makeAgent(7, "Gone", 4);
        people.removeAgent(7);
    }
    People again(1, {}, path.string());
    EXPECT_EQ(again.level(6), Level::Agent);
    EXPECT_EQ(again.weight(6), 12);
    EXPECT_EQ(again.agents().at(6).name, "Bot");
    EXPECT_EQ(again.level(7), Level::Stranger);
    std::filesystem::remove(path);
}
