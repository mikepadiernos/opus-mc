# SPDX-FileCopyrightText: none
# SPDX-License-Identifier: BSD-3-Clause
# Parsing and discovery core for the News feed resource (#158).
add_library(opusmcfeedcore STATIC)
target_sources(
    opusmcfeedcore
    PRIVATE
        feedparser.cpp
        feedparser.h
)
target_link_libraries(
    opusmcfeedcore
    PUBLIC
        Qt::Core
        KF6::Syndication
)

if(BUILD_TESTING)
    add_subdirectory(autotests)
endif()
