/**
 * @file testTool.cxx
 *
 * Tests of the player when an authoring tool starts it.
 */

// COPYRIGHT_BEGIN
//
// The MIT License (MIT)
//
// Copyright (c) 2003-2026 Wizzer Works
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in all
// copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.
//
//  For information concerning this source code, contact Mark S. Millard,
//  of Wizzer Works at msm@wizzerworks.com.
//
//  More information concerning Wizzer Works may be found at
//
//      http://www.wizzerworks.com
//
// COPYRIGHT_END

#include <unistd.h>

#include <chrono>
#include <string>
#include <thread>

#include "gtest/gtest.h"

// After gtest: they include Xlib, whose macros (None, Bool) gtest also uses.
#include "mle/AtkWireMsg.h"

#include "runPlayer.h"
#include "runTool.h"

namespace {

// A group with actors that record their ids.
std::string group(const char *name, std::initializer_list<int> ids)
{
    std::string text = std::string("( Group ") + name + " MleGroup";
    for (int id : ids)
        text += " ( Actor actor" + std::to_string(id) + " TestPlayActor ( Property id int " +
            std::to_string(id) + " ) )";
    return text + " )\n";
}

const char *const kHeader = "#DWP 1.0 ascii\n";

// How many times the actor with the id has done a frame.
int frames(ToolRun &tool, int id)
{
    const std::string record = tool.record();
    const std::string line = "frame " + std::to_string(id) + " ";
    int count = 0;
    for (size_t at = record.find(line); at != std::string::npos; at = record.find(line, at + 1))
        count++;
    return count;
}

// Wait for a condition of the record.
template <class Condition> bool waitFor(Condition condition, int seconds = 20)
{
    const auto end = std::chrono::steady_clock::now() + std::chrono::seconds(seconds);
    while (! condition())
    {
        if (std::chrono::steady_clock::now() > end)
            return false;
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }
    return true;
}

// The value of a reply that is a number, or -999.
int value(AtkWireMsg *reply)
{
    int number = -999;
    if (reply)
        reply->getParam(number);
    delete reply;
    return number;
}

// The player has done everything the tool sent before this: it answers a
// message that has a reply only when it has done what came before. The group
// it loads has no actors, so it changes nothing.
void synchronize(ToolRun &tool)
{
    static int count = 0;
    const std::string name = "sync" + std::to_string(count++);
    EXPECT_EQ(0, value(tool.ask("LoadGroup", std::string(kHeader) + group(name.c_str(), {}))))
        << tool.output();
}

TEST(ToolTest, ThePlayerSendsItsWindowAndEndsWhenToldToQuit)
{
    ToolRun tool;
    AtkWireMsg *window = tool.expect("Window");
    ASSERT_NE(nullptr, window) << tool.seen() << "\n" << tool.output();
    delete window;
    tool.send("Quit");
    EXPECT_EQ(0, tool.finish()) << tool.seen() << "\n" << tool.output();
}

TEST(ToolTest, AGroupOfTheToolIsLoaded)
{
    ToolRun tool;
    delete tool.expect("Window");
    EXPECT_EQ(0, value(tool.ask("LoadGroup",
        std::string(kHeader) + group("group", { 5, 6 })))) << tool.output();
    EXPECT_TRUE(waitFor([&] { return frames(tool, 5) > 0 && frames(tool, 6) > 0; }))
        << tool.record() << tool.output();
    EXPECT_EQ(0, tool.record().find("init 5\ninit 6\n")) << tool.record();
}

TEST(ToolTest, ThePlayerAsksTheToolForWhatItLoadsByName)
{
    ToolRun tool;
    tool.provide("GetGroup", "askedGroup", group("askedGroup", { 7 }));
    delete tool.expect("Window");
    EXPECT_EQ(0, value(tool.ask("LoadGroup", std::string(kHeader) +
        "( Group group MleGroup ( Actor asker TestAskActor ) )\n"))) << tool.output();
    // Each request goes to the tool by its own name.
    EXPECT_EQ((std::vector<std::string>{ "GetGroup askedGroup", "GetScene askedScene",
        "GetMediaRef askedMediaRef", "GetSet askedSet" }), tool.requests())
        << tool.seen() << "\n" << tool.output();
    // What the tool gave was loaded.
    EXPECT_NE(std::string::npos, tool.record().find("init 7\n")) << tool.record();
    tool.send("Quit");
    EXPECT_EQ(0, tool.finish()) << tool.output();
}

TEST(ToolTest, PauseStopsTheTitleAndFrameAdvanceRunsOneFrame)
{
    ToolRun tool;
    delete tool.expect("Window");
    ASSERT_EQ(0, value(tool.ask("LoadGroup", std::string(kHeader) + group("group", { 5 }))));
    // The title runs when the tool has not paused it.
    ASSERT_TRUE(waitFor([&] { return frames(tool, 5) >= 3; })) << tool.record();

    tool.send("Pause");
    synchronize(tool);
    const int paused = frames(tool, 5);
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
    EXPECT_EQ(paused, frames(tool, 5));

    tool.send("FrameAdvance");
    synchronize(tool);
    EXPECT_EQ(paused + 1, frames(tool, 5));
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
    EXPECT_EQ(paused + 1, frames(tool, 5));

    tool.send("Play");
    synchronize(tool);
    EXPECT_TRUE(waitFor([&] { return frames(tool, 5) > paused + 3; })) << tool.record();
    tool.send("Quit");
    EXPECT_EQ(0, tool.finish()) << tool.output();
}

TEST(ToolTest, WhenTheToolHasSentEverythingTheTitleStopsUntilItIsToldToPlay)
{
    ToolRun tool;
    delete tool.expect("Window");
    ASSERT_EQ(0, value(tool.ask("LoadGroup", std::string(kHeader) + group("group", { 5 }))));
    ASSERT_TRUE(waitFor([&] { return frames(tool, 5) >= 3; })) << tool.record();

    // The player puts the stage into edit mode, in which the title does not run.
    tool.send("ToolsInitFinished");
    synchronize(tool);
    const int stopped = frames(tool, 5);
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
    EXPECT_EQ(stopped, frames(tool, 5));

    tool.send("Play");
    synchronize(tool);
    EXPECT_TRUE(waitFor([&] { return frames(tool, 5) > stopped + 3; })) << tool.record();
    tool.send("Quit");
    EXPECT_EQ(0, tool.finish()) << tool.output();
}

TEST(ToolTest, StatisticsAreSentWhileTheToolAsksForThem)
{
    ToolRun tool;
    delete tool.expect("Window");
    ASSERT_EQ(0, value(tool.ask("LoadGroup", std::string(kHeader) + group("group", { 5 }))));
    // None are sent until they are asked for.
    EXPECT_EQ(nullptr, tool.next(300)) << tool.seen();

    tool.send("StartStats");
    AtkWireMsg *stats = tool.expect("Stats");
    ASSERT_NE(nullptr, stats) << tool.seen() << "\n" << tool.output();
    int milliseconds = -1;
    EXPECT_GE(stats->getParam(milliseconds), 0);
    EXPECT_GE(milliseconds, 0);
    delete stats;

    tool.send("EndStats");
    synchronize(tool);
    EXPECT_EQ(nullptr, tool.next(300)) << tool.seen();
    tool.send("Quit");
    EXPECT_EQ(0, tool.finish()) << tool.output();
}

TEST(ToolTest, ThePlayerEndsWhenTheToolIsLost)
{
    ToolRun tool;
    delete tool.expect("Window");
    ASSERT_EQ(0, value(tool.ask("LoadGroup", std::string(kHeader) + group("group", { 5 }))));
    tool.closeConnection();
    EXPECT_EQ(0, tool.finish(20000)) << "signal " << tool.signal() << "\n" << tool.output();
}

TEST(ToolTest, TheStageIsChosenByTheEnvironment)
{
    ToolRun tool({ "MLE_STAGE=NoSuchStage" });
    EXPECT_EQ(255, tool.finish()) << tool.output();
    EXPECT_NE(std::string::npos, tool.output().find("failed to load stage 'NoSuchStage'"))
        << tool.output();

    ToolRun named({ "MLE_STAGE=MleIvStage" });
    AtkWireMsg *window = named.expect("Window");
    EXPECT_NE(nullptr, window) << named.output();
    delete window;
}

// What a tool must give the player to be taken as one.
TEST(ToolTest, AToolThatGivesNoConnectionIsRefused)
{
    for (const std::vector<std::string> &arguments : { std::vector<std::string>{},
            std::vector<std::string>{ "1", "2", "3" },
            std::vector<std::string>{ "a", "b", "c", "0x1000" } })
    {
        PlayerRun run = runPlayer(arguments, { "__MLE_PLAY_MODE__=magiclantern" });
        EXPECT_EQ(255, run.status) << run.describe();
        EXPECT_NE(std::string::npos, run.output.find("can't create MlePlayer")) << run.describe();
    }
}

}  // namespace
