/**
 * @file testTitle.cxx
 *
 * The rehearsal player playing a title.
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

#include <sstream>

#include "gtest/gtest.h"

#include "runPlayer.h"

namespace {

// The lines of the record that start with a word.
std::vector<std::string> linesOf(const std::string &record, const std::string &word)
{
    std::vector<std::string> lines;
    std::istringstream in(record);
    for (std::string line; std::getline(in, line); )
        if (line.compare(0, word.size() + 1, word + " ") == 0 || line == word)
            lines.push_back(line);
    return lines;
}

using Lines = std::vector<std::string>;

class TitleTest : public ::testing::Test
{
  protected:
    virtual void SetUp()
    {
        ASSERT_TRUE(getenv("DISPLAY") != NULL) << "the tests need an X server (xvfb-run)";
    }

    PlayerRun play(const char *workprint, int frames)
    {
        return runPlayer({ workprint }, { "PLAYER_TEST_FRAMES=" + std::to_string(frames) });
    }
};

}

TEST_F(TitleTest, TheBootSceneIsPlayedAndTheOtherScenesAreNot)
{
    PlayerRun run = play("Title.dwp", 3);
    EXPECT_EQ(0, run.status) << run.describe();
    EXPECT_EQ((Lines{ "init 1", "init 2", "init 3" }), linesOf(run.record, "init"))
        << run.describe();
}

TEST_F(TitleTest, EachActorRunsEachFrameInTheOrderOfTheGroup)
{
    PlayerRun run = play("Title.dwp", 3);
    EXPECT_EQ((Lines{ "frame 1 1", "frame 2 1", "frame 3 1",
                      "frame 1 2", "frame 2 2", "frame 3 2",
                      "frame 1 3", "frame 2 3", "frame 3 3" }),
              linesOf(run.record, "frame")) << run.describe();
}

TEST_F(TitleTest, ARoleRunsEachFrameForItsActor)
{
    PlayerRun run = play("Title.dwp", 3);
    // Only the first two actors have a role.
    EXPECT_EQ((Lines{ "role 1 1", "role 2 1", "role 1 2", "role 2 2",
                      "role 1 3", "role 2 3" }),
              linesOf(run.record, "role")) << run.describe();
}

TEST_F(TitleTest, TheSetOfTheRolesIsMadeOnceAndTheRolesAreAttached)
{
    PlayerRun run = play("Title.dwp", 1);
    EXPECT_EQ((Lines{ "set init" }), linesOf(run.record, "set init")) << run.describe();
    EXPECT_EQ((Lines{ "attach 1", "attach 2" }), linesOf(run.record, "attach"))
        << run.describe();
}

TEST_F(TitleTest, ATitleWithoutAStageIsPlayedOnTheInventorStage)
{
    PlayerRun run = play("NoStage.dwp", 2);
    EXPECT_EQ(0, run.status) << run.describe();
    EXPECT_NE(std::string::npos, run.output.find("no stage in this DWP")) << run.describe();
    EXPECT_EQ((Lines{ "frame 1 1", "frame 1 2" }), linesOf(run.record, "frame"))
        << run.describe();
}

// The player uses an item with no tag, and an item that has a tag for the
// rehearsal player or for its stage (TestStage), whatever other tags it has. An
// item with only tags for anything else is left out.
TEST_F(TitleTest, ItemsAreChosenByTheirTagsForTheRehearsalStage)
{
    PlayerRun run = play("Tagged.dwp", 1);
    EXPECT_EQ(0, run.status) << run.describe();
    EXPECT_EQ((Lines{ "init 1", "init 2", "init 3", "init 4", "init 5", "init 7" }),
              linesOf(run.record, "init")) << run.describe();
}

TEST_F(TitleTest, ClosingTheWindowEndsTheTitle)
{
    // The title would play 1000000 frames: the window is closed after a few.
    PlayerRun run = runPlayer({ "Title.dwp" }, { "PLAYER_TEST_FRAMES=1000000" }, 60,
        false, true);
    EXPECT_FALSE(run.timedOut) << run.describe();
    EXPECT_EQ(0, run.signal) << run.describe();
    EXPECT_LT(linesOf(run.record, "frame").size(), 1000000u * 3) << run.describe();
}
