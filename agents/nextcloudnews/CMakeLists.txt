# SPDX-FileCopyrightText: none
# SPDX-License-Identifier: BSD-3-Clause
# Client for the Nextcloud News API v1.3, for optional Nextcloud News sync.
add_definitions(-DTRANSLATION_DOMAIN=\"akonadi_opusmc_nextcloud_news\")

add_library(opusmcnextcloudnews STATIC)
target_sources(
    opusmcnextcloudnews
    PRIVATE
        nextcloudnewsclient.cpp
        nextcloudnewsclient.h
)
set_target_properties(
    opusmcnextcloudnews
    PROPERTIES
        POSITION_INDEPENDENT_CODE
            ON
)
target_include_directories(opusmcnextcloudnews PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(
    opusmcnextcloudnews
    PUBLIC
        opusmcfeedcore
        Qt::Core
        Qt::Network
        KF6::I18n
)

# The resource keeps the app password in the system keychain.
if(TARGET qt6keychain)
    add_executable(akonadi_opusmc_nextcloud_news_resource)
    target_sources(
        akonadi_opusmc_nextcloud_news_resource
        PRIVATE
            nextcloudnewsresource.cpp
            nextcloudnewsresource.h
    )
    ecm_qt_declare_logging_category(akonadi_opusmc_nextcloud_news_resource HEADER nextcloudnewsresource_debug.h IDENTIFIER NEXTCLOUDNEWSRESOURCE_LOG CATEGORY_NAME org.kde.pim.opusmc.nextcloudnews
        DESCRIPTION "Opus MC Nextcloud News resource"
        EXPORT KMAIL
    )
    target_link_libraries(
        akonadi_opusmc_nextcloud_news_resource
        opusmcnextcloudnews
        KPim6::AkonadiAgentBase
        KF6::ConfigCore
        Qt::DBus
        qt6keychain
    )
    install(
        TARGETS
            akonadi_opusmc_nextcloud_news_resource
            ${KDE_INSTALL_TARGETS_DEFAULT_ARGS}
    )
    install(FILES opusmcnextcloudnewsresource.desktop DESTINATION "${KDE_INSTALL_DATAROOTDIR}/akonadi/agents")
endif()

if(BUILD_TESTING)
    add_subdirectory(autotests)
endif()
