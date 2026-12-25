# Copyright (C) 2026 Quarry contributors
# SPDX-License-Identifier: GPL-3.0-only WITH Qt-GPL-exception-1.0

# Tests of Pull Latest Version. They run on the computer, with any Qt 6 and git, once
# scripts/fetch-sources.sh and scripts/build-qtcreator-android.sh have put the patched sources in place:
#   cmake -S tests/gitupdate -B build/gitupdate -DCMAKE_PREFIX_PATH=<Qt> && cmake --build build/gitupdate
#   build/gitupdate/tst_gitupdate
cmake_minimum_required(VERSION 3.21)
project(tst_gitupdate LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_AUTOMOC ON)
find_package(Qt6 REQUIRED COMPONENTS Core Test)

set(QTC ${CMAKE_CURRENT_SOURCE_DIR}/../../sources/qtc/src)
add_executable(tst_gitupdate
    tst_gitupdate.cpp
    ${QTC}/plugins/git/gitupdate.cpp
    ${QTC}/plugins/git/conflicttext.cpp
    ${QTC}/libs/utils/quarrygit.cpp
)
target_include_directories(tst_gitupdate PRIVATE ${QTC}/libs ${QTC}/plugins/git)
target_compile_definitions(tst_gitupdate PRIVATE QTCREATOR_UTILS_STATIC_LIB)
target_link_libraries(tst_gitupdate PRIVATE Qt6::Core Qt6::Test)
