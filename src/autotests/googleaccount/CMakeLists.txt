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
# Renaming accounts (#509) with KDE's IMAP and Google resources; each case skips
# itself where its resource is not installed.
add_akonadi_isolated_test(SOURCE accountnamestest.cpp ADDITIONAL_SOURCES ../../accounts/accountnames.cpp LINK_LIBRARIES
    Qt::Test
    Qt::DBus
    Qt::Widgets
    KPim6::AkonadiCore
    KF6::ConfigCore
    KF6::I18n
)
