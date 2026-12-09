/**
 * @file runTool.h
 *
 * Stand in for an authoring tool: start the player as a tool does, and talk
 * to it over the wire.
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

#ifndef __RUNTOOL_H_
#define __RUNTOOL_H_

#include <map>
#include <string>
#include <vector>

#include <sys/types.h>

class AtkWire;
class AtkWireMsg;

// The player started by a tool (__MLE_PLAY_MODE__ is magiclantern), with the
// descriptors of the connection and the object of the tool as arguments, in a
// new, empty directory. The player is killed when this is destroyed.
class ToolRun
{
  public:
    // settings are NAME=value, or NAME to remove a variable.
    explicit ToolRun(const std::vector<std::string> &settings = {});
    ~ToolRun();

    // The workprint (without its header line) to answer a request of the player
    // with: the request is GetGroup, GetScene, GetMediaRef or GetSet, and the
    // name is that of the item. A request with no answer is answered with nothing.
    void provide(const char *request, const char *name, const std::string &workprint);
    // The requests of the player so far, each as "request name". They are
    // answered as they come, while waiting for a message.
    const std::vector<std::string> &requests() const { return m_requests; }

    // The next message of the player, or NULL if there is none within the
    // milliseconds or the connection is lost. The caller deletes it.
    AtkWireMsg *next(int milliseconds = 30000);
    // The next message, if it has this name.
    AtkWireMsg *expect(const char *name, int milliseconds = 30000);
    // Send a message to the player.
    void send(AtkWireMsg *msg);
    void send(const char *name);
    // Send a message whose data is a string (a workprint) and that has a
    // reply, and wait for the reply. The messages that come first are put
    // in the list of those seen. NULL if there is no reply in time.
    AtkWireMsg *ask(const char *name, const std::string &data,
        int milliseconds = 30000);

    // Wait for the player to end: its exit status, or -1 if a signal ended it
    // or the time passed (the player is then killed).
    int finish(int milliseconds = 30000);

    // Close the connection, as a tool that ends does.
    void closeConnection();

    // What the player printed.
    std::string output();
    // What the test actor recorded.
    std::string record();
    // The directory of the run.
    const std::string &directory() const { return m_directory; }
    // The signal that ended the player, or 0.
    int signal() const { return m_signal; }
    // The name of the messages seen so far, for a failure.
    std::string seen() const;

  private:
    void drain(int milliseconds);
    AtkWireMsg *receive(int milliseconds);
    void answer(AtkWireMsg *request);

    std::string m_directory;
    pid_t m_child;
    AtkWire *m_wire;
    int m_errorFd;
    std::string m_output;
    std::vector<std::string> m_seen;
    std::vector<std::string> m_requests;
    std::map<std::string, std::string> m_answers;
    int m_signal;
    bool m_ended;
};

#endif /* __RUNTOOL_H_ */
