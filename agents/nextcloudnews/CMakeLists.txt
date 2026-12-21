# SPDX-FileCopyrightText: none
# SPDX-License-Identifier: BSD-3-Clause
# Client for the Nextcloud News API v1.3, for optional Nextcloud News sync.
add_definitions(-DTRANSLATION_DOMAIN=\"akonadi_opusmc_nextcloud_news\")

add_library(opusmcnextcloudnews STATIC)
target_sources(
    opusmcnextcloudnews
    PRIVATE
        nextcloudnewsclient.cpp
        nextcloudnewsclient.h
)
set_target_properties(
    opusmcnextcloudnews
    PROPERTIES
        POSITION_INDEPENDENT_CODE
            ON
)
target_include_directories(opusmcnextcloudnews PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(
    opusmcnextcloudnews
    PUBLIC
        opusmcfeedcore
        Qt::Core
        Qt::Network
        KF6::I18n
)

if(BUILD_TESTING)
    add_subdirectory(autotests)
endif()
