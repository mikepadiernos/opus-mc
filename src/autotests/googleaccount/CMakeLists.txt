# SPDX-FileCopyrightText: none
# SPDX-License-Identifier: BSD-3-Clause
# Google account setup (#500) against an isolated Akonadi with KDE's IMAP
# resource; the test skips itself where it is not installed.
add_akonadi_isolated_test(SOURCE googleaccountsetuptest.cpp ADDITIONAL_SOURCES ../../accounts/googleaccountsetup.cpp LINK_LIBRARIES
    Qt::Test
    Qt::DBus
    Qt::Widgets
    KPim6::AkonadiCore
    KPim6::IdentityManagementCore
    KPim6::MailTransport
    KF6::ConfigCore
    KF6::I18n
)
