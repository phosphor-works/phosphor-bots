// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#include "McpServer.h"

#include <gtest/gtest.h>

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <sstream>
#include <thread>

using namespace Bots;
using Json = nlohmann::json;

namespace {

struct Fixture
{
    std::istringstream in;
    std::ostringstream out;
    McpServer server{{"nocti", "1.0", "Read the events.", true, {"claude-code"}}, in, out};
    bool initialized = false;

    Fixture()
    {
        server.onInitialized = [this] {
            initialized = true;
        };
        server.addTool({"echo", "Says it back", {{"type", "object"}}, [](const Json& arguments) -> Json {
                            if (arguments.value("text", "") == "fail")
                                throw ToolError("it said fail");
                            return arguments.value("text", "");
                        }});
    }

    std::vector<Json> lines()
    {
        std::vector<Json> out_;
        std::istringstream text(out.str());
        for (std::string line; std::getline(text, line);)
            out_.push_back(Json::parse(line));
        return out_;
    }
};

std::string initialize(const std::string& client, const std::string& version = "2025-06-18")
{
    return Json{{"jsonrpc", "2.0"},
                {"id", 1},
                {"method", "initialize"},
                {"params", {{"protocolVersion", version}, {"clientInfo", {{"name", client}, {"version", "2"}}}}}}
        .dump();
}

} // namespace

TEST(McpServer, InitializeDeclaresTheChannel)
{
    Fixture f;
    f.server.handleLine(initialize("claude-code"));
    const Json answer = f.lines().at(0);
    EXPECT_EQ(answer["id"], 1);
    EXPECT_EQ(answer["result"]["protocolVersion"], "2025-06-18");
    EXPECT_TRUE(answer["result"]["capabilities"]["experimental"].contains("claude/channel"));
    EXPECT_TRUE(answer["result"]["capabilities"].contains("tools"));
    EXPECT_EQ(answer["result"]["instructions"], "Read the events.");
    EXPECT_EQ(answer["result"]["serverInfo"]["name"], "nocti");
}

TEST(McpServer, AnUnknownRevisionGetsTheNewest)
{
    Fixture f;
    f.server.handleLine(initialize("claude-code", "2026-07-28"));
    EXPECT_EQ(f.lines().at(0)["result"]["protocolVersion"], "2025-11-25");
}

TEST(McpServer, AnotherClientIsRefused)
{
    Fixture f;
    f.server.handleLine(initialize("some-other-agent"));
    const Json answer = f.lines().at(0);
    EXPECT_TRUE(answer.contains("error"));
    EXPECT_NE(std::string(answer["error"]["message"]).find("claude-code alone"), std::string::npos);
}

TEST(McpServer, InitializedIsCalledOnce)
{
    Fixture f;
    f.server.handleLine(R"({"jsonrpc":"2.0","method":"notifications/initialized"})");
    EXPECT_TRUE(f.initialized);
    f.initialized = false;
    f.server.handleLine(R"({"jsonrpc":"2.0","method":"notifications/initialized"})");
    EXPECT_FALSE(f.initialized);
    EXPECT_TRUE(f.lines().empty()) << "a notification has no answer";
}

TEST(McpServer, ToolsAreListedAndCalled)
{
    Fixture f;
    f.server.handleLine(R"({"jsonrpc":"2.0","id":2,"method":"tools/list"})");
    f.server.handleLine(
        R"({"jsonrpc":"2.0","id":"a","method":"tools/call","params":{"name":"echo","arguments":{"text":"hi"}}})");
    f.server.handleLine(
        R"({"jsonrpc":"2.0","id":3,"method":"tools/call","params":{"name":"echo","arguments":{"text":"fail"}}})");
    f.server.handleLine(R"({"jsonrpc":"2.0","id":4,"method":"tools/call","params":{"name":"nope"}})");
    f.server.joinCalls();
    std::map<std::string, Json> byId;
    for (const auto& line : f.lines())
        byId[line["id"].dump()] = line;
    EXPECT_EQ(byId["2"]["result"]["tools"][0]["name"], "echo");
    EXPECT_EQ(byId["\"a\""]["result"]["content"][0]["text"], "hi");
    EXPECT_FALSE(byId["\"a\""]["result"].contains("isError"));
    EXPECT_EQ(byId["3"]["result"]["isError"], true);
    EXPECT_EQ(byId["3"]["result"]["content"][0]["text"], "it said fail");
    EXPECT_EQ(byId["4"]["error"]["code"], -32602);
}

