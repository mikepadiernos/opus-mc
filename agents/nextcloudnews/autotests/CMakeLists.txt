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
