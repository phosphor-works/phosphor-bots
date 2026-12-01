// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#include "Card.h"

#include <cctype>
#include <vector>

namespace Nocti::Card {

namespace {

std::string_view trim(std::string_view text)
{
    while (!text.empty() && std::isspace(static_cast<unsigned char>(text.front())))
        text.remove_prefix(1);
    while (!text.empty() && std::isspace(static_cast<unsigned char>(text.back())))
        text.remove_suffix(1);
    return text;
}

/// A list item's first line: "- ", "* ", "+ " or "1. ".
bool startsItem(std::string_view line)
{
    if (line.size() >= 2 && (line[0] == '-' || line[0] == '*' || line[0] == '+') && line[1] == ' ')
        return true;
    std::size_t digits = 0;
    while (digits < line.size() && std::isdigit(static_cast<unsigned char>(line[digits])))
        ++digits;
    return digits > 0 && digits + 1 < line.size() && (line[digits] == '.' || line[digits] == ')')
        && line[digits + 1] == ' ';
}

/// The first http or https address in @p text, a Markdown link's or a bare one.
std::string firstLink(std::string_view text)
{
    std::size_t at = std::string_view::npos;
    for (const std::string_view scheme : {"https://", "http://"}) {
        const auto found = text.find(scheme);
        if (found != std::string_view::npos && (at == std::string_view::npos || found < at))
            at = found;
    }
    if (at == std::string_view::npos)
        return {};
    std::size_t end = at;
    while (end < text.size() && !std::isspace(static_cast<unsigned char>(text[end])) && text[end] != ')'
           && text[end] != '>' && text[end] != ']')
        ++end;
    return std::string(text.substr(at, end - at));
}

} // namespace

std::string introduction(std::string_view card, std::size_t limit)
{
    std::vector<std::string> lines;
    bool open = false; // the last line read continues into the next
    bool fenced = false;
    std::size_t at = 0;
    while (at <= card.size()) {
        const auto end = card.find('\n', at);
        const std::string_view raw = card.substr(at, end == std::string_view::npos ? std::string_view::npos : end - at);
        at = end == std::string_view::npos ? card.size() + 1 : end + 1;
        const std::string_view line = trim(raw);
        if (line.starts_with("```")) {
            fenced = !fenced;
            open = false;
            continue;
        }
        if (fenced || line.empty() || line.starts_with('#') || line.starts_with("<!--")) {
            open = false;
            continue;
        }
        if (open && !startsItem(line) && !line.starts_with('|')) {
            lines.back() += ' ';
            lines.back() += line;
            continue;
        }
        if (static_cast<int>(lines.size()) == MaxLines)
            break;
        lines.emplace_back(line);
        open = !line.starts_with('|');
    }
    std::string shown;
    for (const auto& line : lines)
        shown += (shown.empty() ? "" : "\n") + line;
    const std::string link = firstLink(card);
    std::string out = link.empty() || shown.find(link) != std::string::npos ? shown : link + "\n" + shown;
    if (out.size() > limit) {
        // Whole lines first; a first line longer than the limit is cut, never in a UTF-8 letter.
        const auto cut = out.rfind('\n', limit);
        std::size_t keep = cut == std::string::npos || cut == 0 ? limit : cut;
        while (keep > 0 && keep < out.size() && (static_cast<unsigned char>(out[keep]) & 0xC0) == 0x80)
            --keep;
        out.resize(keep);
    }
    return out;
}

bool asksIntroduce(std::string_view text)
{
    std::string_view rest = trim(text);
    // The mentions that address it: <@id>, <@!id>, <@&id>.
    while (rest.starts_with("<@")) {
        const auto close = rest.find('>');
        if (close == std::string_view::npos)
            return false;
        rest = trim(rest.substr(close + 1));
    }
    const std::string_view first = trim(rest.substr(0, rest.find('\n')));
    std::string lower;
    for (const char c : first)
        lower += char(std::tolower(static_cast<unsigned char>(c)));
    if (!lower.starts_with("[ask]"))
        return false;
    return trim(std::string_view(lower).substr(5)) == "introduce";
}

} // namespace Nocti::Card