TEST(McpServer, UnknownMethodsAndGarbage)
{
    Fixture f;
    f.server.handleLine(R"({"jsonrpc":"2.0","id":5,"method":"server/discover"})");
    f.server.handleLine("not json");
    f.server.handleLine(R"({"jsonrpc":"2.0","id":6,"method":"ping"})");
    const auto lines = f.lines();
    EXPECT_EQ(lines.at(0)["error"]["code"], -32601);
    EXPECT_EQ(lines.at(1)["error"]["code"], -32700);
    EXPECT_EQ(lines.at(2)["result"], Json::object());
}

TEST(McpServer, ChannelEventsKeepOnlyIdentifierKeys)
{
    Fixture f;
    f.server.channel("hello", {{"kind", "message"}, {"author_id", "42"}, {"bad-key", "x"}, {"empty", ""}});
    const Json event = f.lines().at(0);
    EXPECT_EQ(event["method"], "notifications/claude/channel");
    EXPECT_EQ(event["params"]["content"], "hello");
    EXPECT_EQ(event["params"]["meta"], (Json{{"kind", "message"}, {"author_id", "42"}}));
}

TEST(McpServer, ThePermissionRelayIsDeclaredAndItsRequestsHandedOn)
{
    std::istringstream in;
    std::ostringstream out;
    McpServer server({"nocti", "1", "", true, {}, true}, in, out);
    std::vector<std::string> heard;
    server.onNotification = [&](const std::string& method, const Json& params) {
        heard.push_back(method + " " + params.value("request_id", ""));
    };
    server.handleLine(initialize("claude-code"));
    const Json experimental = Json::parse(out.str())["result"]["capabilities"]["experimental"];
    EXPECT_TRUE(experimental.contains("claude/channel/permission"));
    server.handleLine(
        R"({"jsonrpc":"2.0","method":"notifications/claude/channel/permission_request","params":{"request_id":"abcde"}})");
    EXPECT_EQ(heard, (std::vector<std::string>{"notifications/claude/channel/permission_request abcde"}));
    Fixture f;
    f.server.handleLine(initialize("claude-code"));
    EXPECT_FALSE(f.lines().at(0)["result"]["capabilities"]["experimental"].contains("claude/channel/permission"))
        << "only when asked";
}

TEST(McpServer, RunServesUntilTheInputEnds)
{
    std::istringstream in(initialize("claude-code") + "\n" + R"({"jsonrpc":"2.0","id":2,"method":"ping"})" + "\r\n");
    std::ostringstream out;
    McpServer server({"x", "1", "", false, {}}, in, out);
    server.run();
    EXPECT_TRUE(server.stopping());
    const std::string text = out.str();
    EXPECT_EQ(std::count(text.begin(), text.end(), '\n'), 2);
    EXPECT_FALSE(Json::parse(text.substr(0, text.find('\n')))["result"]["capabilities"].contains("experimental"));
}

TEST(McpServer, MultipleAllowedClientsAndAntigravityInitialize)
{
    std::istringstream in;
    std::ostringstream out;
    McpServer::Options opts;
    opts.name = "aster";
    opts.version = "1.0";
    opts.channel = true;
    opts.clients = {"antigravity-client", "claude-code"};
    opts.tasks = true;
    opts.instructionsFor = [](const std::string& client) {
        return "for " + client;
    };
    McpServer server(std::move(opts), in, out);

    server.handleLine(initialize("other-client"));
    server.handleLine(initialize("antigravity-client"));
    server.channel("ignored", {{"kind", "message"}});

    std::vector<Json> lines;
    std::istringstream stream(out.str());
    for (std::string line; std::getline(stream, line);)
        lines.push_back(Json::parse(line));
    ASSERT_EQ(lines.size(), 2u) << "channel notification is not emitted for antigravity-client";
    EXPECT_TRUE(lines[0].contains("error"));
    EXPECT_NE(std::string(lines[0]["error"]["message"]).find("antigravity-client, claude-code"), std::string::npos);
    EXPECT_EQ(server.client(), "antigravity-client");
    EXPECT_FALSE(server.usesChannel());
    EXPECT_FALSE(lines[1]["result"]["capabilities"].contains("experimental"));
    EXPECT_TRUE(lines[1]["result"]["capabilities"].contains("tasks"));
    EXPECT_EQ(lines[1]["result"]["instructions"], "for antigravity-client");
}

