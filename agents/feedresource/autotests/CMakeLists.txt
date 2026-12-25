# SPDX-FileCopyrightText: none
# SPDX-License-Identifier: BSD-3-Clause
foreach(
    _test
    feedparsertest
    feedstoretest
    feedfetchertest
    articlesynctest
    readablecontenttest
)
    add_executable(${_test} ${_test}.cpp)
    target_compile_definitions(${_test} PRIVATE FEED_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data")
    target_link_libraries(
        ${_test}
        opusmcfeedcore
        Qt::Test
    )
    add_test(NAME ${_test} COMMAND ${_test})
    ecm_mark_as_test(${_test})
endforeach()

# Runs the resource in an isolated Akonadi environment; the build tree's agent
# description and executable are found through XDG_DATA_DIRS and PATH.
file(
    COPY
        ${CMAKE_CURRENT_SOURCE_DIR}/../opusmcfeedresource.desktop
    DESTINATION ${CMAKE_CURRENT_BINARY_DIR}/share/akonadi/agents
)
file(COPY ${CMAKE_CURRENT_SOURCE_DIR}/../opus-mc-feeds.xml DESTINATION ${CMAKE_CURRENT_BINARY_DIR}/share/mime/packages)
add_akonadi_isolated_test(SOURCE feedresourcetest.cpp LINK_LIBRARIES opusmcfeedcore Qt::Test Qt::Widgets KPim6::AkonadiCore)
add_dependencies(feedresourcetest akonadi_opusmc_feed_resource)
set_property(
    TEST
        akonadi-sqlite-feedresourcetest
    APPEND
    PROPERTY
        ENVIRONMENT
            "PATH=$<TARGET_FILE_DIR:akonadi_opusmc_feed_resource>:$ENV{PATH}"
            "XDG_DATA_DIRS=${CMAKE_CURRENT_BINARY_DIR}/share:/usr/local/share:/usr/share"
)
