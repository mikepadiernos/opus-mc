# SPDX-FileCopyrightText: none
# SPDX-License-Identifier: BSD-3-Clause
# Notes as Markdown files in a folder on this computer (#305).
add_definitions(-DTRANSLATION_DOMAIN=\"akonadi_opusmc_markdown_notes_resource\")

add_library(opusmcnotecore STATIC)
target_sources(
    opusmcnotecore
    PRIVATE
        notefiles.cpp
        notefiles.h
)
# Linked into the main application's shared library as well as the resource.
set_target_properties(
    opusmcnotecore
    PROPERTIES
        POSITION_INDEPENDENT_CODE
            ON
)
target_include_directories(opusmcnotecore PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(opusmcnotecore PUBLIC Qt::Core)

add_executable(akonadi_opusmc_markdown_notes_resource)
target_sources(
    akonadi_opusmc_markdown_notes_resource
    PRIVATE
        markdownnotesresource.cpp
        markdownnotesresource.h
)
ecm_qt_declare_logging_category(akonadi_opusmc_markdown_notes_resource HEADER markdownnotesresource_debug.h IDENTIFIER MARKDOWNNOTESRESOURCE_LOG CATEGORY_NAME org.kde.pim.opusmc.markdownnotes
    DESCRIPTION "Opus MC Markdown notes resource"
    EXPORT KMAIL
)
target_link_libraries(
    akonadi_opusmc_markdown_notes_resource
    opusmcnotecore
    KPim6::AkonadiAgentBase
    KF6::ConfigCore
    KF6::CoreAddons
    KF6::I18n
    Qt::DBus
)
install(
    TARGETS
        akonadi_opusmc_markdown_notes_resource
        ${KDE_INSTALL_TARGETS_DEFAULT_ARGS}
)
install(FILES opusmcmarkdownnotesresource.desktop DESTINATION "${KDE_INSTALL_DATAROOTDIR}/akonadi/agents")

if(BUILD_TESTING)
    add_subdirectory(autotests)
endif()
