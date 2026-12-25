# SPDX-FileCopyrightText: none
# SPDX-License-Identifier: BSD-3-Clause
# Local sources (#373) against an isolated Akonadi with KDE's iCalendar and
# contacts resources; the test skips itself where they are not installed.
add_akonadi_isolated_test(SOURCE localsourcestest.cpp ADDITIONAL_SOURCES ../../accounts/localsources.cpp LINK_LIBRARIES
    Qt::Test
    Qt::DBus
    Qt::Widgets
    KPim6::AkonadiCore
    KF6::ConfigCore
    KF6::I18n
)
