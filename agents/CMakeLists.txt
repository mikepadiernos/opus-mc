# SPDX-FileCopyrightText: none
# SPDX-License-Identifier: BSD-3-Clause
add_subdirectory(sendlateragent)
add_subdirectory(archivemailagent)
add_subdirectory(mailfilteragent)
add_subdirectory(followupreminderagent)
add_subdirectory(unifiedmailboxagent)
add_subdirectory(mailmergeagent)
add_subdirectory(snoozeagent)
add_subdirectory(conflictguard)
add_subdirectory(markdownnotes)
# Optional Nextcloud Notes sync.
add_subdirectory(nextcloudnotes)
# Optional Nextcloud Deck sync, shown with Tasks.
add_subdirectory(nextclouddeck)
if(KF6Syndication_FOUND)
    add_subdirectory(feedresource)
    # Optional Nextcloud News sync shares the feed reader's article model.
    add_subdirectory(nextcloudnews)
endif()
