// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#include "Settings.h"

#include <gtest/gtest.h>

#include <stdexcept>

using namespace Bots;

namespace {

std::string errorOf(const std::function<void()>& run)
{
    try {
        run();
    } catch (const std::runtime_error& error) {
        return error.what();
    }
    return {};
}

} // namespace

TEST(Settings, WordsSplitOnSpacesTabsAndCommas)
{
    EXPECT_EQ(words(" a, b\tc,,d "), (std::vector<std::string>{"a", "b", "c", "d"}));
    EXPECT_TRUE(words("").empty());
}

TEST(Settings, LowerAndTrimAreAscii)
{
    EXPECT_EQ(lower("PlasmaZones-2"), "plasmazones-2");
    EXPECT_EQ(lower("\xC3\x89"), "\xC3\x89") << "bytes past ASCII are left alone";
    EXPECT_EQ(trim(" \t value \r\n"), "value");
}

TEST(Settings, ANumberWithinItsRange)
{
    EXPECT_EQ(settingNumber("K", "60", 60, 3600), 60);
    EXPECT_EQ(errorOf([] {
                  settingNumber("K", "59", 60, 3600);
              }),
              "K: \"59\" is not a number from 60 to 3600");
    EXPECT_FALSE(errorOf([] {
                     settingNumber("K", "6x", 0, 100);
                 }).empty());
}

TEST(Settings, IdsNameTheirKind)
{
    EXPECT_EQ(settingIds("K", "1, 2 3"), (std::set<Snowflake>{1, 2, 3}));
    EXPECT_EQ(errorOf([] {
                  settingId("K", "x");
              }),
              "K: \"x\" is not an id (Developer Mode, right click, Copy ID)");
    EXPECT_EQ(errorOf([] {
                  settingIds("K", "1 x", "channel");
              }),
              "K: \"x\" is not a channel id (Developer Mode, right click, Copy Channel ID)");
}

TEST(Settings, UnknownKeysOfTheBotAreRefused)
{
    const Settings settings = {{"BOT_TOKEN", "t"}, {"PATH", "/bin"}};
    EXPECT_NO_THROW(refuseUnknownKeys(settings, "BOT_", {"BOT_TOKEN"}));
    EXPECT_EQ(errorOf([&] {
                  refuseUnknownKeys(settings, "BOT_", {"BOT_OWNER"});
              }),
              "BOT_TOKEN: no such setting");
    EXPECT_FALSE(errorOf([&] {
                     refuseUnknownKeys(settings, "", {"BOT_TOKEN"});
                 }).empty())
        << "no prefix: every key";
    EXPECT_EQ(setting(settings, "BOT_TOKEN"), "t");
    EXPECT_EQ(setting(settings, "BOT_NONE"), "");
}

TEST(Settings, PlainNames)
{
    EXPECT_TRUE(plainName("phosphor-works.org_2"));
    EXPECT_FALSE(plainName(""));
    EXPECT_FALSE(plainName("a/b"));
    EXPECT_FALSE(plainName(std::string(101, 'a')));
}

TEST(Settings, PairsNameRepositories)
{
    EXPECT_EQ(settingPairs("K", "PZ=PlasmaZones, ag=Afterglow"),
              (std::map<std::string, std::string>{{"pz", "PlasmaZones"}, {"ag", "Afterglow"}}));
    EXPECT_EQ(errorOf([] {
                  settingPairs("K", "pz", "alias=Repository");
              }),
              "K: \"pz\" is not alias=Repository");
    EXPECT_FALSE(errorOf([] {
                     settingPairs("K", "a=b/c");
                 }).empty());
}

TEST(Settings, AFlagIsZeroOrOne)
{
    EXPECT_TRUE(settingFlag("K", "1"));
    EXPECT_FALSE(settingFlag("K", "0"));
    EXPECT_EQ(errorOf([] {
                  settingFlag("K", "yes");
              }),
              "K: \"yes\" is not 0 or 1");
}
