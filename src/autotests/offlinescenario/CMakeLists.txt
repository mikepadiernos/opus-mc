# SPDX-FileCopyrightText: none
# SPDX-License-Identifier: BSD-3-Clause
# The offline scenario (docs/philosophy/scope.md#offline-scenario) against
# local test servers. Each test skips itself unless its server is configured
# (docs/testing/local-services.md), so CI only builds them.
add_akonadi_isolated_test(SOURCE imapofflinescenariotest.cpp ADDITIONAL_SOURCES ../../accounts/changejournal.cpp LINK_LIBRARIES
    Qt::Test
    Qt::DBus
    Qt::Network
    Qt::Widgets
    KPim6::AkonadiCore
)
add_akonadi_isolated_test(SOURCE davofflinescenariotest.cpp ADDITIONAL_SOURCES ../../accounts/changejournal.cpp ../../accounts/conflictreport.cpp LINK_LIBRARIES
    Qt::Test
    Qt::DBus
    Qt::Network
    Qt::Widgets
    KPim6::AkonadiCore
    qt6keychain
)
# With the conflict guard agent from the build tree, the DAV test also checks
# that a conflict keeps both versions (#281).
file(
    COPY
        ${kmail_SOURCE_DIR}/agents/conflictguard/opusmcconflictguardagent.desktop
    DESTINATION ${CMAKE_CURRENT_BINARY_DIR}/share/akonadi/agents
)
add_dependencies(davofflinescenariotest akonadi_opusmc_conflictguard_agent)
set_property(
    TEST
        akonadi-sqlite-davofflinescenariotest
    APPEND
    PROPERTY
        ENVIRONMENT
            "PATH=$<TARGET_FILE_DIR:akonadi_opusmc_conflictguard_agent>:$ENV{PATH}"
            "XDG_DATA_DIRS=${CMAKE_CURRENT_BINARY_DIR}/share:/usr/local/share:/usr/share"
)
add_akonadi_isolated_test(SOURCE outboxofflinescenariotest.cpp LINK_LIBRARIES
    Qt::Test
    Qt::DBus
    Qt::Network
    Qt::Widgets
    KPim6::AkonadiCore
    KPim6::AkonadiMime
    KPim6::MailTransport
    KF6::Mime
)
