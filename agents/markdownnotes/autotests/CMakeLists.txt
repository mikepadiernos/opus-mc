# SPDX-FileCopyrightText: none
# SPDX-License-Identifier: BSD-3-Clause
add_executable(notefilestest notefilestest.cpp)
target_link_libraries(
    notefilestest
    opusmcnotecore
    Qt::Test
)
add_test(NAME notefilestest COMMAND notefilestest)
ecm_mark_as_test(notefilestest)

# Runs the resource in an isolated Akonadi environment; the build tree's agent
# description and executable are found through XDG_DATA_DIRS and PATH.
file(
    COPY
        ${CMAKE_CURRENT_SOURCE_DIR}/../opusmcmarkdownnotesresource.desktop
    DESTINATION ${CMAKE_CURRENT_BINARY_DIR}/share/akonadi/agents
)
add_akonadi_isolated_test(SOURCE markdownnotesresourcetest.cpp LINK_LIBRARIES opusmcnotecore Qt::Test Qt::DBus Qt::Widgets KPim6::AkonadiCore)
add_dependencies(markdownnotesresourcetest akonadi_opusmc_markdown_notes_resource)
set_property(
    TEST
        akonadi-sqlite-markdownnotesresourcetest
    APPEND
    PROPERTY
        ENVIRONMENT
            "PATH=$<TARGET_FILE_DIR:akonadi_opusmc_markdown_notes_resource>:$ENV{PATH}"
            "XDG_DATA_DIRS=${CMAKE_CURRENT_BINARY_DIR}/share:/usr/local/share:/usr/share"
)
