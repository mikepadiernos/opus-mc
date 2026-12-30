# SPDX-FileCopyrightText: none
# SPDX-License-Identifier: BSD-3-Clause
# Client for the Nextcloud Deck REST API, and the mapping of cards to to-dos,
# for optional Nextcloud Deck sync.
add_definitions(-DTRANSLATION_DOMAIN=\"akonadi_opusmc_nextcloud_deck\")

add_library(opusmcnextclouddeck STATIC)
target_sources(
    opusmcnextclouddeck
    PRIVATE
        deckmapping.cpp
        deckmapping.h
        nextclouddeckclient.cpp
        nextclouddeckclient.h
)
set_target_properties(
    opusmcnextclouddeck
    PROPERTIES
        POSITION_INDEPENDENT_CODE
            ON
)
target_include_directories(opusmcnextclouddeck PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(
    opusmcnextclouddeck
    PUBLIC
        Qt::Core
        Qt::Network
        KF6::CalendarCore
        KF6::I18n
)
