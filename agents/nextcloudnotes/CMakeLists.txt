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

# The resource keeps the app password in the system keychain.
if(TARGET qt6keychain)
    add_executable(akonadi_opusmc_nextcloud_notes_resource)
    target_sources(
        akonadi_opusmc_nextcloud_notes_resource
        PRIVATE
            nextcloudnotesresource.cpp
            nextcloudnotesresource.h
    )
    ecm_qt_declare_logging_category(akonadi_opusmc_nextcloud_notes_resource HEADER nextcloudnotesresource_debug.h IDENTIFIER NEXTCLOUDNOTESRESOURCE_LOG CATEGORY_NAME org.kde.pim.opusmc.nextcloudnotes
        DESCRIPTION "Opus MC Nextcloud Notes resource"
        EXPORT KMAIL
    )
    target_link_libraries(
        akonadi_opusmc_nextcloud_notes_resource
        opusmcnextcloudnotes
        KPim6::AkonadiAgentBase
        KF6::ConfigCore
        Qt::DBus
        qt6keychain
    )
    install(
        TARGETS
            akonadi_opusmc_nextcloud_notes_resource
            ${KDE_INSTALL_TARGETS_DEFAULT_ARGS}
    )
    install(FILES opusmcnextcloudnotesresource.desktop DESTINATION "${KDE_INSTALL_DATAROOTDIR}/akonadi/agents")
endif()

if(BUILD_TESTING)
    add_subdirectory(autotests)
endif()
