/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../widgets/sidebarpresentation.h"
#include "../configuredialog/sidebarsettingswidget.h"
#include "../widgets/maintoolbaractions.h"

#include <KActionCollection>
#include <KConfigGroup>
#include <KHamburgerMenu>
#include <KStandardAction>
#include <KToolBar>
#include <KXmlGuiWindow>
#include <QAccessible>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QIcon>
#include <QLabel>
#include <QPushButton>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTest>
#include <QToolButton>

#include <algorithm>

using namespace Qt::Literals::StringLiterals;
namespace Sidebar = KMail::SidebarPresentation;
using KMail::MainToolBarActions;
using KMail::SidebarSettingsWidget;

namespace
{
const QString stateGroupName = u"Main Window"_s;
const QString toolBarGroupName = u"Toolbar mainToolBar"_s;

/** A main window that builds kmmainwin.rc and saves its state like KMMainWin.
 */
class SidebarWindow : public KXmlGuiWindow
{
public:
    SidebarWindow()
    {
        for (const char *name : {MainToolBarActions::checkMailActionName,
                                 MainToolBarActions::networkActionName,
                                 MainToolBarActions::folderHistoryActionName,
                                 MainToolBarActions::filterLogActionName}) {
            actionCollection()->addAction(QLatin1StringView(name), new QAction(QString::fromLatin1(name), this));
        }
        auto showMenuBar = KStandardAction::showMenubar(nullptr, nullptr, actionCollection());
        auto hamburger = KStandardAction::hamburgerMenu(nullptr, nullptr, actionCollection());
        hamburger->setShowMenuBarAction(showMenuBar);
        hamburger->setMenuBar(menuBar());
        new MainToolBarActions(actionCollection(), this);
        createGUI(QStringLiteral(KMMAINWIN_RC_PATH));
        setStateConfigGroup(stateGroupName);
        setAutoSaveSettings(stateConfigGroup(), true);
    }

    /** Rebuilds the GUI the way KMMainWin::slotUpdateGui() does. */
    void rebuildGui()
    {
        createGUI(QStringLiteral(KMMAINWIN_RC_PATH));
        applyMainWindowSettings(stateConfigGroup());
    }

    [[nodiscard]] KToolBar *bar() const
    {
        return Sidebar::sidebar(this);
    }

    /** Returns the registered actions on the sidebar, without spacers. */
    [[nodiscard]] QList<QAction *> sidebarActions() const
    {
        QList<QAction *> actions;
        for (QAction *action : bar()->actions()) {
            if (!action->objectName().isEmpty() && actionCollection()->action(action->objectName()) == action) {
                actions << action;
            }
        }
        return actions;
    }
};

KConfigGroup savedToolBarGroup(const SidebarWindow &window)
{
    return window.stateConfigGroup().group(toolBarGroupName);
}
} // namespace

class SidebarPresentationTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        // The offscreen platform sets no icon theme; Breeze is the Plasma
        // default and the theme the symbolic icon names come from.
        QIcon::setThemeName(u"breeze"_s);
    }

    void init()
    {
        SidebarWindow window;
        KConfigGroup state = window.stateConfigGroup();
        state.deleteGroup();
        state.syncNow();
    }

    void offeredSizesIncludeTheDefaultInOrder()
    {
        const QList<int> sizes = Sidebar::iconSizes();
        QVERIFY(sizes.contains(Sidebar::defaultIconSize));
        QVERIFY(sizes.size() > 2);
        QVERIFY(std::is_sorted(sizes.cbegin(), sizes.cend()));
    }

    void sidebarStartsWithTheRcDefaults()
    {
        SidebarWindow window;
        KToolBar *bar = window.bar();
        QVERIFY(bar);
        QCOMPARE(Sidebar::iconSize(bar), Sidebar::defaultIconSize);
        QCOMPARE(Sidebar::showsLabels(bar), Sidebar::defaultShowLabels);
        QCOMPARE(bar->toolButtonStyle(), Qt::ToolButtonIconOnly);
    }

    void everySidebarActionResolvesASymbolicIcon()
    {
        SidebarWindow window;
        const QList<QAction *> actions = window.sidebarActions();
        QVERIFY(actions.contains(window.actionCollection()->action(u"hamburger_menu"_s)));
        for (QAction *action : actions) {
            const QString name = action->objectName();
            QVERIFY2(!action->icon().isNull(), qPrintable(name + u": icon does not resolve in Breeze"_s));
            QVERIFY2(action->icon().name().endsWith(u"-symbolic"_s), qPrintable(name + u": "_s + action->icon().name()));
        }
    }

    void buttonsKeepAccessibleNamesAndToolTipsWithoutLabels()
    {
        SidebarWindow window;
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        KToolBar *bar = window.bar();
        QCOMPARE(bar->toolButtonStyle(), Qt::ToolButtonIconOnly);
        for (QAction *action : window.sidebarActions()) {
            auto button = qobject_cast<QToolButton *>(bar->widgetForAction(action));
            QVERIFY2(button, qPrintable(action->objectName()));
            QAccessibleInterface *accessible = QAccessible::queryAccessibleInterface(button);
            QVERIFY(accessible);
            QVERIFY2(!accessible->text(QAccessible::Name).isEmpty(), qPrintable(action->objectName()));
            QVERIFY2(!button->toolTip().isEmpty(), qPrintable(action->objectName()));
        }
    }

    void applySetsSizeAndLabelsAndSavesThem()
    {
        SidebarWindow window;
        QVERIFY(Sidebar::apply(&window, 48, true));
        KToolBar *bar = window.bar();
        QCOMPARE(Sidebar::iconSize(bar), 48);
        QVERIFY(Sidebar::showsLabels(bar));
        QCOMPARE(bar->toolButtonStyle(), Qt::ToolButtonTextBesideIcon);

        const KConfigGroup saved = savedToolBarGroup(window);
        QCOMPARE(saved.readEntry("IconSize", 0), 48);
        QCOMPARE(saved.readEntry("ToolButtonStyle", QString()), u"TextBesideIcon"_s);
    }

    void choicesSurviveAnXmlGuiRebuild()
    {
        SidebarWindow window;
        QVERIFY(Sidebar::apply(&window, 22, true));
        window.rebuildGui();
        KToolBar *bar = window.bar();
        QCOMPARE(Sidebar::iconSize(bar), 22);
        QVERIFY(Sidebar::showsLabels(bar));
    }

    void choicesSurviveARestart()
    {
        {
            SidebarWindow window;
            QVERIFY(Sidebar::apply(&window, 48, true));
        }
        SidebarWindow restarted;
        KToolBar *bar = restarted.bar();
        QCOMPARE(Sidebar::iconSize(bar), 48);
        QVERIFY(Sidebar::showsLabels(bar));
    }

    void restoringTheDefaultsRemovesTheSavedOverrides()
    {
        SidebarWindow window;
        QVERIFY(Sidebar::apply(&window, 48, true));
        QVERIFY(Sidebar::apply(&window, Sidebar::defaultIconSize, Sidebar::defaultShowLabels));
        KToolBar *bar = window.bar();
        QCOMPARE(Sidebar::iconSize(bar), Sidebar::defaultIconSize);
        QVERIFY(!Sidebar::showsLabels(bar));
        const KConfigGroup saved = savedToolBarGroup(window);
        QVERIFY(!saved.hasKey("IconSize"));
        QVERIFY(!saved.hasKey("ToolButtonStyle"));
    }

    void placementSizeAndLabelsStayIndependent()
    {
        {
            SidebarWindow window;
            window.addToolBar(Qt::TopToolBarArea, window.bar());
            QVERIFY(Sidebar::apply(&window, 22, true));
            QCOMPARE(window.toolBarArea(window.bar()), Qt::TopToolBarArea);

            window.addToolBar(Qt::RightToolBarArea, window.bar());
            QCOMPARE(Sidebar::iconSize(window.bar()), 22);
            QVERIFY(Sidebar::showsLabels(window.bar()));
            KConfigGroup state = window.stateConfigGroup();
            window.saveMainWindowSettings(state);
            state.syncNow();
        }
        SidebarWindow restarted;
        QCOMPARE(restarted.toolBarArea(restarted.bar()), Qt::RightToolBarArea);
        QCOMPARE(Sidebar::iconSize(restarted.bar()), 22);
        QVERIFY(Sidebar::showsLabels(restarted.bar()));
    }

    void applyKeepsAContextMenuTextStyle()
    {
        SidebarWindow window;
        KToolBar *bar = window.bar();
        bar->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
        QVERIFY(Sidebar::apply(&window, 48, true));
        QCOMPARE(bar->toolButtonStyle(), Qt::ToolButtonTextUnderIcon);
        QVERIFY(Sidebar::apply(&window, 48, false));
        QCOMPARE(bar->toolButtonStyle(), Qt::ToolButtonIconOnly);
    }

    void windowWithoutASidebarIsLeftAlone()
    {
        KXmlGuiWindow window;
        QVERIFY(!Sidebar::sidebar(&window));
        QVERIFY(!Sidebar::apply(&window, 48, true));
        QVERIFY(window.findChildren<KToolBar *>().isEmpty());
    }

    void namedToolBarActionShowsAndHidesItsToolBar()
    {
        // The composer and message windows show their toolbars from the View menu (#408).
        KXmlGuiWindow window;
        KToolBar *bar = window.toolBar(u"directionToolBar"_s);
        QAction *action = Sidebar::createToolBarVisibilityAction(&window, u"directionToolBar"_s, u"Show Text Direction Toolbar"_s);
        QVERIFY(action->isCheckable());
        QCOMPARE(action->text(), u"Show Text Direction Toolbar"_s);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        bar->hide();
        Sidebar::syncToolBarVisibilityAction(&window, u"directionToolBar"_s, action);
        QVERIFY(!action->isChecked());
        action->trigger();
        QVERIFY(!bar->isHidden());
        bar->hide();
        QVERIFY(!action->isChecked());
        bar->show();
        QVERIFY(action->isChecked());

        // Another toolbar's action is left alone.
        QAction *missing = Sidebar::createToolBarVisibilityAction(&window, u"missingToolBar"_s, u"Show Missing Toolbar"_s);
        Sidebar::syncToolBarVisibilityAction(&window, u"missingToolBar"_s, missing);
        missing->trigger();
        QVERIFY(!bar->isHidden());
        QCOMPARE(window.findChildren<KToolBar *>().size(), 1);
    }

    void settingsWidgetShowsValuesWithoutReportingAChange()
    {
        SidebarSettingsWidget widget;
        QSignalSpy changed(&widget, &SidebarSettingsWidget::changed);
        widget.setValues(48, true);
        QCOMPARE(widget.iconSize(), 48);
        QVERIFY(widget.showLabels());
        QCOMPARE(changed.count(), 0);

        // A size chosen from the context menu is kept, not replaced.
        widget.setValues(96, false);
        QCOMPARE(widget.iconSize(), 96);
        QVERIFY(!widget.showLabels());
        QCOMPARE(changed.count(), 0);
    }

    void settingsWidgetReportsUserChanges()
    {
        SidebarSettingsWidget widget;
        widget.setValues(32, false);
        QSignalSpy changed(&widget, &SidebarSettingsWidget::changed);

        auto sizes = widget.findChild<QComboBox *>();
        QVERIFY(sizes);
        const int index = sizes->findData(22);
        QVERIFY(index >= 0);
        sizes->setCurrentIndex(index);
        QCOMPARE(widget.iconSize(), 22);
        QCOMPARE(changed.count(), 1);

        auto labels = widget.findChild<QCheckBox *>();
        QVERIFY(labels);
        labels->click();
        QVERIFY(widget.showLabels());
        QCOMPARE(changed.count(), 2);
    }

    void settingsWidgetRestoresTheDefaults()
    {
        SidebarSettingsWidget widget;
        auto restore = widget.findChild<QPushButton *>();
        QVERIFY(restore);
        widget.setValues(Sidebar::defaultIconSize, Sidebar::defaultShowLabels);
        QVERIFY(!restore->isEnabled());

        widget.setValues(48, true);
        QVERIFY(restore->isEnabled());
        QSignalSpy changed(&widget, &SidebarSettingsWidget::changed);
        restore->click();
        QCOMPARE(widget.iconSize(), Sidebar::defaultIconSize);
        QCOMPARE(widget.showLabels(), Sidebar::defaultShowLabels);
        QVERIFY(!restore->isEnabled());
        QCOMPARE(changed.count(), 1);

        widget.restoreDefaults();
        QCOMPARE(changed.count(), 1);
    }

    void settingsWidgetExplainsAMissingSidebar()
    {
        SidebarSettingsWidget widget;
        widget.setSidebarAvailable(false);
        QVERIFY(!widget.findChild<QComboBox *>()->isEnabled());
        QVERIFY(!widget.findChild<QCheckBox *>()->isEnabled());
        QVERIFY(!widget.findChild<QPushButton *>()->isEnabled());
        auto explanation = widget.findChild<QLabel *>(u"sidebarUnavailable"_s);
        QVERIFY(explanation);
        QVERIFY(!explanation->isHidden());

        widget.setSidebarAvailable(true);
        QVERIFY(widget.findChild<QComboBox *>()->isEnabled());
        QVERIFY(explanation->isHidden());
    }
};

QTEST_MAIN(SidebarPresentationTest)
#include "sidebarpresentationtest.moc"
