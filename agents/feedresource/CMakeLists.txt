# SPDX-FileCopyrightText: none
# SPDX-License-Identifier: BSD-3-Clause
# The News feed resource: a core library with parsing (#158), the
# subscription store, downloads, and article storage in Akonadi, and the
# Akonadi resource process (#162).
add_definitions(-DTRANSLATION_DOMAIN=\"akonadi_opusmc_feed_resource\")

add_library(opusmcfeedcore STATIC)
target_sources(
    opusmcfeedcore
    PRIVATE
        articlesync.cpp
        articlesync.h
        feedattribute.cpp
        feedattribute.h
        feedcredentials.cpp
        feedcredentials.h
        feedfetcher.cpp
        feedfetcher.h
        feedparser.cpp
        feedparser.h
        feedstore.cpp
        feedstore.h
        readablecontent.cpp
        readablecontent.h
)
# Linked into the main application's shared library as well as the resource.
set_target_properties(
    opusmcfeedcore
    PROPERTIES
        POSITION_INDEPENDENT_CODE
            ON
)
target_include_directories(opusmcfeedcore PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(
    opusmcfeedcore
    PUBLIC
        Qt::Core
        Qt::Network
        KF6::I18n
        KF6::Syndication
        KPim6::AkonadiCore
        qt6keychain
)

add_executable(akonadi_opusmc_feed_resource)
target_sources(
    akonadi_opusmc_feed_resource
    PRIVATE
        feedresource.cpp
        feedresource.h
)
ecm_qt_declare_logging_category(akonadi_opusmc_feed_resource HEADER feedresource_debug.h IDENTIFIER FEEDRESOURCE_LOG CATEGORY_NAME org.kde.pim.opusmc.feedresource
    DESCRIPTION "Opus MC feed resource"
    EXPORT KMAIL
)
target_link_libraries(
    akonadi_opusmc_feed_resource
    opusmcfeedcore
    KPim6::AkonadiAgentBase
    KF6::ConfigCore
)
install(
    TARGETS
        akonadi_opusmc_feed_resource
        ${KDE_INSTALL_TARGETS_DEFAULT_ARGS}
)
install(FILES opusmcfeedresource.desktop DESTINATION "${KDE_INSTALL_DATAROOTDIR}/akonadi/agents")
# Akonadi checks item MIME types against the shared MIME database.
install(FILES opus-mc-feeds.xml DESTINATION ${KDE_INSTALL_MIMEDIR})
find_package(SharedMimeInfo)
if(SharedMimeInfo_FOUND)
    update_xdg_mimetypes(${KDE_INSTALL_MIMEDIR})
endif()

if(BUILD_TESTING)
    add_subdirectory(autotests)
endif()
