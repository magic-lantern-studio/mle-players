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
    EXPECT_EQ("init 0\nframe 1\nframe 2\nframe 3\nframe 4\nframe 5\n", run.record)
        << run.describe();
}
