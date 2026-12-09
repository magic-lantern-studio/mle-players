# COPYRIGHT_BEGIN
#
# The MIT License (MIT)
#
# Copyright (c) 2003-2026 Wizzer Works
#
# Permission is hereby granted, free of charge, to any person obtaining a copy
# of this software and associated documentation files (the "Software"), to deal
# in the Software without restriction, including without limitation the rights
# to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
# copies of the Software, and to permit persons to whom the Software is
# furnished to do so, subject to the following conditions:
#
# The above copyright notice and this permission notice shall be included in all
# copies or substantial portions of the Software.
#
# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
# IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
# AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
# LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
# OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
# SOFTWARE.
#
#  For information concerning this source code, contact Mark S. Millard,
#  of Wizzer Works at msm@wizzerworks.com.
#
#  More information concerning Wizzer Works may be found at
#
#      http://www.wizzerworks.com
#
# COPYRIGHT_END

# Tests of the rehearsal player. They run the installed player, with the test
# actor, against the libraries installed in $MLE_ROOT. They need an X server:
#
#   cmake -S Players/test/linux/playerTest -B build/playerTest \
#         -DCMAKE_BUILD_TYPE=Release
#   cmake --build build/playerTest
#   xvfb-run -a ctest --test-dir build/playerTest
#
# COIN_ROOT and SOXT_ROOT name where Coin and SoXt are, if not on the default
# library path.

cmake_minimum_required(VERSION 3.14 FATAL_ERROR)

project(playerTest LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if (NOT DEFINED ENV{MLE_ROOT})
  set(ENV{MLE_ROOT} "/opt/MagicLantern")
endif()
message(STATUS "MLE_ROOT=" $ENV{MLE_ROOT})

set(PLAYER_PROGRAM $ENV{MLE_ROOT}/bin/rehearsal/player CACHE FILEPATH "The player to test")
if (NOT EXISTS ${PLAYER_PROGRAM})
  message(FATAL_ERROR "Could not find the player ${PLAYER_PROGRAM}.")
endif()

find_package(GTest REQUIRED)
find_package(X11 REQUIRED)

set(library_path ${CMAKE_CURRENT_BINARY_DIR}/parts $ENV{MLE_ROOT}/lib/rehearsal $ENV{MLE_ROOT}/lib)
foreach(root COIN_ROOT SOXT_ROOT)
  if (DEFINED ENV{${root}})
    list(APPEND library_path $ENV{${root}}/lib)
  endif()
endforeach()
list(JOIN library_path ":" library_path)

# The test actor, role and set. A Debug player looks for the name with the postfix d. Its
# symbols are those of the libraries of the player.
set(test_parts TestPlayActor TestPlayRole TestPlaySet TestAskActor)
foreach(part ${test_parts})
  add_library(${part} MODULE ${part}.cxx)
  set_target_properties(${part} PROPERTIES
    PREFIX "" DEBUG_POSTFIX "d"
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/parts)
  target_include_directories(${part} PRIVATE $ENV{MLE_ROOT}/include)
  # With UBSan, a cast to the actor of another part would need the type information of that
  # part, which is a library of its own: do not check the type of the object in a cast.
  target_compile_options(${part} PRIVATE -fno-sanitize=vptr)
  # The macros must match the player.
  target_compile_definitions(${part} PRIVATE
    MLE_REHEARSAL
    MLE_DIGITAL_WORKPRINT
    MLE_NOT_UTIL_DLL
    MLE_NOT_RUNTIME_DLL
    MLE_NOT_DWP_DLL
    $<$<CONFIG:Debug>:MLE_DEBUG>)
endforeach()

# The stand-in for an authoring tool uses the wire of the authoring toolkit. The
# toolkit leaves its symbols to the program, so link what the player links. A Debug
# library has the postfix d.
if (CMAKE_BUILD_TYPE STREQUAL "Debug")
  set(POSTFIX d)
else()
  set(POSTFIX "")
endif()
set(TOOL_LIBRARIES)
foreach(lib mleatk mlert dwp mlmath mlutil)
  if (lib MATCHES "^(mleatk|mlert)$")
    set(hint $ENV{MLE_ROOT}/lib/rehearsal)
  else()
    set(hint $ENV{MLE_ROOT}/lib)
  endif()
  find_library(TOOL_${lib}_LIBRARY NAMES ${lib}${POSTFIX} HINTS ${hint} NO_DEFAULT_PATH)
  if (NOT TOOL_${lib}_LIBRARY)
    message(FATAL_ERROR "Could not find lib${lib}${POSTFIX} in ${hint}.")
  endif()
  list(APPEND TOOL_LIBRARIES ${TOOL_${lib}_LIBRARY})
endforeach()

add_executable(playerTest testPlayer.cxx testTitle.cxx runPlayer.cxx
  testTool.cxx runTool.cxx)
add_dependencies(playerTest ${test_parts})
target_include_directories(playerTest PRIVATE $ENV{MLE_ROOT}/include)
# The macros must match the toolkit.
target_compile_definitions(playerTest PRIVATE
  MLE_REHEARSAL
  MLE_DIGITAL_WORKPRINT
  MLE_NOT_UTIL_DLL
  MLE_NOT_RUNTIME_DLL
  MLE_NOT_DWP_DLL
  $<$<CONFIG:Debug>:MLE_DEBUG>)
# The toolkit and what it needs are found where the player finds them.
set_target_properties(playerTest PROPERTIES BUILD_RPATH "${library_path}")
target_compile_definitions(playerTest PRIVATE
  PLAYER_PROGRAM="${PLAYER_PROGRAM}"
  PLAYER_LIBRARY_PATH="${library_path}"
  PLAYER_TEST_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(playerTest GTest::gtest_main X11::X11 ${TOOL_LIBRARIES})

include(GoogleTest)
enable_testing()
gtest_discover_tests(playerTest DISCOVERY_TIMEOUT 30 PROPERTIES TIMEOUT 120)