TEST(McpServer, Discover2026AndChannelFallback)
{
    const auto discoverReq = [](const std::string& client) {
        return Json{{"jsonrpc", "2.0"},
                    {"id", 1},
                    {"method", "server/discover"},
                    {"params",
                     {{"_meta",
                       {{"io.modelcontextprotocol/protocolVersion", "2026-07-28"},
                        {"io.modelcontextprotocol/clientInfo", {{"name", client}, {"version", "1"}}}}}}}}
            .dump();
    };

    // With channel enabled, claude-code gets -32601 so it falls back to 2025-11-25 for channels.
    {
        std::istringstream in;
        std::ostringstream out;
        McpServer::Options opts;
        opts.name = "nocti";
        opts.version = "1.0";
        opts.channel = true;
        opts.tasks = true;
        opts.clients = {"antigravity-client", "claude-code"};
        McpServer server(std::move(opts), in, out);
        bool initCalled = false;
        server.onInitialized = [&] {
            initCalled = true;
        };
        server.handleLine(discoverReq("claude-code"));
        EXPECT_EQ(Json::parse(out.str())["error"]["code"], -32601);
        EXPECT_FALSE(initCalled);
    }

    // Antigravity (or claude-code without channel) completes 2026-07-28 server/discover and fires onInitialized.
    {
        std::istringstream in;
        std::ostringstream out;
        McpServer::Options opts;
        opts.name = "aster";
        opts.version = "1.0";
        opts.channel = false;
        opts.tasks = true;
        opts.clients = {"antigravity-client", "claude-code"};
        opts.instructionsFor = [](const std::string& client) {
            return "hello " + client;
        };
        McpServer server(std::move(opts), in, out);
        int initCount = 0;
        server.onInitialized = [&] {
            ++initCount;
        };
        server.handleLine(discoverReq("stranger"));
        server.handleLine(discoverReq("antigravity-client"));
        server.handleLine(R"({"jsonrpc":"2.0","method":"notifications/initialized"})");

        std::vector<Json> lines;
        std::istringstream stream(out.str());
        for (std::string line; std::getline(stream, line);)
            lines.push_back(Json::parse(line));
        ASSERT_EQ(lines.size(), 2u);
        EXPECT_EQ(lines[0]["error"]["code"], -32600);
        const Json& res = lines[1]["result"];
        EXPECT_EQ(res["resultType"], "complete");
        EXPECT_EQ(res["supportedVersions"], Json::array({"2026-07-28"}));
        EXPECT_TRUE(res["capabilities"]["extensions"].contains("io.modelcontextprotocol/tasks"));
        EXPECT_EQ(res["_meta"]["io.modelcontextprotocol/serverInfo"]["name"], "aster");
        EXPECT_EQ(res["instructions"], "hello antigravity-client");
        EXPECT_EQ(initCount, 1);
    }
}

