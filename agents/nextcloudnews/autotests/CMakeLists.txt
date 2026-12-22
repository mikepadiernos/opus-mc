# SPDX-FileCopyrightText: none
# SPDX-License-Identifier: BSD-3-Clause
# nextcloudnewslivetest skips itself unless a real server is configured; see
# docs/integrations/nextcloud.md.
foreach(_test nextcloudnewsclienttest nextcloudnewslivetest)
    add_executable(${_test} ${_test}.cpp)
    target_link_libraries(
        ${_test}
        opusmcnextcloudnews
        Qt::Test
    )
    add_test(NAME ${_test} COMMAND ${_test})
    ecm_mark_as_test(${_test})
endforeach()

if(TARGET akonadi_opusmc_nextcloud_news_resource)
    # Runs the resource in an isolated Akonadi environment against an in-process
    # News server; the build tree's agent description and executable are found
    # through XDG_DATA_DIRS and PATH.
    file(
        COPY
            ${CMAKE_CURRENT_SOURCE_DIR}/../opusmcnextcloudnewsresource.desktop
        DESTINATION ${CMAKE_CURRENT_BINARY_DIR}/share/akonadi/agents
    )
    file(
        COPY
            ${CMAKE_CURRENT_SOURCE_DIR}/../../feedresource/opus-mc-feeds.xml
        DESTINATION ${CMAKE_CURRENT_BINARY_DIR}/share/mime/packages
    )
    add_akonadi_isolated_test(SOURCE nextcloudnewsresourcetest.cpp LINK_LIBRARIES opusmcnextcloudnews Qt::Test Qt::DBus Qt::Widgets KPim6::AkonadiCore)
    # The live check skips itself unless a real server is configured.
    add_akonadi_isolated_test(SOURCE nextcloudnewsresourcelivetest.cpp LINK_LIBRARIES opusmcnextcloudnews Qt::Test Qt::DBus Qt::Widgets KPim6::AkonadiCore)
    foreach(_test nextcloudnewsresourcetest nextcloudnewsresourcelivetest)
        add_dependencies(${_test} akonadi_opusmc_nextcloud_news_resource)
        set_property(
            TEST
                akonadi-sqlite-${_test}
            APPEND
            PROPERTY
                ENVIRONMENT
                    "PATH=$<TARGET_FILE_DIR:akonadi_opusmc_nextcloud_news_resource>:$ENV{PATH}"
                    "XDG_DATA_DIRS=${CMAKE_CURRENT_BINARY_DIR}/share:/usr/local/share:/usr/share"
        )
    endforeach()
endif()
