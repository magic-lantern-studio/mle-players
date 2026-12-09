/**
 * @file runTool.cxx
 *
 * Stand in for an authoring tool.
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

#include <errno.h>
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

#include "mle/AtkWire.h"
#include "mle/AtkWireMsg.h"

#include "runTool.h"

namespace fs = std::filesystem;

static std::string contents(const fs::path &path)
{
    std::ifstream in(path);
    std::stringstream text;
    text << in.rdbuf();
    return text.str();
}

ToolRun::ToolRun(const std::vector<std::string> &settings)
  : m_child(-1), m_wire(NULL), m_errorFd(-1), m_signal(0), m_ended(false)
{
    char name[] = "/tmp/playerTool.XXXXXX";
    if (! mkdtemp(name))
        return;
    m_directory = name;

    int toPlayer[2], toTool[2], errors[2];
    if (pipe(toPlayer) != 0 || pipe(toTool) != 0 || pipe(errors) != 0)
        return;
    // The player is given the descriptors: first the one it writes, then the
    // one it reads, then the one for what it prints, and then the object of the tool.
    const std::string writeFd = std::to_string(toTool[1]);
    const std::string readFd = std::to_string(toPlayer[0]);
    const std::string errorFd = std::to_string(errors[1]);
    std::vector<char *> argv = { (char *)PLAYER_PROGRAM, (char *)writeFd.c_str(),
        (char *)readFd.c_str(), (char *)errorFd.c_str(), (char *)"0x1000", NULL };

    m_child = fork();
    if (m_child == 0)
    {
        setpgid(0, 0);
        close(toPlayer[1]);
        close(toTool[0]);
        close(errors[0]);
        if (chdir(name) != 0)
            _exit(127);
        const char *path = getenv("LD_LIBRARY_PATH");
        setenv("LD_LIBRARY_PATH", (std::string(PLAYER_LIBRARY_PATH) +
            (path ? std::string(":") + path : std::string())).c_str(), 1);
        setenv("__MLE_PLAY_MODE__", "magiclantern", 1);
        setenv("PLAYER_TEST_RECORD", (fs::path(name) / "record").c_str(), 1);
        unsetenv("MLE_STAGE");
        // The tool ends the player, not the test actor.
        setenv("PLAYER_TEST_FRAMES", "2000000000", 1);
        for (const std::string &setting : settings)
            putenv((char *)setting.c_str());
        execv(PLAYER_PROGRAM, argv.data());
        _exit(127);
    }
    close(toPlayer[0]);
    close(toTool[1]);
    close(errors[1]);
    m_errorFd = errors[0];
    m_wire = new AtkWire(toTool[0], toPlayer[1]);
}

ToolRun::~ToolRun()
{
    if (m_child > 0 && ! m_ended)
    {
        kill(-m_child, SIGKILL);
        waitpid(m_child, NULL, 0);
    }
    delete m_wire;
    if (m_errorFd >= 0)
        close(m_errorFd);
    if (! m_directory.empty())
        fs::remove_all(m_directory);
}

// Read what the player printed, waiting up to the time for the first of it.
void ToolRun::drain(int milliseconds)
{
    while (m_errorFd >= 0)
    {
        struct pollfd ready = { m_errorFd, POLLIN, 0 };
        if (poll(&ready, 1, milliseconds) <= 0)
            return;
        char buffer[4096];
        ssize_t count = read(m_errorFd, buffer, sizeof(buffer));
        if (count <= 0)
        {
            close(m_errorFd);
            m_errorFd = -1;
            return;
        }
        m_output.append(buffer, count);
        milliseconds = 0;
    }
}

void ToolRun::provide(const char *request, const char *name, const std::string &workprint)
{
    m_answers[std::string(request) + " " + name] = "#DWP 1.0 ascii\n" + workprint;
}

// Answer a request of the player, or tell it there is nothing.
void ToolRun::answer(AtkWireMsg *request)
{
    std::string name;
    if (request->m_msgData && request->getDataLength() > 0)
        name.assign((const char *)request->m_msgData,
            strnlen((const char *)request->m_msgData, request->getDataLength()));
    const std::string key = std::string(request->m_msgName) + " " + name;
    m_requests.push_back(key);
    const auto found = m_answers.find(key);
    const std::string text = found == m_answers.end() ? "" : found->second;
    send(new AtkWireMsg(request->m_destObj, REPLY_MSG_NAME, 0, (void *)text.c_str(),
        (int)text.size() + 1));
}

AtkWireMsg *ToolRun::next(int milliseconds)
{
    const auto end = std::chrono::steady_clock::now() + std::chrono::milliseconds(milliseconds);
    for (;;)
    {
        const auto left = std::chrono::duration_cast<std::chrono::milliseconds>(
            end - std::chrono::steady_clock::now()).count();
        AtkWireMsg *msg = receive(left > 0 ? (int)left : 0);
        if (! msg || ! msg->isSyncMsg())
            return msg;
        answer(msg);
        delete msg;
    }
}

AtkWireMsg *ToolRun::receive(int milliseconds)
{
    if (! m_wire)
        return NULL;
    const auto end = std::chrono::steady_clock::now() + std::chrono::milliseconds(milliseconds);
    while (m_wire->getNumMsgs() == 0)
    {
        const auto left = std::chrono::duration_cast<std::chrono::milliseconds>(
            end - std::chrono::steady_clock::now()).count();
        if (left <= 0)
            return NULL;
        struct pollfd fds[2] = { { m_wire->getFD(), POLLIN, 0 }, { m_errorFd, POLLIN, 0 } };
        if (poll(fds, m_errorFd >= 0 ? 2 : 1, (int)left) < 0)
            return NULL;
        if (m_errorFd >= 0 && (fds[1].revents & (POLLIN | POLLHUP)))
            drain(0);
        if (fds[0].revents & (POLLIN | POLLHUP))
            break;
    }
    AtkWireMsg *msg = m_wire->recvMsg();
    m_seen.push_back(msg ? msg->m_msgName : "(lost connection)");
    return msg;
}

AtkWireMsg *ToolRun::expect(const char *name, int milliseconds)
{
    AtkWireMsg *msg = next(milliseconds);
    if (msg && strcmp(msg->m_msgName, name) != 0)
    {
        delete msg;
        return NULL;
    }
    return msg;
}

void ToolRun::send(AtkWireMsg *msg)
{
    m_wire->sendMsg(msg);
    delete msg;
}

void ToolRun::send(const char *name)
{
    send(new AtkWireMsg(NULL, name));
}

AtkWireMsg *ToolRun::ask(const char *name, const std::string &data, int milliseconds)
{
    send(new AtkWireMsg(NULL, name, 1, (void *)data.c_str(), (int)data.size() + 1));
    const auto end = std::chrono::steady_clock::now() + std::chrono::milliseconds(milliseconds);
    for (;;)
    {
        const auto left = std::chrono::duration_cast<std::chrono::milliseconds>(
            end - std::chrono::steady_clock::now()).count();
        AtkWireMsg *msg = left > 0 ? next((int)left) : NULL;
        if (! msg || msg->isReplyMsg())
            return msg;
        delete msg;
    }
}

int ToolRun::finish(int milliseconds)
{
    if (m_child <= 0 || m_ended)
        return -1;
    const auto end = std::chrono::steady_clock::now() + std::chrono::milliseconds(milliseconds);
    int state = 0;
    for (;;)
    {
        drain(10);
        pid_t done = waitpid(m_child, &state, WNOHANG);
        if (done == m_child)
            break;
        if (std::chrono::steady_clock::now() >= end)
        {
            kill(-m_child, SIGKILL);
            waitpid(m_child, &state, 0);
            m_ended = true;
            return -1;
        }
    }
    m_ended = true;
    drain(0);
    if (WIFSIGNALED(state))
    {
        m_signal = WTERMSIG(state);
        return -1;
    }
    return WEXITSTATUS(state);
}

void ToolRun::closeConnection()
{
    delete m_wire;
    m_wire = NULL;
}

std::string ToolRun::output()
{
    drain(0);
    return m_output;
}

std::string ToolRun::record()
{
    return contents(fs::path(m_directory) / "record");
}

std::string ToolRun::seen() const
{
    std::string names;
    for (const std::string &name : m_seen)
        names += (names.empty() ? "" : ", ") + name;
    return names;
}
