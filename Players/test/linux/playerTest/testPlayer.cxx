/**
 * @file testPlayer.cxx
 *
 * The rehearsal player as a program.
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

#include <stdlib.h>
#include <unistd.h>

#include <fstream>

#include "gtest/gtest.h"

#include "runPlayer.h"

TEST(PlayerTest, WithoutAWorkprintTheUsageIsShown)
{
    PlayerRun run = runPlayer({});
    EXPECT_EQ(1, run.status) << run.describe();
    EXPECT_NE(std::string::npos, run.output.find("Syntax:")) << run.describe();
}

TEST(PlayerTest, ATitleStartsPlaysItsFramesAndEnds)
{
    ASSERT_TRUE(getenv("DISPLAY") != NULL) << "the tests need an X server (xvfb-run)";
    PlayerRun run = runPlayer({ "Play.dwp" }, { "PLAYER_TEST_FRAMES=5" });
    EXPECT_FALSE(run.timedOut) << run.describe();
    EXPECT_EQ(0, run.status) << run.describe();
    EXPECT_EQ("init 0\nframe 0 1\nframe 0 2\nframe 0 3\nframe 0 4\nframe 0 5\n", run.record)
        << run.describe();
}

namespace {

const char *const kFive = "init 0\nframe 0 1\nframe 0 2\nframe 0 3\nframe 0 4\nframe 0 5\n";

// A workprint of a test, which is removed after it.
class Workprint
{
  public:
    explicit Workprint(const char *text)
        : m_name(::testing::TempDir() + "player-" + std::to_string(getpid()) + ".dwp")
    {
        std::ofstream(m_name) << text;
    }
    ~Workprint() { remove(m_name.c_str()); }
    const std::string &name() const { return m_name; }

  private:
    std::string m_name;
};

// The player ends by itself, with a failure status and a message.
void expectRefused(const PlayerRun &run, const char *message)
{
    EXPECT_FALSE(run.timedOut) << run.describe();
    EXPECT_EQ(0, run.signal) << run.describe();
    EXPECT_NE(0, run.status) << run.describe();
    EXPECT_NE(std::string::npos, run.output.find(message)) << run.describe();
}

}

TEST(PlayerArgumentsTest, TheVerboseOptionIsNotTheWorkprint)
{
    for (const std::vector<std::string> &arguments :
        { std::vector<std::string>{ "-v", "Play.dwp" }, { "Play.dwp", "-v" } })
    {
        PlayerRun run = runPlayer(arguments, { "PLAYER_TEST_FRAMES=5" });
        EXPECT_EQ(0, run.status) << run.describe();
        EXPECT_EQ(kFive, run.record) << run.describe();
    }
}

TEST(PlayerArgumentsTest, AnUnknownOptionOrASecondWorkprintShowsTheUsage)
{
    expectRefused(runPlayer({ "-x", "Play.dwp" }), "Syntax:");
    expectRefused(runPlayer({ "Play.dwp", "Play.dwp" }), "Syntax:");
    expectRefused(runPlayer({ "-v" }), "Syntax:");
}

TEST(PlayerStartTest, AWorkprintThatCannotBeReadIsRefused)
{
    expectRefused(runPlayer({ "NoSuchFile.dwp" }), "not a valid workprint");
    expectRefused(runPlayer({ "." }), "not a valid workprint");
    expectRefused(runPlayer({ Workprint("").name() }), "not a valid workprint");
    Workprint bad("this is not a workprint\n");
    expectRefused(runPlayer({ bad.name() }), "not a valid workprint");
}

TEST(PlayerStartTest, AnUnknownStageClassIsRefused)
{
    Workprint workprint("#DWP 1.0 ascii\n( Stage TestStage NoSuchStage )\n");
    expectRefused(runPlayer({ workprint.name() }), "failed to load stage");
}

TEST(PlayerStartTest, AStageWithoutAClassIsRefused)
{
    Workprint workprint("#DWP 1.0 ascii\n( Stage TestStage )\n");
    expectRefused(runPlayer({ workprint.name() }), "player ERROR");
}

TEST(PlayerStartTest, AnUnknownPlayModeIsRefused)
{
    expectRefused(runPlayer({ "Play.dwp" }, { "__MLE_PLAY_MODE__=other" }),
        "unknown play mode");
}

TEST(PlayerStartTest, WithoutADisplayThePlayerEnds)
{
    expectRefused(runPlayer({ "Play.dwp" }, { "DISPLAY" }), "display");
}

TEST(PlayerStartTest, ATitlePlaysInADirectoryThatCannotBeWritten)
{
    if (geteuid() == 0)
        GTEST_SKIP() << "root can write any directory";
    PlayerRun run = runPlayer({ "Play.dwp" }, { "PLAYER_TEST_FRAMES=5" }, 60, true);
    EXPECT_EQ(0, run.status) << run.describe();
    EXPECT_EQ(kFive, run.record) << run.describe();
}
