# SPDX-FileCopyrightText: none
# SPDX-License-Identifier: BSD-3-Clause
# nextcloudnoteslivetest skips itself unless a real server is configured; see
# docs/integrations/nextcloud.md.
foreach(_test nextcloudnotesclienttest nextcloudnoteslivetest)
    add_executable(${_test} ${_test}.cpp)
    target_link_libraries(
        ${_test}
        opusmcnextcloudnotes
        Qt::Test
    )
    add_test(NAME ${_test} COMMAND ${_test})
    ecm_mark_as_test(${_test})
endforeach()

if(TARGET akonadi_opusmc_nextcloud_notes_resource)
    # Runs the resource in an isolated Akonadi environment against an in-process
    # Notes server; the build tree's agent description and executable are found
    # through XDG_DATA_DIRS and PATH.
    file(
        COPY
            ${CMAKE_CURRENT_SOURCE_DIR}/../opusmcnextcloudnotesresource.desktop
        DESTINATION ${CMAKE_CURRENT_BINARY_DIR}/share/akonadi/agents
    )
    add_akonadi_isolated_test(SOURCE nextcloudnotesresourcetest.cpp LINK_LIBRARIES opusmcnextcloudnotes Qt::Test Qt::DBus Qt::Widgets KPim6::AkonadiCore)
    add_dependencies(nextcloudnotesresourcetest akonadi_opusmc_nextcloud_notes_resource)
    set_property(
        TEST
            akonadi-sqlite-nextcloudnotesresourcetest
        APPEND
        PROPERTY
            ENVIRONMENT
                "PATH=$<TARGET_FILE_DIR:akonadi_opusmc_nextcloud_notes_resource>:$ENV{PATH}"
                "XDG_DATA_DIRS=${CMAKE_CURRENT_BINARY_DIR}/share:/usr/local/share:/usr/share"
    )
endif()
