// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#include "State.h"

#include "JsonFile.h"

namespace Wisp {

using Json = nlohmann::json;

namespace {

constexpr int Format = 1;

std::string id(Snowflake value)
{
    return std::to_string(value);
}

} // namespace

Json toJson(const State& state)
{
    Json cards = Json::object();
    for (const auto& [key, card] : state.cards) {
        cards[key] = {{"channel", id(card.channel)}, {"message", id(card.message)}, {"drawn", card.drawn},
                      {"activity", card.activity},   {"posted", card.postedAt},     {"closed", card.closedAt}};
    }
    Json replies = Json::array();
    for (const auto& reply : state.replies) {
        Json references = Json::array();
        for (const auto& reference : reply.references)
            references.push_back({{"repo", reference.repo}, {"number", reference.number}});
        replies.push_back({{"channel", id(reply.channel)},
                           {"message", id(reply.message)},
                           {"source", id(reply.source)},
                           {"references", references},
                           {"drawn", reply.drawn},
                           {"at", reply.at}});
    }
    Json repos = Json::object();
    for (const auto& [name, repo] : state.repos)
        repos[name] = {{"head", repo.head}, {"releases", repo.releases}};
    Json comments = Json::object();
    for (const auto& [key, comment] : state.latestComments) {
        comments[key] = {{"issue", comment.issue},
                         {"author", comment.author},
                         {"body", comment.body},
                         {"url", comment.url},
                         {"created", comment.createdAt}};
    }
    return {{"format", Format}, {"cards", cards}, {"replies", replies}, {"repos", repos}, {"comments", comments}};
}

State stateFromJson(const Json& json)
{
    State state;
    if (!json.is_object() || json.value("format", 0) != Format)
        return state;
    if (json.contains("cards") && json["cards"].is_object()) {
        for (const auto& [key, card] : json["cards"].items()) {
            state.cards[key] = {idOf(card, "channel"),
                                idOf(card, "message"),
                                card.value("drawn", ""),
                                card.value("activity", ""),
                                card.value("posted", std::int64_t(0)),
                                card.value("closed", std::int64_t(0))};
        }
    }
    if (json.contains("replies") && json["replies"].is_array()) {
        for (const auto& reply : json["replies"]) {
            ReplyRecord record{idOf(reply, "channel"),   idOf(reply, "message"),
                               idOf(reply, "source"),    {},
                               reply.value("drawn", ""), reply.value("at", std::int64_t(0))};
            if (reply.contains("references") && reply["references"].is_array()) {
                for (const auto& reference : reply["references"])
                    record.references.push_back({reference.value("repo", ""), reference.value("number", 0)});
            }
            state.replies.push_back(std::move(record));
        }
    }
    if (json.contains("repos") && json["repos"].is_object()) {
        for (const auto& [name, repo] : json["repos"].items()) {
            RepoRecord record{repo.value("head", ""), {}};
            if (repo.contains("releases") && repo["releases"].is_array()) {
                for (const auto& release : repo["releases"]) {
                    if (release.is_number_integer())
                        record.releases.push_back(release.get<long long>());
                }
            }
            state.repos[name] = std::move(record);
        }
    }
    if (json.contains("comments") && json["comments"].is_object()) {
        for (const auto& [key, comment] : json["comments"].items()) {
            state.latestComments[key] = {comment.value("issue", 0), comment.value("author", ""),
                                         comment.value("body", ""), comment.value("url", ""),
                                         comment.value("created", "")};
        }
    }
    return state;
}

std::optional<State> loadState(const std::string& path)
{
    const auto json = loadJsonState(path, Format);
    if (!json)
        return std::nullopt;
    return stateFromJson(*json);
}

bool saveState(const std::string& path, const State& state)
{
    return saveJsonState(path, toJson(state));
}

} // namespace Wisp
