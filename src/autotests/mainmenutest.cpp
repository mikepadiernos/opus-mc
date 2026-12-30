/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include <QFile>
#include <QHash>
#include <QTest>
#include <QXmlStreamReader>

using namespace Qt::Literals::StringLiterals;

namespace
{
struct MenuBar {
    int version = 0;
    /** The actions of each top-level menu, including its submenus, by menu name. */
    QHash<QString, QStringList> actions;
};

/** Reads the menu bar of an XMLGUI file. */
MenuBar readMenuBar(const QString &path)
{
    MenuBar bar;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return bar;
    }
    QXmlStreamReader xml(&file);
    bool inMenuBar = false;
    int depth = 0;
    QString topMenu;
    while (!xml.atEnd()) {
        xml.readNext();
        if (xml.isStartElement()) {
            if (xml.name() == "gui"_L1) {
                bar.version = xml.attributes().value("version"_L1).toInt();
            } else if (xml.name() == "MenuBar"_L1) {
                inMenuBar = true;
            } else if (inMenuBar && xml.name() == "Menu"_L1) {
                if (depth++ == 0) {
                    topMenu = xml.attributes().value("name"_L1).toString();
                }
            } else if (depth > 0 && xml.name() == "Action"_L1) {
                bar.actions[topMenu] << xml.attributes().value("name"_L1).toString();
            }
        } else if (xml.isEndElement()) {
            if (xml.name() == "MenuBar"_L1) {
                inMenuBar = false;
            } else if (inMenuBar && xml.name() == "Menu"_L1) {
                --depth;
            }
        }
    }
    return bar;
}
}

/** The main window's menu bar (#413): Accounts under File, and no Add Account under Settings. */
class MainMenuTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void fileMenuOpensTheAccountsWindow()
    {
        const MenuBar bar = readMenuBar(QStringLiteral(KMMAINWIN_RC_PATH));
        QVERIFY(bar.actions.value(u"file"_s).contains(u"opus_accounts"_s));
    }

    void settingsMenuHasNoAddAccount()
    {
        const MenuBar bar = readMenuBar(QStringLiteral(KMMAINWIN_RC_PATH));
        QVERIFY(!bar.actions.value(u"settings"_s).contains(u"accountWizard"_s));
        // Accounts are added from the Accounts window, so no menu offers the wizard.
        for (auto it = bar.actions.cbegin(); it != bar.actions.cend(); ++it) {
            QVERIFY2(!it.value().contains(u"accountWizard"_s), qPrintable(it.key()));
        }
    }

    void settingsMenuDoesNotRepeatTheViewMenu()
    {
        // Show Menubar and the toolbar are in the View menu and Settings, their two places (#408).
        const MenuBar bar = readMenuBar(QStringLiteral(KMMAINWIN_RC_PATH));
        QVERIFY(bar.actions.value(u"view"_s).contains(u"options_show_menubar"_s));
        QVERIFY(!bar.actions.value(u"settings"_s).contains(u"options_show_menubar"_s));
        QFile file(QStringLiteral(KMMAINWIN_RC_PATH));
        QVERIFY(file.open(QIODevice::ReadOnly));
        QVERIFY(!file.readAll().contains("StandardToolBarMenuHandler"));
    }

    void noMenuOpensTheToolbarEditor()
    {
        // The toolbar's context menu and Settings > Appearance > Layout open the toolbar editor, its two places (#408).
        const MenuBar bar = readMenuBar(QStringLiteral(KMMAINWIN_RC_PATH));
        QVERIFY(!bar.actions.isEmpty());
        for (auto it = bar.actions.cbegin(); it != bar.actions.cend(); ++it) {
            QVERIFY2(!it.value().contains(u"options_configure_toolbars"_s), qPrintable(it.key()));
        }
    }

    void versionChangedForSavedMenus()
    {
        // Saved menu customizations are merged only into a newer file version.
        QVERIFY(readMenuBar(QStringLiteral(KMMAINWIN_RC_PATH)).version >= 584);
    }
};

QTEST_GUILESS_MAIN(MainMenuTest)
#include "mainmenutest.moc"
