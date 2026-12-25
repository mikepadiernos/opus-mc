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
