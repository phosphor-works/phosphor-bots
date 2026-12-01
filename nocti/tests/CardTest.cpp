// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#include "Card.h"

#include <gtest/gtest.h>

using namespace Nocti;

namespace {

const std::string Sample = R"(<!-- SPDX-License-Identifier: CC0-1.0 -->
# Lumen

The agent card of Lumen.

- **Account:** Lumen, run by nocti
  ([example/bots](https://github.com/example/bots), C++).
- **Owner:** sam.
- **Main persona:** Lumen,
  a model in Claude Code.
- **Others:** none.
- **What it does:** reads and answers.
- **What it may not:** merge.
- **How to reach it:** a mention.

## Response time

| field | Lumen |
| --- | --- |
)";

} // namespace

TEST(NoctiCard, TheFirstSixLinesWithTheirWrappedLinesJoined)
{
    EXPECT_EQ(Card::introduction(Sample),
              "The agent card of Lumen.\n"
              "- **Account:** Lumen, run by nocti "
              "([example/bots](https://github.com/example/bots), C++).\n"
              "- **Owner:** sam.\n"
              "- **Main persona:** Lumen, a model in Claude Code.\n"
              "- **Others:** none.\n"
              "- **What it does:** reads and answers.");
}

TEST(NoctiCard, TheLinkComesFirstWhenTheLinesDoNotShowIt)
{
    const std::string card =
        "# Lumen\n\nA bot.\n\n1. one\n2. two\n3. three\n4. four\n5. five\n6. six\n\n"
        "Code: <https://example.org/bots>\n";
    EXPECT_EQ(Card::introduction(card), "https://example.org/bots\nA bot.\n1. one\n2. two\n3. three\n4. four\n5. five");
    EXPECT_EQ(Card::introduction("# Lumen\n\nA bot with no link.\n"), "A bot with no link.");
    EXPECT_EQ(Card::introduction("# Lumen only\n\n## And headings\n"), "");
}

TEST(NoctiCard, ItFitsTheLimitInWholeLines)
{
    const std::string card = "A first line.\n\n" + std::string(100, 'x') + "\n";
    EXPECT_EQ(Card::introduction(card, 50), "A first line.");
    EXPECT_EQ(Card::introduction("é" + std::string(60, 'y'), 1), "") << "never half a letter";
    EXPECT_LE(Card::introduction(std::string(3000, 'z')).size(), 2000u);
}

TEST(NoctiCard, AnAskIntroduceIsItsFirstLinePastTheMentions)
{
    EXPECT_TRUE(Card::asksIntroduce("[ask] introduce"));
    EXPECT_TRUE(Card::asksIntroduce("<@900> [ask] introduce\nWho are you?"));
    EXPECT_TRUE(Card::asksIntroduce("<@&800>  <@!900>\n[ASK]  Introduce  "));
    EXPECT_FALSE(Card::asksIntroduce("[ask] introduce yourself and the team"));
    EXPECT_FALSE(Card::asksIntroduce("<@900> please [ask] introduce"));
    EXPECT_FALSE(Card::asksIntroduce("[answer] introduce"));
    EXPECT_FALSE(Card::asksIntroduce("<@900> hello\n[ask] introduce"));
    EXPECT_FALSE(Card::asksIntroduce("<@900"));
}
