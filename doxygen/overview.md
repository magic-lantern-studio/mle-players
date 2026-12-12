# Overview

The players of [Magic Lantern](https://github.com/magic-lantern-studio) play a title. [mle-players](https://github.com/magic-lantern-studio/mle-players) holds the **Rehearsal Player**, which plays a [Digital Workprint](https://magic-lantern-studio.github.io/mle-core-dwp/) while the title is being authored. It is built on the rehearsal flavor of the [Runtime Engine](https://magic-lantern-studio.github.io/mle-core-mlert/).

The players have no C or C++ library API. The one interface for other programs is that of the **Rehearsal Player ActiveX control** for Windows, which these pages describe. The Linux player is a program.

## The ActiveX control

| Item | Name |
|--|--|
| Interface | IAuStage, a dual COM interface |
| Class | AuStage, ProgID `RehearsalPlayer.AuStage` |
| Type library | RehearsalPlayerLib, version 1.0 |
| Events | the event interface _IAuStageEvents declares none |
| Definition | `Players/win32/src/msvc17/RehearsalPlayer/RehearsalPlayer.idl` |

Build it with Visual Studio from the solution in that directory; a successful build registers the control. The continuous integration of the project builds the player program, not the control, so the control is not checked by it.

### Methods and property of IAuStage

| Member | Does |
|--------|------|
| setDigitalWorkprint(dwp) | Names the workprint to play. Call it first: init() and startPlayer() fail (`E_FAIL`) without it. |
| init(cmdline) | Initializes the player with the workprint, on the calling thread. `-cwd <directory>` in _cmdline_ sets the current directory first. |
| run() | Updates **one frame** of the title. Call it repeatedly after init(). |
| startPlayer(cmdline) | Starts a thread that initializes the player, runs its main loop and then cleans up. Takes `-cwd` as init() does. |
| isRunning(running) | Gives TRUE while the thread started by startPlayer() runs the title. It doesn't reflect init() and run(). |
| cleanup() | Cleans up the title environment. |
| HWND (read only) | The window handle of the control. |

So there are two ways to play a workprint: init(), run() for each frame and cleanup(), or startPlayer(), which does all of it on its own thread.

## The Linux player

The Linux build installs the program `$MLE_ROOT/bin/rehearsal/player`:

~~~~{.sh}
player [-v] <workprint>
~~~~

An authoring tool starts it with the environment variable `__MLE_PLAY_MODE__` set to `magiclantern`, passing the arguments of its connection to the tool in place of a workprint. The `-v` (verbose) option is accepted but has no effect yet.

## Unix manual pages

The reference of the interface is also available as section 3 manual pages: [download players-man-pages.tar.gz](players-man-pages.tar.gz). To read them:

~~~~{.sh}
mkdir -p players-man && tar -xzf players-man-pages.tar.gz -C players-man
man -M "$PWD/players-man" IAuStage
~~~~
