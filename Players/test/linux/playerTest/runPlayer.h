/**
 * @file runPlayer.h
 *
 * Run the player program as a user does.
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

#ifndef __RUNPLAYER_H_
#define __RUNPLAYER_H_

#include <string>
#include <vector>

struct PlayerRun
{
    bool timedOut;
    int status;             // the exit status, or -1 if a signal ended it
    int signal;             // the signal, or 0
    std::string output;     // stdout and stderr
    std::string record;     // what the test actor recorded
    std::string describe() const;
};

// Run the player with the arguments in a new, empty directory that has a copy
// of the .dwp files of the tests. The environment is that of the test, with the libraries of the
// player and the test actor on the library path, and the settings
// (NAME=value, or NAME to remove a variable). With readOnly the player cannot
// make files in the directory. With closeWindow the window of the player is
// closed, as a window manager does, when it has played some frames. The player
// is killed after the time limit.
PlayerRun runPlayer(const std::vector<std::string> &arguments,
    const std::vector<std::string> &settings = {}, int seconds = 60,
    bool readOnly = false, bool closeWindow = false);

#endif /* __RUNPLAYER_H_ */
