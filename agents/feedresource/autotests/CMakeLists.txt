# SPDX-FileCopyrightText: none
# SPDX-License-Identifier: BSD-3-Clause
add_executable(feedparsertest feedparsertest.cpp)
target_compile_definitions(feedparsertest PRIVATE FEED_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data")
target_link_libraries(
    feedparsertest
    opusmcfeedcore
    Qt::Test
)
add_test(NAME feedparsertest COMMAND feedparsertest)
ecm_mark_as_test(feedparsertest)
