# SPDX-FileCopyrightText: none
# SPDX-License-Identifier: BSD-3-Clause
# Keeps both versions when a calendar or contact change made offline meets a
# different change on the server (#281).
add_definitions(-DTRANSLATION_DOMAIN=\"akonadi_opusmc_conflictguard_agent\")

add_library(opusmcconflictguard STATIC)
target_sources(
    opusmcconflictguard
    PRIVATE
        conflictcopy.cpp
        conflictcopy.h
        conflicttracker.cpp
        conflicttracker.h
)
set_target_properties(
    opusmcconflictguard
    PROPERTIES
        POSITION_INDEPENDENT_CODE
            ON
)
target_include_directories(opusmcconflictguard PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(opusmcconflictguard PUBLIC Qt::Core)

add_executable(akonadi_opusmc_conflictguard_agent)
target_sources(
    akonadi_opusmc_conflictguard_agent
    PRIVATE
        conflictguardagent.cpp
        conflictguardagent.h
)
ecm_qt_declare_logging_category(akonadi_opusmc_conflictguard_agent HEADER conflictguardagent_debug.h IDENTIFIER CONFLICTGUARDAGENT_LOG CATEGORY_NAME org.kde.pim.opusmc.conflictguard
    DESCRIPTION "Opus MC conflict guard agent"
    EXPORT KMAIL
)
target_link_libraries(
    akonadi_opusmc_conflictguard_agent
    opusmcconflictguard
    KPim6::AkonadiAgentBase
    KPim6::AkonadiCore
    KF6::I18n
    KF6::Notifications
)
install(
    TARGETS
        akonadi_opusmc_conflictguard_agent
        ${KDE_INSTALL_TARGETS_DEFAULT_ARGS}
)
install(FILES opusmcconflictguardagent.desktop DESTINATION "${KDE_INSTALL_DATAROOTDIR}/akonadi/agents")
install(FILES akonadi_opusmc_conflictguard_agent.notifyrc DESTINATION ${KDE_INSTALL_KNOTIFYRCDIR})

if(BUILD_TESTING)
    add_subdirectory(autotests)
endif()