TEST(McpServer, Tasks2025LifecycleAndCancel)
{
    std::istringstream in;
    std::ostringstream out;
    McpServer::Options opts;
    opts.name = "aster";
    opts.version = "1.0";
    opts.tasks = true;
    McpServer server(std::move(opts), in, out);

    std::mutex mu;
    std::condition_variable cv;
    bool release = false;
    bool cancelHookFired = false;
    server.onTaskCancel = [&] {
        cancelHookFired = true;
        cv.notify_all();
    };
    server.addTool({"slow",
                    "Waits until released",
                    {{"type", "object"}},
                    {},
                    McpServer::TaskSupport::Optional,
                    [&](const Json& arguments, const std::atomic<bool>& cancelled) -> Json {
                        if (arguments.value("fail", false))
                            throw std::runtime_error("boom");
                        std::unique_lock lock(mu);
                        cv.wait_for(lock, std::chrono::seconds(5), [&] {
                            return release || cancelled.load();
                        });
                        if (cancelled)
                            return "cancelled";
                        return {{"ok", true}};
                    }});
    server.addTool({"plain", "Sync only", {{"type", "object"}}, [](const Json&) -> Json {
                        return "hi";
                    }});

    server.handleLine(R"({"jsonrpc":"2.0","id":1,"method":"tools/list"})");
    server.handleLine(
        R"({"jsonrpc":"2.0","id":2,"method":"tools/call","params":{"name":"plain","arguments":{},"task":{"ttl":5000}}})");
    server.handleLine(
        R"({"jsonrpc":"2.0","id":3,"method":"tools/call","params":{"name":"slow","arguments":{},"task":{"ttl":60000}}})");

    const auto parseOut = [&] {
        std::vector<Json> lines;
        std::istringstream stream(out.str());
        for (std::string line; std::getline(stream, line);)
            lines.push_back(Json::parse(line));
        return lines;
    };

    auto lines = parseOut();
    ASSERT_EQ(lines.size(), 3u);
    EXPECT_EQ(lines[0]["result"]["tools"][0]["execution"]["taskSupport"], "optional");
    EXPECT_FALSE(lines[0]["result"]["tools"][1].contains("execution"));
    EXPECT_EQ(lines[1]["error"]["code"], -32602) << "plain tool refuses task execution";
    ASSERT_TRUE(lines[2]["result"].contains("task"));
    const std::string taskId = lines[2]["result"]["task"]["taskId"];
    EXPECT_EQ(lines[2]["result"]["task"]["status"], "working");

    server.handleLine(
        Json{{"jsonrpc", "2.0"}, {"id", 4}, {"method", "tasks/get"}, {"params", {{"taskId", taskId}}}}.dump());
    server.handleLine(
        Json{{"jsonrpc", "2.0"}, {"id", 5}, {"method", "tasks/result"}, {"params", {{"taskId", taskId}}}}.dump());
    server.handleLine(R"({"jsonrpc":"2.0","id":6,"method":"tasks/list"})");

    {
        const std::lock_guard lock(mu);
        release = true;
    }
    cv.notify_all();
    server.joinCalls();

    lines = parseOut();
    std::map<std::string, Json> byId;
    bool sawStatusNotification = false;
    for (const auto& msg : lines) {
        if (msg.contains("id"))
            byId[msg["id"].dump()] = msg;
        else if (msg.value("method", "") == "notifications/tasks/status" && msg["params"]["status"] == "completed")
            sawStatusNotification = true;
    }
    EXPECT_EQ(byId["4"]["result"]["status"], "working");
    ASSERT_TRUE(byId.contains("5"));
    EXPECT_NE(byId["5"]["result"]["content"][0]["text"].get<std::string>().find("\"ok\": true"), std::string::npos);
    EXPECT_EQ(byId["5"]["result"]["_meta"]["io.modelcontextprotocol/related-task"]["taskId"], taskId);
    EXPECT_EQ(byId["6"]["result"]["tasks"].size(), 1u);
    EXPECT_TRUE(sawStatusNotification);

    // Cancellation wakes a running task and rejects a second cancel.
    {
        const std::lock_guard lock(mu);
        release = false;
    }
    server.handleLine(
        R"({"jsonrpc":"2.0","id":7,"method":"tools/call","params":{"name":"slow","arguments":{},"task":{"ttl":60000}}})");
    lines = parseOut();
    const std::string cancelId = lines.back()["result"]["task"]["taskId"];
    server.handleLine(
        Json{{"jsonrpc", "2.0"}, {"id", 8}, {"method", "tasks/cancel"}, {"params", {{"taskId", cancelId}}}}.dump());
    server.handleLine(
        Json{{"jsonrpc", "2.0"}, {"id", 9}, {"method", "tasks/cancel"}, {"params", {{"taskId", cancelId}}}}.dump());
    server.joinCalls();
    lines = parseOut();
    byId.clear();
    for (const auto& msg : lines)
        if (msg.contains("id"))
            byId[msg["id"].dump()] = msg;
    EXPECT_TRUE(cancelHookFired);
    EXPECT_EQ(byId["8"]["result"]["status"], "cancelled");
    EXPECT_EQ(byId["9"]["error"]["code"], -32602);
}

