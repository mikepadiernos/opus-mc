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

# The resource keeps the app password in the system keychain.
if(TARGET qt6keychain)
    add_executable(akonadi_opusmc_nextcloud_deck_resource)
    target_sources(
        akonadi_opusmc_nextcloud_deck_resource
        PRIVATE
            nextclouddeckresource.cpp
            nextclouddeckresource.h
    )
    ecm_qt_declare_logging_category(akonadi_opusmc_nextcloud_deck_resource HEADER nextclouddeckresource_debug.h IDENTIFIER NEXTCLOUDDECKRESOURCE_LOG CATEGORY_NAME org.kde.pim.opusmc.nextclouddeck
        DESCRIPTION "Opus MC Nextcloud Deck resource"
        EXPORT KMAIL
    )
    target_link_libraries(
        akonadi_opusmc_nextcloud_deck_resource
        opusmcnextclouddeck
        KPim6::AkonadiAgentBase
        KF6::ConfigCore
        Qt::DBus
        Qt::Gui
        qt6keychain
    )
    install(
        TARGETS
            akonadi_opusmc_nextcloud_deck_resource
            ${KDE_INSTALL_TARGETS_DEFAULT_ARGS}
    )
    install(FILES opusmcnextclouddeckresource.desktop DESTINATION "${KDE_INSTALL_DATAROOTDIR}/akonadi/agents")
endif()

if(BUILD_TESTING)
    add_subdirectory(autotests)
endif()
