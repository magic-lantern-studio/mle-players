/**
 * @file TestPlay.h
 *
 * The parts of the test of the player: an actor, a role and a set, each in a
 * library of its own that the player loads by the name of its class. They
 * record what the player does in the file named by PLAYER_TEST_RECORD.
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

#ifndef __TESTPLAY_H_
#define __TESTPLAY_H_

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "mle/MleActor.h"
#include "mle/MleRole.h"
#include "mle/MleSet.h"

// Add a line to the record: "what" and the numbers.
inline void testPlayRecord(const char *what, int a = -1, int b = -1)
{
    const char *name = getenv("PLAYER_TEST_RECORD");
    FILE *file = name ? fopen(name, "a") : NULL;
    if (file)
    {
        fprintf(file, "%s", what);
        if (a >= 0)
            fprintf(file, " %d", a);
        if (b >= 0)
            fprintf(file, " %d", b);
        fprintf(file, "\n");
        fclose(file);
    }
}

// The actor that is initialized first ends the title after PLAYER_TEST_FRAMES
// frames (one if it is not set).
class TestPlayActor : public MleActor
{
    MLE_ACTOR_HEADER(TestPlayActor);

  public:
    static void getProperty(MleObject *object, const char *name, unsigned char **value);
    static void setProperty(MleObject *object, const char *name, unsigned char *value);

    MLE_ACTOR_PROPERTY(int, id, getIdProperty, setIdProperty)

    TestPlayActor();
    virtual ~TestPlayActor();
    virtual void init(void);

  private:
    static void frame(void *data);
    static TestPlayActor *s_leader;
    int m_frame;
};

// An actor that asks for a scene, a group, a media reference and a set by name
// when it is initialized. A player started by a tool asks the tool for them.
class TestAskActor : public MleActor
{
    MLE_ACTOR_HEADER(TestAskActor);

  public:
    virtual void init(void);
};

// A role that records each frame, for the actor that it is of.
class TestPlayRole : public MleRole
{
    MLE_ROLE_HEADER(TestPlayRole);

  public:
    TestPlayRole(MleActor *actor);
    virtual ~TestPlayRole();

  private:
    static void frame(void *data);
    int m_frame;
};

class TestPlaySet : public MleSet
{
    MLE_SET_HEADER(TestPlaySet);

  public:
    virtual void init(void);
    virtual void attach(MleRole *parent, MleRole *child);
};

#endif /* __TESTPLAY_H_ */
