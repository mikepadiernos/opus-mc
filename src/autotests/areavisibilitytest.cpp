/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../configuredialog/areavisibilitysettingswidget.h"
#include "../configuredialog/windowtoolbarssettingswidget.h"
#include "../widgets/areashortcuts.h"
#include "../widgets/sidebarpresentation.h"

#include <KActionCollection>
#include <KConfigGroup>
#include <KStandardAction>
#include <KStandardShortcut>
#include <KToggleAction>
#include <KToolBar>
#include <KXmlGuiWindow>
#include <QApplication>
#include <QCheckBox>
#include <QFile>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QPushButton>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QStatusBar>
#include <QTest>
#include <QXmlStreamReader>

#include <algorithm>

using namespace Qt::Literals::StringLiterals;
using KMail::AreaVisibilitySettingsWidget;

namespace
{
/** Reads the View menu of an XMLGUI file: actions, action lists as "list:", and submenus as "menu:", in document order. */
QStringList viewMenuEntries(const QString &path, int *version)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    QXmlStreamReader xml(&file);
    QStringList entries;
    int depth = 0;
    while (!xml.atEnd()) {
        xml.readNext();
        if (xml.isStartElement()) {
            if (xml.name() == "gui"_L1) {
                *version = xml.attributes().value("version"_L1).toInt();
            } else if (xml.name() == "Menu"_L1) {
                if (depth > 0) {
                    entries << u"menu:"_s + xml.attributes().value("name"_L1).toString();
                    ++depth;
                } else if (xml.attributes().value("name"_L1) == "view"_L1) {
                    depth = 1;
                }
            } else if (depth > 0 && xml.name() == "Action"_L1) {
                entries << xml.attributes().value("name"_L1).toString();
            } else if (depth > 0 && xml.name() == "ActionList"_L1) {
                entries << u"list:"_s + xml.attributes().value("name"_L1).toString();
            }
        } else if (xml.isEndElement() && xml.name() == "Menu"_L1 && depth > 0) {
            --depth;
        }
    }
    return entries;
}

/** A main window that registers the View menu's area actions as KMMainWin and KMMainWidget do. */
class AreaWindow : public KXmlGuiWindow
{
public:
    AreaWindow()
    {
        KStandardAction::showMenubar(nullptr, nullptr, actionCollection());
        createStandardStatusBarAction();
        actionCollection()->addAction(u"view_show_main_toolbar"_s, KMail::SidebarPresentation::createVisibilityAction(this));
        for (const auto name : {"view_folder_accordion",
                                "view_show_unified_section",
                                "view_show_snoozed_section",
                                "view_local_folder_section",
                                "view_show_folder_list",
                                "view_show_message_preview"}) {
            auto action = new KToggleAction(QString::fromLatin1(name), this);
            action->setChecked(true);
            actionCollection()->addAction(QLatin1StringView(name), action);
        }
        statusBar()->show();
        KMail::AreaShortcuts::assignDefaults(actionCollection());
        createGUI(QStringLiteral(KMMAINWIN_RC_PATH));
        // As KMMainWin does; applying the window settings checks Show Statusbar.
        setStateConfigGroup(u"Main Window"_s);
        setAutoSaveSettings(stateConfigGroup(), true);
        KMail::SidebarPresentation::syncVisibilityAction(this, actionCollection()->action(u"view_show_main_toolbar"_s));
    }
};

QList<QCheckBox *> checkBoxes(const AreaVisibilitySettingsWidget &widget)
{
    return widget.findChildren<QCheckBox *>();
}
} // namespace

class AreaVisibilityTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
    }

    void viewMenusListTheAreaActions_data()
    {
        QTest::addColumn<QString>("path");
        QTest::addColumn<int>("minimumVersion");
        QTest::addColumn<QStringList>("windowAreas");
        QTest::newRow("main window") << QStringLiteral(KMMAINWIN_RC_PATH) << 570
                                     << QStringList{u"options_show_menubar"_s,
                                                    u"view_show_main_toolbar"_s,
                                                    u"view_show_folder_list"_s,
                                                    u"view_show_message_preview"_s,
                                                    u"options_show_statusbar"_s};
        // The Kontact part has no menu bar, toolbar, or status bar of its own.
        QTest::newRow("part") << QStringLiteral(KMAIL_PART_RC_PATH) << 567 << QStringList{u"view_show_folder_list"_s, u"view_show_message_preview"_s};
    }

    void viewMenusListTheAreaActions()
    {
        QFETCH(QString, path);
        QFETCH(int, minimumVersion);
        QFETCH(QStringList, windowAreas);
        int version = 0;
        const QStringList entries = viewMenuEntries(path, &version);
        // Bumped when the area actions were added, so a saved copy cannot hide them.
        QVERIFY(version >= minimumVersion);
        const QStringList sections{u"view_folder_accordion"_s,
                                   u"menu:view_folder_sections"_s,
                                   u"view_show_unified_section"_s,
                                   u"view_show_snoozed_section"_s,
                                   u"view_local_folder_section"_s,
                                   u"list:view_account_sections"_s,
                                   u"view_folder_columns"_s,
                                   u"view_one_column"_s,
                                   u"view_one_column_narrow"_s};
        QCOMPARE(entries.mid(0, sections.size()), sections);
        QCOMPARE(entries.mid(sections.size(), windowAreas.size()), windowAreas);
    }

    void windowActionsShowAndHideTheirAreas()
    {
        AreaWindow window;
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        auto toolBar = window.toolBar(u"mainToolBar"_s);
        auto toolBarAction = window.actionCollection()->action(u"view_show_main_toolbar"_s);
        auto statusBarAction = window.actionCollection()->action(u"options_show_statusbar"_s);
        QVERIFY(toolBarAction && statusBarAction);
        QVERIFY(toolBar->isVisible());
        QVERIFY(toolBarAction->isChecked());
        toolBarAction->trigger();
        QVERIFY(!toolBar->isVisible());
        toolBar->show();
        QVERIFY(toolBarAction->isChecked());
        toolBar->hide();
        QVERIFY(!toolBarAction->isChecked());
        QVERIFY(statusBarAction->isChecked());
        statusBarAction->trigger();
        QVERIFY(!window.statusBar()->isVisible());

        auto sections = window.findChild<QMenu *>(u"view_folder_sections"_s);
        QVERIFY(sections);
        auto account = new KToggleAction(u"Show first@example.org Section"_s, &window);
        window.actionCollection()->addAction(u"view_show_folder_section_account_4"_s, account);
        window.plugActionList(u"view_account_sections"_s, {account});
        QVERIFY(sections->actions().contains(account));
        QVERIFY(sections->actions().contains(window.actionCollection()->action(u"view_show_unified_section"_s)));
    }

    void searchFieldHasOneSetting_data()
    {
        QTest::addColumn<QString>("path");
        QTest::newRow("main window") << QStringLiteral(KMMAINWIN_RC_PATH);
        QTest::newRow("part") << QStringLiteral(KMAIL_PART_RC_PATH);
    }

    void searchFieldHasOneSetting()
    {
        // Show Search Toolbar, in View > Search and Filters and in Settings, replaces messagelib's Show Quick Search Bar.
        QFETCH(QString, path);
        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadOnly));
        QVERIFY(!file.readAll().contains("show_quick_search"));
    }

    void areaActionsHaveDefaultShortcuts()
    {
        const auto defaults = KMail::AreaShortcuts::defaults();
        QCOMPARE(defaults.size(), 7);
        QSet<QKeySequence> standard;
        for (int id = KStandardShortcut::AccelNone + 1; id < KStandardShortcut::StandardShortcutCount; ++id) {
            for (const QKeySequence &sequence : KStandardShortcut::shortcut(static_cast<KStandardShortcut::StandardShortcut>(id))) {
                standard.insert(sequence);
            }
        }
        QSet<QKeySequence> seen;
        int digit = Qt::Key_1;
        for (const auto &entry : defaults) {
            QCOMPARE(entry.shortcut, QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key(digit++)));
            QVERIFY2(!seen.contains(entry.shortcut), entry.actionName);
            QVERIFY2(!standard.contains(entry.shortcut), entry.actionName);
            seen.insert(entry.shortcut);
        }

        int version = 0;
        const QStringList entries = viewMenuEntries(QStringLiteral(KMMAINWIN_RC_PATH), &version);
        AreaWindow window;
        for (const auto &entry : defaults) {
            const QString name = QLatin1StringView(entry.actionName);
            QVERIFY2(entries.contains(name), entry.actionName);
            QAction *action = window.actionCollection()->action(name);
            QVERIFY2(action, entry.actionName);
            QCOMPARE(window.actionCollection()->defaultShortcut(action), entry.shortcut);
            QCOMPARE(action->shortcut(), entry.shortcut);
        }
        // Show Menubar keeps KDE's standard shortcut.
        QCOMPARE(window.actionCollection()->action(u"options_show_menubar"_s)->shortcut(), QKeySequence(Qt::CTRL | Qt::Key_M));
        KMail::AreaShortcuts::assignDefaults(nullptr);
    }

    void settingsListAndApplyTheAreas()
    {
        QWidget owner;
        auto statusBar = new KToggleAction(u"Show St&atusbar"_s, &owner);
        statusBar->setChecked(true);
        // Show Menubar acts only when triggered, not when merely checked.
        auto menuBar = new QAction(u"Show &Menubar"_s, &owner);
        menuBar->setCheckable(true);
        menuBar->setChecked(true);
        int menuBarTriggers = 0;
        connect(menuBar, &QAction::triggered, &owner, [&menuBarTriggers]() {
            ++menuBarTriggers;
        });
        auto unified = new KToggleAction(u"Show Unified Mailboxes Section"_s, &owner);
        unified->setChecked(false);
        auto local = new KToggleAction(u"Show Local Folder Section"_s, &owner);
        local->setChecked(true);
        local->setEnabled(false);

        AreaVisibilitySettingsWidget widget;
        QVERIFY(widget.findChild<QLabel *>()->text().contains(u"main window"_s) || !widget.findChildren<QLabel *>().isEmpty());
        QSignalSpy changed(&widget, &AreaVisibilitySettingsWidget::changed);
        widget.setActions({menuBar, nullptr, statusBar}, {unified, local});
        QCOMPARE(changed.count(), 0);
        const auto boxes = checkBoxes(widget);
        QCOMPARE(boxes.size(), 4);
        QCOMPARE(boxes.at(0)->text(), u"Show Menubar"_s);
        QVERIFY(widget.isShown(statusBar));
        QVERIFY(!widget.isShown(unified));
        QVERIFY(!boxes.at(3)->isEnabled());

        boxes.at(0)->setChecked(false);
        boxes.at(1)->setChecked(false);
        QCOMPARE(changed.count(), 2);
        QVERIFY(statusBar->isChecked());
        QVERIFY(widget.apply());
        QVERIFY(!statusBar->isChecked());
        QVERIFY(!menuBar->isChecked());
        QCOMPARE(menuBarTriggers, 1);
        QVERIFY(!widget.apply());

        widget.restoreDefaults();
        QCOMPARE(changed.count(), 3);
        QVERIFY(widget.isShown(unified));
        QVERIFY(widget.apply());
        QVERIFY(unified->isChecked());
        QVERIFY(statusBar->isChecked());
        QVERIFY(local->isChecked());

        delete statusBar;
        QVERIFY(!widget.apply());
        widget.setActions({}, {});
        QVERIFY(checkBoxes(widget).isEmpty());
    }

    void accordionEnablesTheFolderSections()
    {
        // Accordion Folder List is in Settings as well as the View menu (#408); the sections need it on.
        QWidget owner;
        auto accordion = new KToggleAction(u"Accordion &Folder List"_s, &owner);
        accordion->setChecked(false);
        auto unified = new KToggleAction(u"Show Unified Mailboxes Section"_s, &owner);
        unified->setChecked(false);
        unified->setEnabled(false);
        connect(accordion, &QAction::toggled, unified, &QAction::setEnabled);

        AreaVisibilitySettingsWidget widget;
        QSignalSpy changed(&widget, &AreaVisibilitySettingsWidget::changed);
        widget.setActions({}, {unified}, accordion);
        QCOMPARE(changed.count(), 0);
        const auto boxes = checkBoxes(widget);
        QCOMPARE(boxes.size(), 2);
        QCOMPARE(boxes.at(0)->text(), u"Accordion Folder List"_s);
        QVERIFY(!boxes.at(0)->isChecked());
        QVERIFY(!boxes.at(1)->isEnabled());
        QVERIFY(!boxes.at(1)->toolTip().isEmpty());

        // Turning the accordion on in Settings lets the sections be chosen before saving.
        boxes.at(0)->setChecked(true);
        QVERIFY(boxes.at(1)->isEnabled());
        QVERIFY(boxes.at(1)->toolTip().isEmpty());
        boxes.at(1)->setChecked(true);
        QVERIFY(widget.apply());
        QVERIFY(accordion->isChecked());
        QVERIFY(unified->isChecked());

        boxes.at(0)->setChecked(false);
        QVERIFY(!boxes.at(1)->isEnabled());
        QVERIFY(widget.apply());
        QVERIFY(!accordion->isChecked());
        QVERIFY(!unified->isEnabled());

        // The accordion is on by default.
        widget.restoreDefaults();
        QVERIFY(boxes.at(0)->isChecked());
        QVERIFY(boxes.at(1)->isEnabled());
        QVERIFY(widget.apply());
        QVERIFY(accordion->isChecked());
        QVERIFY(unified->isEnabled());
    }

    void unavailableTextNamesTheWindow()
    {
        AreaVisibilitySettingsWidget widget;
        widget.setUnavailableText(u"Open a composer window"_s);
        widget.setActions({}, {});
        const auto labels = widget.findChildren<QLabel *>();
        QVERIFY(std::any_of(labels.cbegin(), labels.cend(), [](const QLabel *label) {
            return label->text() == u"Open a composer window"_s && !label->isHidden();
        }));
    }

    void secondaryWindowsShowToolBarsFromTheViewMenu_data()
    {
        QTest::addColumn<QString>("path");
        QTest::addColumn<int>("minimumVersion");
        QTest::addColumn<QStringList>("toolBarActions");
        QTest::newRow("composer") << QStringLiteral(KMCOMPOSER_RC_PATH) << 528 << QStringList{u"view_show_main_toolbar"_s, u"view_show_direction_toolbar"_s};
        QTest::newRow("message window") << QStringLiteral(KMREADER_RC_PATH) << 534 << QStringList{u"view_show_main_toolbar"_s};
    }

    void secondaryWindowsShowToolBarsFromTheViewMenu()
    {
        // View and Settings show the toolbars in place of KDE's Settings > Show Toolbar, and Configure Toolbars is in
        // the toolbars' context menu and Settings, not the Settings menu too (#408).
        QFETCH(QString, path);
        QFETCH(int, minimumVersion);
        QFETCH(QStringList, toolBarActions);
        int version = 0;
        const QStringList entries = viewMenuEntries(path, &version);
        QVERIFY(version >= minimumVersion);
        for (const QString &name : std::as_const(toolBarActions)) {
            QVERIFY2(entries.contains(name), qPrintable(name));
        }
        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QByteArray rc = file.readAll();
        QVERIFY(!rc.contains("StandardToolBarMenuHandler"));
        QVERIFY(!rc.contains("options_configure_toolbars"));
        // Without noMerge, KDE's standard Settings menu would add Configure Toolbars back.
        QVERIFY(rc.contains(R"(<Menu noMerge="1" name="settings")"));
    }

    void windowToolBarsFollowTheLastWindow()
    {
        const QString unavailable = u"Open a test window"_s;
        const QStringList actionNames{u"view_show_main_toolbar"_s};
        {
            KMail::WindowToolBarsSettingsWidget widget(QByteArrayLiteral("KXmlGuiWindow"), actionNames, unavailable);
            QVERIFY(widget.findChildren<QCheckBox *>().isEmpty());
            QVERIFY(!widget.findChild<QPushButton *>()->isEnabled());
        }

        KXmlGuiWindow window;
        KToolBar *bar = window.toolBar(u"mainToolBar"_s);
        QAction *show = KMail::SidebarPresentation::createVisibilityAction(&window);
        window.actionCollection()->addAction(u"view_show_main_toolbar"_s, show);
        int configured = 0;
        auto configure = new QAction(u"Configure &Toolbars…"_s, &window);
        window.actionCollection()->addAction(u"options_configure_toolbars"_s, configure);
        connect(configure, &QAction::triggered, &window, [&configured]() {
            ++configured;
        });
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        KMail::SidebarPresentation::syncVisibilityAction(&window, show);
        QCOMPARE(KMail::WindowToolBarsSettingsWidget::lastWindow(QByteArrayLiteral("KXmlGuiWindow")), &window);
        QVERIFY(!KMail::WindowToolBarsSettingsWidget::lastWindow(QByteArrayLiteral("KMComposerWin")));

        KMail::WindowToolBarsSettingsWidget widget(QByteArrayLiteral("KXmlGuiWindow"), actionNames, unavailable);
        QSignalSpy changed(&widget, &KMail::WindowToolBarsSettingsWidget::changed);
        const auto boxes = widget.findChildren<QCheckBox *>();
        QCOMPARE(boxes.size(), 1);
        QCOMPARE(boxes.first()->text(), u"Show Main Toolbar"_s);
        QVERIFY(boxes.first()->isChecked());
        auto button = widget.findChild<QPushButton *>();
        QVERIFY(button->isEnabled());
        QCOMPARE(button->text(), u"Configure Toolbars…"_s);

        boxes.first()->setChecked(false);
        QCOMPARE(changed.count(), 1);
        QVERIFY(bar->isVisible());
        QVERIFY(widget.apply());
        QVERIFY(bar->isHidden());
        QVERIFY(!show->isChecked());
        button->click();
        QCOMPARE(configured, 1);
    }
};

QTEST_MAIN(AreaVisibilityTest)
#include "areavisibilitytest.moc"
