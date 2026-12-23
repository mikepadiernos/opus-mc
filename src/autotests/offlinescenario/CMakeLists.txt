# SPDX-FileCopyrightText: none
# SPDX-License-Identifier: BSD-3-Clause
# The offline scenario (docs/philosophy/scope.md#offline-scenario) against
# local test servers. Each test skips itself unless its server is configured
# (docs/testing/local-services.md), so CI only builds them.
add_akonadi_isolated_test(SOURCE imapofflinescenariotest.cpp LINK_LIBRARIES
    Qt::Test
    Qt::DBus
    Qt::Network
    Qt::Widgets
    KPim6::AkonadiCore
)
add_akonadi_isolated_test(SOURCE davofflinescenariotest.cpp ADDITIONAL_SOURCES ../../accounts/changejournal.cpp LINK_LIBRARIES
    Qt::Test
    Qt::DBus
    Qt::Network
    Qt::Widgets
    KPim6::AkonadiCore
    qt6keychain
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
