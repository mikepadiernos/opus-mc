# SPDX-FileCopyrightText: none
# SPDX-License-Identifier: BSD-3-Clause
# Client for the Nextcloud Notes API v1, for optional Nextcloud Notes sync.
add_definitions(-DTRANSLATION_DOMAIN=\"akonadi_opusmc_nextcloud_notes\")

add_library(opusmcnextcloudnotes STATIC)
target_sources(
    opusmcnextcloudnotes
    PRIVATE
        nextcloudnotesclient.cpp
        nextcloudnotesclient.h
)
set_target_properties(
    opusmcnextcloudnotes
    PROPERTIES
        POSITION_INDEPENDENT_CODE
            ON
)
target_include_directories(opusmcnextcloudnotes PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(
    opusmcnextcloudnotes
    PUBLIC
        Qt::Core
        Qt::Network
        KF6::I18n
)

if(BUILD_TESTING)
    add_subdirectory(autotests)
endif()
