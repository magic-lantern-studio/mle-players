/**
 * @file runPlayer.cxx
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

#include "runPlayer.h"

#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <sstream>

#include <X11/Xlib.h>

namespace fs = std::filesystem;

static std::string contents(const fs::path &file)
{
    std::ifstream in(file);
    std::stringstream text;
    text << in.rdbuf();
    return text.str();
}

// Ask the windows that handle WM_DELETE_WINDOW to close, as a window manager
// does for the button of the window. This is the number of windows asked.
static int closeWindows()
{
    Display *display = XOpenDisplay(NULL);
    if (display == NULL)
        return 0;
    Atom protocols = XInternAtom(display, "WM_PROTOCOLS", False);
    Atom deleteWindow = XInternAtom(display, "WM_DELETE_WINDOW", False);
    Window root, parent, *windows = NULL;
    unsigned int count = 0;
    int asked = 0;
    XQueryTree(display, DefaultRootWindow(display), &root, &parent, &windows, &count);
    for (unsigned int i = 0; i < count; i++)
    {
        Atom *list = NULL;
        int length = 0;
        if (! XGetWMProtocols(display, windows[i], &list, &length))
            continue;
        for (int k = 0; k < length; k++)
        {
            if (list[k] != deleteWindow)
                continue;
            XEvent event;
            memset(&event, 0, sizeof(event));
            event.xclient.type = ClientMessage;
            event.xclient.window = windows[i];
            event.xclient.message_type = protocols;
            event.xclient.format = 32;
            event.xclient.data.l[0] = (long)deleteWindow;
            event.xclient.data.l[1] = CurrentTime;
            XSendEvent(display, windows[i], False, NoEventMask, &event);
            asked++;
        }
        XFree(list);
    }
    if (windows)
        XFree(windows);
    XSync(display, False);
    XCloseDisplay(display);
    return asked;
}

std::string PlayerRun::describe() const
{
    return "timed out " + std::to_string(timedOut) + ", status " +
        std::to_string(status) + ", signal " + std::to_string(signal) +
        "\noutput:\n" + output + "\nrecord:\n" + record;
}

PlayerRun runPlayer(const std::vector<std::string> &arguments,
    const std::vector<std::string> &settings, int seconds, bool readOnly,
    bool closeWindow)
{
    PlayerRun run = { false, -1, 0, "", "", };

    char name[] = "/tmp/playerTest.XXXXXX";
    if (! mkdtemp(name))
        return run;
    const fs::path directory(name);
    for (const fs::directory_entry &entry : fs::directory_iterator(PLAYER_TEST_DIR))
        if (entry.path().extension() == ".dwp")
            fs::copy_file(entry.path(), directory / entry.path().filename());

    // The player starts itself again by argv[0], and adds to the library path.
    std::vector<char *> argv = { (char *)PLAYER_PROGRAM };
    for (const std::string &argument : arguments)
        argv.push_back((char *)argument.c_str());
    argv.push_back(NULL);

    if (readOnly)
    {
        // The test actor can still write its record.
        std::ofstream(directory / "record");
        fs::permissions(directory, fs::perms::owner_read | fs::perms::owner_exec);
    }

    int out[2];
    if (pipe(out) != 0)
        return run;
    pid_t child = fork();
    if (child == 0)
    {
        // A group of its own, to be killed as a whole.
        setpgid(0, 0);
        dup2(out[1], STDOUT_FILENO);
        dup2(out[1], STDERR_FILENO);
        close(out[0]);
        close(out[1]);
        if (chdir(name) != 0)
            _exit(127);
        const char *path = getenv("LD_LIBRARY_PATH");
        setenv("LD_LIBRARY_PATH", (std::string(PLAYER_LIBRARY_PATH) +
            (path ? std::string(":") + path : std::string())).c_str(), 1);
        unsetenv("__MLE_PLAY_MODE__");
        setenv("PLAYER_TEST_RECORD", (directory / "record").c_str(), 1);
        for (const std::string &setting : settings)
            putenv((char *)setting.c_str());
        execv(PLAYER_PROGRAM, argv.data());
        _exit(127);
    }
    close(out[1]);

    // Read the output until the player closes it, or the time is over.
    const auto end = std::chrono::steady_clock::now() + std::chrono::seconds(seconds);
    bool closed = false;
    for (;;)
    {
        // The window is closed once the title is playing.
        if (closeWindow && ! closed &&
            contents(directory / "record").find("frame 1 2") != std::string::npos)
            closed = closeWindows() > 0;
        const auto left = std::chrono::duration_cast<std::chrono::milliseconds>(
            end - std::chrono::steady_clock::now()).count();
        struct pollfd ready = { out[0], POLLIN, 0 };
        int waited = poll(&ready, 1, closeWindow ? 100 : (int)left);
        if (waited == 0 && left > 0 && closeWindow)
            continue;
        if (left <= 0 || waited < 0)
        {
            run.timedOut = true;
            kill(-child, SIGKILL);
            break;
        }
        char buffer[4096];
        ssize_t count = read(out[0], buffer, sizeof(buffer));
        if (count <= 0)
            break;
        run.output.append(buffer, count);
    }
    close(out[0]);

    int state = 0;
    waitpid(child, &state, 0);
    if (WIFEXITED(state))
        run.status = WEXITSTATUS(state);
    else if (WIFSIGNALED(state))
        run.signal = WTERMSIG(state);

    run.record = contents(directory / "record");
    fs::permissions(directory, fs::perms::owner_all);
    fs::remove_all(directory);
    return run;
}
