// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#include "RepoNames.h"

#include <gtest/gtest.h>

using Bots::RepoNames;

TEST(RepoNames, AnyCaseGivesGitHubsSpelling)
{
    RepoNames names;
    names.add("PlasmaZones");
    EXPECT_EQ(names.resolve("plasmazones"), "PlasmaZones");
    EXPECT_EQ(names.resolve("PLASMAZONES"), "PlasmaZones");
    EXPECT_EQ(names.resolve("afterglow"), std::nullopt);
}

TEST(RepoNames, AliasesAndTagsLeadToARepository)
{
    RepoNames names;
    names.add("PlasmaZones");
    names.alias("plasma-zones", "PlasmaZones"); // a forum tag
    names.alias("pz", "plasma-zones"); // an alias of the tag
    EXPECT_EQ(names.resolve("PZ"), "PlasmaZones");
    names.alias("loop", "loop");
    EXPECT_EQ(names.resolve("loop"), std::nullopt);
    names.alias("gone", "Archived");
    EXPECT_EQ(names.resolve("gone"), std::nullopt) << "an alias of an unknown repository";
}
