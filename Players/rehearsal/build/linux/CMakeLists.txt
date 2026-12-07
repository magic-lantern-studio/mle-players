# COPYRIGHT_BEGIN
#
# The MIT License (MIT)
#
# Copyright (c) 2026 Wizzer Works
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
#  For information concerning this header file, contact Mark S. Millard,
#  of Wizzer Works at msm@wizzerworks.com.
#
#  More information concerning Wizzer Works may be found at
#
#      http://www.wizzerworks.com
#
# COPYRIGHT_END

# The Linux rehearsal player. It is linked with the same libraries as the
# autotools build (Makefile.am), found where the CMake builds of the other
# Magic Lantern repositories install them:
#
#   cmake -S Players/rehearsal/build/linux -B build/player \
#         -DCMAKE_BUILD_TYPE=Release \
#         -DCMAKE_INSTALL_PREFIX="$MLE_ROOT" \
#         -DCMAKE_PREFIX_PATH="$MLE_ROOT;$COIN_ROOT;$SOXT_ROOT"

# Stop if cmake version is below 3.10
cmake_minimum_required(VERSION 3.10 FATAL_ERROR)

# Project name and enable C++ support
project(player VERSION 1.0.0 LANGUAGES CXX)

# Require C++17
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Specify Debug postfix
set(CMAKE_DEBUG_POSTFIX "d")

# Check for Magic Lantern environment variables
if (DEFINED ENV{MLE_ROOT})
  message(STATUS "MLE_ROOT=" $ENV{MLE_ROOT})
else()
  message(STATUS "MLE_ROOT NOT SET")
  set(ENV{MLE_ROOT} "/opt/MagicLantern")
  message(STATUS "Using " $ENV{MLE_ROOT})
endif()
set(PARTS_LIB_DIR $ENV{MLE_ROOT}/lib/rehearsal)

# A Debug library has the postfix d (libmlertd.so, Mle3dRoled.so).
if (CMAKE_BUILD_TYPE STREQUAL "Debug")
  set(POSTFIX d)
else()
  set(POSTFIX "")
endif()

# The Runtime Engine (mlert), the ATK (mleatk) and the loaders (mlloaders) are
# in lib/rehearsal, the other Core libraries in lib.
set(LIBS mlert mleatk mlloaders dwp mlmath mlutil)
foreach(lib ${LIBS})
  string(TOUPPER ${lib} upper)
  if (lib MATCHES "^(mlert|mleatk|mlloaders)$")
    set(hint ${PARTS_LIB_DIR})
  else()
    set(hint $ENV{MLE_ROOT}/lib)
  endif()
  find_library(${upper}_LIBRARY NAMES ${lib}${POSTFIX} HINTS ${hint} NO_DEFAULT_PATH)
  if (NOT ${upper}_LIBRARY)
    message(FATAL_ERROR
      "Could not find lib${lib}${POSTFIX} in ${hint}. Install mle-core-util, "
      "mle-core-math, mle-core-dwp, mle-core-mlert, mle-atk and mle-loaders into MLE_ROOT first.")
  endif()
  message(STATUS "Using ${${upper}_LIBRARY}")
  list(APPEND CORE_LIBRARIES ${${upper}_LIBRARY})
endforeach()

# Coin, SoXt and FreeImage (the media references use it).
find_library(COIN_LIBRARY NAMES Coin)
find_library(SOXT_LIBRARY NAMES SoXt)
find_library(FREEIMAGE_LIBRARY NAMES freeimage)
# Motif (which SoXt uses) must be loaded before Xt: it replaces the vendor
# shell of Xt, and with Xt first SoXt fails with an X error (BadWindow).
find_library(XM_LIBRARY NAMES Xm)
find_library(XT_LIBRARY NAMES Xt)
find_library(XMU_LIBRARY NAMES Xmu)
find_library(XEXT_LIBRARY NAMES Xext)
find_package(X11 REQUIRED)
foreach(var COIN_LIBRARY SOXT_LIBRARY FREEIMAGE_LIBRARY XM_LIBRARY XT_LIBRARY
    XMU_LIBRARY XEXT_LIBRARY)
  if (NOT ${var})
    message(FATAL_ERROR "${var} not found: install Coin, SoXt, FreeImage, Motif and Xt, "
      "and give their prefix in CMAKE_PREFIX_PATH")
  endif()
  message(STATUS "Using ${${var}}")
endforeach()

# The parts that the player is linked with, as in the autotools build. The
# modules have no soname and no lib prefix: they are linked by file name
# (-l:file), and found at run time through LD_LIBRARY_PATH.
set(PARTS_LINKED Mle3dRole Mle3dColorMapMediaRef Mle3dModelMediaRef
  Mle3dTextureMapMediaRef Mle3dSet MleIvStage Mle2dRole Mle2dSet)
foreach(part ${PARTS_LINKED})
  set(file ${part}${POSTFIX}.so)
  if (NOT EXISTS ${PARTS_LIB_DIR}/${file})
    message(FATAL_ERROR "Could not find ${PARTS_LIB_DIR}/${file}. "
      "Install the mle-parts into MLE_ROOT first.")
  endif()
  list(APPEND PARTS_LIBRARIES -l:${file})
endforeach()

# Specify the compiler macro definitions
add_compile_definitions(
  MLE_REHEARSAL
  MLE_DIGITAL_WORKPRINT
  MLE_NOT_UTIL_DLL
  MLE_NOT_RUNTIME_DLL
  MLE_NOT_DWP_DLL
  $<$<CONFIG:Debug>:MLE_DEBUG>)

# The rehearsal player. --no-as-needed keeps the libraries that only the
# modules use (Coin, SoXt, FreeImage), as a title does.
add_executable(player ../../src/title.cxx ../../src/main.cxx)
target_include_directories(player PRIVATE $ENV{MLE_ROOT}/include ${X11_INCLUDE_DIR})
target_link_options(player PRIVATE -Wl,--no-as-needed -L${PARTS_LIB_DIR})
target_link_libraries(player
  ${CORE_LIBRARIES}
  ${PARTS_LIBRARIES}
  ${SOXT_LIBRARY}
  ${COIN_LIBRARY}
  ${FREEIMAGE_LIBRARY}
  ${XM_LIBRARY}
  ${XT_LIBRARY}
  ${XMU_LIBRARY}
  ${X11_X11_LIB}
  ${XEXT_LIBRARY}
  ${CMAKE_DL_LIBS})
install(TARGETS player RUNTIME DESTINATION bin/rehearsal)