TEST(McpServer, Tasks2026PerRequestOptInAndPolling)
{
    std::istringstream in;
    std::ostringstream out;
    McpServer::Options opts;
    opts.name = "aster";
    opts.version = "1.0";
    opts.tasks = true;
    McpServer server(std::move(opts), in, out);

    std::mutex mu;
    std::condition_variable cv;
    bool release = false;
    server.addTool({"waiter",
                    "Waits",
                    {{"type", "object"}},
                    {},
                    McpServer::TaskSupport::Optional,
                    [&](const Json& arguments, const std::atomic<bool>& cancelled) -> Json {
                        if (arguments.value("error", false))
                            throw std::runtime_error("broken");
                        std::unique_lock lock(mu);
                        cv.wait_for(lock, std::chrono::seconds(5), [&] {
                            return release || cancelled.load();
                        });
                        return "EVENT_OK";
                    }});

    // Without io.modelcontextprotocol/tasks in _meta (e.g. print mode), tools/call runs inline.
    {
        const std::lock_guard lock(mu);
        release = true;
    }
    server.handleLine(Json{{"jsonrpc", "2.0"},
                           {"id", 1},
                           {"method", "tools/call"},
                           {"params",
                            {{"name", "waiter"},
                             {"arguments", Json::object()},
                             {"_meta", {{"io.modelcontextprotocol/clientCapabilities", {{"roots", Json::object()}}}}}}}}
                          .dump());
    server.joinCalls();

    // With io.modelcontextprotocol/tasks in _meta, returns resultType="task" immediately and completes via tasks/get.
    {
        const std::lock_guard lock(mu);
        release = false;
    }
    server.handleLine(Json{{"jsonrpc", "2.0"},
                           {"id", 2},
                           {"method", "tools/call"},
                           {"params",
                            {{"name", "waiter"},
                             {"arguments", Json::object()},
                             {"_meta",
                              {{"io.modelcontextprotocol/clientCapabilities",
                                {{"extensions", {{"io.modelcontextprotocol/tasks", Json::object()}}}}}}}}}}
                          .dump());

    const auto parseById = [&] {
        std::map<std::string, Json> byId;
        std::istringstream stream(out.str());
        for (std::string line; std::getline(stream, line);) {
            const Json msg = Json::parse(line);
            if (msg.contains("id"))
                byId[msg["id"].dump()] = msg;
        }
        return byId;
    };

    auto byId = parseById();
    EXPECT_EQ(byId["1"]["result"]["content"][0]["text"], "EVENT_OK");
    EXPECT_FALSE(byId["1"]["result"].contains("resultType"));
    ASSERT_EQ(byId["2"]["result"]["resultType"], "task");
    const std::string taskId = byId["2"]["result"]["taskId"];
    EXPECT_EQ(byId["2"]["result"]["status"], "working");

    {
        const std::lock_guard lock(mu);
        release = true;
    }
    cv.notify_all();
    server.joinCalls();

    server.handleLine(
        Json{{"jsonrpc", "2.0"}, {"id", 3}, {"method", "tasks/get"}, {"params", {{"taskId", taskId}}}}.dump());
    server.handleLine(Json{{"jsonrpc", "2.0"},
                           {"id", 4},
                           {"method", "tools/call"},
                           {"params",
                            {{"name", "waiter"},
                             {"arguments", {{"error", true}}},
                             {"_meta",
                              {{"io.modelcontextprotocol/clientCapabilities",
                                {{"extensions", {{"io.modelcontextprotocol/tasks", Json::object()}}}}}}}}}}
                          .dump());
    server.joinCalls();
    byId = parseById();
    const std::string failedId = byId["4"]["result"]["taskId"];
    server.handleLine(
        Json{{"jsonrpc", "2.0"}, {"id", 5}, {"method", "tasks/get"}, {"params", {{"taskId", failedId}}}}.dump());

    byId = parseById();
    EXPECT_EQ(byId["3"]["result"]["resultType"], "completed");
    EXPECT_EQ(byId["3"]["result"]["status"], "completed");
    EXPECT_EQ(byId["3"]["result"]["result"]["content"][0]["text"], "EVENT_OK");
    EXPECT_EQ(byId["5"]["result"]["resultType"], "failed");
    EXPECT_EQ(byId["5"]["result"]["status"], "failed");
    EXPECT_EQ(byId["5"]["result"]["error"]["message"], "broken");
}
