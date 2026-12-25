/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../widgets/maintoolbaractions.h"

#include <KActionCollection>
#include <KActionMenu>
#include <KHamburgerMenu>
#include <KStandardAction>
#include <KToolBar>
#include <KXmlGuiWindow>
#include <QApplication>
#include <QFile>
#include <QIcon>
#include <QMenu>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTest>
#include <QToolButton>
#include <QXmlStreamReader>

using namespace Qt::Literals::StringLiterals;
using KMail::MainToolBarActions;
using Feature = KMail::MainToolBarActions::Feature;

namespace
{
const QStringList expectedToolBarOrder = {
    u"hamburger_menu"_s,
    u"opus_feature_mail"_s,
    u"opus_feature_calendar"_s,
    u"opus_feature_contacts"_s,
    u"opus_feature_news"_s,
    u"opus_feature_tasks"_s,
    u"opus_feature_notes"_s,
    u"opus_sync"_s,
    u"opus_application_menu"_s,
};

// Buttons the inherited KMail toolbar showed. They must stay registered so
// Configure Toolbars can offer them, but are no longer on the default toolbar.
const QStringList inheritedToolBarActions = {
    u"new_message"_s,
    u"file_print"_s,
    u"check_mail_in"_s,
    u"message_reply_menu"_s,
    u"message_forward"_s,
    u"akonadi_move_to_trash"_s,
    u"create_todo"_s,
};

QAction *addCommand(KActionCollection *collection, const char *name, const QString &text = QString())
{
    auto action = new QAction(text.isEmpty() ? QString::fromLatin1(name) : text, collection);
    collection->addAction(QLatin1StringView(name), action);
    return action;
}

/** Registers the wrapped commands that KMMainWidget normally provides. */
void addWrappedCommands(KActionCollection *collection)
{
    addCommand(collection, MainToolBarActions::checkMailActionName, u"Check Mail"_s);
    addCommand(collection, MainToolBarActions::networkActionName, u"Work Offline"_s);
    addCommand(collection, MainToolBarActions::folderHistoryActionName, u"Previous Selected Folder"_s);
    addCommand(collection, MainToolBarActions::filterLogActionName, u"Filter Log Viewer"_s);
}

/** Reads the mainToolBar element of kmmainwin.rc in document order. */
QStringList rcToolBarEntries(int *version)
{
    QFile file(QStringLiteral(KMMAINWIN_RC_PATH));
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    QXmlStreamReader xml(&file);
    QStringList entries;
    bool inToolBar = false;
    while (!xml.atEnd()) {
        xml.readNext();
        if (xml.isStartElement()) {
            if (xml.name() == "gui"_L1) {
                *version = xml.attributes().value("version"_L1).toInt();
            } else if (xml.name() == "ToolBar"_L1 && xml.attributes().value("name"_L1) == "mainToolBar"_L1) {
                inToolBar = true;
            } else if (inToolBar && xml.name() == "Action"_L1) {
                entries << xml.attributes().value("name"_L1).toString();
            } else if (inToolBar && xml.name() == "ActionList"_L1) {
                entries << u"list:"_s + xml.attributes().value("name"_L1).toString();
            } else if (inToolBar && xml.name() == "Spacer"_L1) {
                entries << u"spacer"_s;
            } else if (inToolBar && xml.name() == "Separator"_L1) {
                entries << u"separator"_s;
            }
        } else if (xml.isEndElement() && xml.name() == "ToolBar"_L1) {
            inToolBar = false;
        }
    }
    return entries;
}

/** A minimal main window that builds kmmainwin.rc like KMMainWin does. */
class ToolBarWindow : public KXmlGuiWindow
{
public:
    ToolBarWindow()
    {
        for (const QString &name : inheritedToolBarActions) {
            addCommand(actionCollection(), name.toLatin1().constData());
        }
        addWrappedCommands(actionCollection());
        auto showMenuBar = KStandardAction::showMenubar(nullptr, nullptr, actionCollection());
        auto hamburger = KStandardAction::hamburgerMenu(nullptr, nullptr, actionCollection());
        hamburger->setShowMenuBarAction(showMenuBar);
        hamburger->setMenuBar(menuBar());
        actions = new MainToolBarActions(actionCollection(), this);
        createGUI(QStringLiteral(KMMAINWIN_RC_PATH));
        addToolBar(Qt::LeftToolBarArea, toolBar(u"mainToolBar"_s));
    }

    MainToolBarActions *actions = nullptr;
};
} // namespace

class MainToolBarActionsTest : public QObject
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

    void registersStableActionNames()
    {
        KActionCollection collection(this);
        addWrappedCommands(&collection);
        MainToolBarActions actions(&collection);
        for (const char *name : {MainToolBarActions::mailActionName,
                                 MainToolBarActions::calendarActionName,
                                 MainToolBarActions::contactsActionName,
                                 MainToolBarActions::newsActionName,
                                 MainToolBarActions::tasksActionName,
                                 MainToolBarActions::notesActionName,
                                 MainToolBarActions::syncActionName,
                                 MainToolBarActions::applicationMenuActionName,
                                 MainToolBarActions::networkMenuActionName,
                                 MainToolBarActions::activitiesActionName,
                                 MainToolBarActions::historyActionName,
                                 MainToolBarActions::logsActionName}) {
            QVERIFY2(collection.action(QLatin1StringView(name)), name);
            QVERIFY2(!collection.action(QLatin1StringView(name))->text().isEmpty(), name);
        }
    }

    void mailIsActiveAndOtherFeaturesExplainUnavailability()
    {
        KActionCollection collection(this);
        addWrappedCommands(&collection);
        MainToolBarActions actions(&collection);

        QCOMPARE(actions.activeFeature(), Feature::Mail);
        QAction *mail = actions.featureAction(Feature::Mail);
        QVERIFY(mail->isEnabled());
        QVERIFY(mail->isChecked());
        QVERIFY(mail->toolTip().contains(u"current"_s));

        for (const Feature feature : {Feature::Calendar, Feature::Contacts, Feature::News, Feature::Tasks, Feature::Notes}) {
            QAction *action = actions.featureAction(feature);
            QVERIFY(!action->isEnabled());
            QVERIFY(!action->isChecked());
            QVERIFY(action->toolTip().contains(u"not available yet"_s));
            QVERIFY(action->toolTip().contains(action->text()));
        }
    }

    void availableFeatureCanBeActivatedAndFallsBackToMail()
    {
        KActionCollection collection(this);
        addWrappedCommands(&collection);
        MainToolBarActions actions(&collection);
        QSignalSpy requested(&actions, &MainToolBarActions::featureRequested);

        actions.setFeatureAvailable(Feature::Calendar, true);
        QAction *calendar = actions.featureAction(Feature::Calendar);
        QVERIFY(calendar->isEnabled());
        calendar->trigger();
        QCOMPARE(actions.activeFeature(), Feature::Calendar);
        QVERIFY(calendar->isChecked());
        QVERIFY(!actions.featureAction(Feature::Mail)->isChecked());
        QCOMPARE(requested.count(), 1);
        QCOMPARE(requested.at(0).at(0).value<Feature>(), Feature::Calendar);
        QVERIFY(!actions.syncAction()->isEnabled());
        QVERIFY(actions.syncAction()->toolTip().contains(u"Calendar"_s));

        actions.setFeatureAvailable(Feature::Calendar, false);
        QCOMPARE(actions.activeFeature(), Feature::Mail);
        QVERIFY(actions.featureAction(Feature::Mail)->isChecked());
        QVERIFY(!calendar->isEnabled());
        QVERIFY(actions.syncAction()->isEnabled());

        actions.setFeatureAvailable(Feature::Mail, false);
        QVERIFY(actions.isFeatureAvailable(Feature::Mail));
    }

    void syncChecksMailThroughTheExistingCommand()
    {
        KActionCollection collection(this);
        addWrappedCommands(&collection);
        MainToolBarActions actions(&collection);
        QAction *checkMail = collection.action(QLatin1StringView(MainToolBarActions::checkMailActionName));
        QSignalSpy checked(checkMail, &QAction::triggered);

        QVERIFY(actions.syncAction()->isEnabled());
        QVERIFY(actions.syncAction()->toolTip().contains(u"Mail"_s));
        actions.syncAction()->trigger();
        QCOMPARE(checked.count(), 1);

        checkMail->setEnabled(false);
        QVERIFY(!actions.syncAction()->isEnabled());
        actions.syncAction()->trigger();
        QCOMPARE(checked.count(), 1);
        checkMail->setEnabled(true);
        QVERIFY(actions.syncAction()->isEnabled());
    }

    void syncIsDisabledWithoutAMailCommand()
    {
        KActionCollection collection(this);
        MainToolBarActions actions(&collection);
        QVERIFY(!actions.syncAction()->isEnabled());
        QVERIFY(!actions.syncAction()->toolTip().isEmpty());
    }

    void applicationMenuListsAccountsNetworkActivitiesHistoryAndLogs()
    {
        KActionCollection collection(this);
        addWrappedCommands(&collection);
        MainToolBarActions actions(&collection);
        const QList<QAction *> entries = actions.applicationMenu()->menu()->actions();
        QCOMPARE(entries.size(), 5);
        QCOMPARE(entries.at(0), actions.accountsAction());
        QCOMPARE(entries.at(1), actions.networkAction());
        QCOMPARE(entries.at(2), actions.activitiesAction());
        QCOMPARE(entries.at(3), actions.historyAction());
        QCOMPARE(entries.at(4), actions.logsAction());
        QCOMPARE(actions.applicationMenu()->popupMode(), QToolButton::InstantPopup);
    }

    void accountsRequestsTheAccountsWindow()
    {
        KActionCollection collection(this);
        MainToolBarActions actions(&collection);
        QCOMPARE(collection.action(QLatin1StringView(MainToolBarActions::accountsActionName)), actions.accountsAction());
        QVERIFY(actions.accountsAction()->isEnabled());
        QSignalSpy requested(&actions, &MainToolBarActions::accountsRequested);
        actions.accountsAction()->trigger();
        QCOMPARE(requested.count(), 1);
    }

    void networkFollowsAndTriggersTheWorkOfflineCommand()
    {
        KActionCollection collection(this);
        addWrappedCommands(&collection);
        MainToolBarActions actions(&collection);
        QAction *workOffline = collection.action(QLatin1StringView(MainToolBarActions::networkActionName));
        QSignalSpy toggled(workOffline, &QAction::triggered);

        QCOMPARE(actions.networkAction()->text(), u"Work Offline"_s);
        actions.networkAction()->trigger();
        QCOMPARE(toggled.count(), 1);

        workOffline->setText(u"Work Online"_s);
        QCOMPARE(actions.networkAction()->text(), u"Work Online"_s);
        workOffline->setEnabled(false);
        QVERIFY(!actions.networkAction()->isEnabled());
    }

    void networkSurvivesTheMainWidgetRecreatingItsCommand()
    {
        KActionCollection collection(this);
        addWrappedCommands(&collection);
        MainToolBarActions actions(&collection);

        // KMMainWidget deletes and recreates the Akonadi action manager, and
        // with it the Work Offline action, when its layout is rebuilt.
        delete collection.action(QLatin1StringView(MainToolBarActions::networkActionName));
        QAction *replacement = addCommand(&collection, MainToolBarActions::networkActionName, u"Work Online"_s);
        actions.refreshWrappedActions();

        QSignalSpy toggled(replacement, &QAction::triggered);
        QCOMPARE(actions.networkAction()->text(), u"Work Online"_s);
        actions.networkAction()->trigger();
        QCOMPARE(toggled.count(), 1);
    }

    void networkExplainsWhenTheCommandIsMissing()
    {
        KActionCollection collection(this);
        MainToolBarActions actions(&collection);
        QVERIFY(!actions.networkAction()->isEnabled());
        QVERIFY(!actions.networkAction()->toolTip().isEmpty());
    }

    void activitiesReportsBackgroundWorkAsText()
    {
        KActionCollection collection(this);
        addWrappedCommands(&collection);
        MainToolBarActions actions(&collection);
        QSignalSpy requested(&actions, &MainToolBarActions::activitiesRequested);

        QVERIFY(actions.activitiesAction()->text().contains(u"idle"_s));
        actions.setActiveOperationCount(2);
        QVERIFY(actions.activitiesAction()->text().contains(u"2"_s));
        actions.setActiveOperationCount(-3);
        QVERIFY(actions.activitiesAction()->text().contains(u"idle"_s));
        // Failures show while nothing runs.
        actions.setFailedOperationCount(1);
        QVERIFY(actions.activitiesAction()->text().contains(u"1 failed"_s));
        actions.setActiveOperationCount(1);
        QVERIFY(actions.activitiesAction()->text().contains(u"running"_s));
        actions.setActiveOperationCount(0);
        actions.setFailedOperationCount(0);
        QVERIFY(actions.activitiesAction()->text().contains(u"idle"_s));

        actions.activitiesAction()->trigger();
        QCOMPARE(requested.count(), 1);
    }

    void historyOpensTheFolderSwitcher()
    {
        KActionCollection collection(this);
        addWrappedCommands(&collection);
        MainToolBarActions actions(&collection);
        QAction *previousFolder = collection.action(QLatin1StringView(MainToolBarActions::folderHistoryActionName));
        QSignalSpy opened(previousFolder, &QAction::triggered);

        actions.historyAction()->trigger();
        QCOMPARE(opened.count(), 1);
        previousFolder->setEnabled(false);
        QVERIFY(!actions.historyAction()->isEnabled());
    }

    void logsAppearOnlyWithDebugLogging()
    {
        KActionCollection collection(this);
        addWrappedCommands(&collection);
        MainToolBarActions actions(&collection);
        QAction *filterLog = collection.action(QLatin1StringView(MainToolBarActions::filterLogActionName));
        QSignalSpy opened(filterLog, &QAction::triggered);

        QVERIFY(!actions.logsAction()->isVisible());
        actions.setDebugLoggingEnabled(true);
        QVERIFY(actions.logsAction()->isVisible());
        actions.logsAction()->trigger();
        QCOMPARE(opened.count(), 1);
        actions.setDebugLoggingEnabled(false);
        QVERIFY(!actions.logsAction()->isVisible());

        KActionCollection empty(this);
        MainToolBarActions withoutLog(&empty);
        withoutLog.setDebugLoggingEnabled(true);
        QVERIFY(!withoutLog.logsAction()->isVisible());
    }

    void everyToolbarActionUsesASymbolicIcon()
    {
        KActionCollection collection(this);
        addWrappedCommands(&collection);
        MainToolBarActions actions(&collection);
        QList<QAction *> own = {actions.syncAction(),
                                actions.applicationMenu(),
                                actions.accountsAction(),
                                actions.networkAction(),
                                actions.activitiesAction(),
                                actions.historyAction(),
                                actions.logsAction()};
        for (const Feature feature : {Feature::Mail, Feature::Calendar, Feature::Contacts, Feature::News, Feature::Tasks, Feature::Notes}) {
            own << actions.featureAction(feature);
        }
        // The roadmap makes symbolic icons mandatory for the sidebar; a
        // full-color fallback is a defect.
        for (QAction *action : std::as_const(own)) {
            QVERIFY2(!action->icon().isNull(), qPrintable(action->objectName() + u": icon does not resolve in Breeze"_s));
            QVERIFY2(action->icon().name().endsWith(u"-symbolic"_s), qPrintable(action->objectName() + u": "_s + action->icon().name()));
        }
    }

    void rcFileDefinesTheContractOrder()
    {
        int version = 0;
        const QStringList entries = rcToolBarEntries(&version);
        QVERIFY2(!entries.isEmpty(), KMMAINWIN_RC_PATH);
        // Bumped from 567 when News was added, so a saved copy of an older toolbar
        // cannot hide the new button. Bumped from 568 when the default icon size
        // changed, so a saved copy cannot override it.
        QVERIFY(version >= 569);

        // 22 px icons with labels off, as the roadmap's sidebar defaults require.
        QFile file(QStringLiteral(KMMAINWIN_RC_PATH));
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QByteArray rc = file.readAll();
        QVERIFY(rc.contains(R"(name="mainToolBar" fullWidth="true" iconSize="22" iconText="icononly")"));

        QStringList actionsOnly;
        for (const QString &entry : entries) {
            if (!entry.startsWith(u"list:"_s) && entry != u"spacer"_s && entry != u"separator"_s) {
                actionsOnly << entry;
            }
        }
        QCOMPARE(actionsOnly, expectedToolBarOrder);

        // The spacer sits between the feature buttons and the utilities.
        const int spacer = entries.indexOf(u"spacer"_s);
        QVERIFY(spacer > entries.indexOf(u"opus_feature_notes"_s));
        QVERIFY(spacer < entries.indexOf(u"opus_sync"_s));

        // User-chosen filter, tag, and plugin buttons keep their place.
        for (const char *list : {"list:toolbar_filter_actions", "list:toolbar_messagetag_actions", "list:kmail_toolbar_actions"}) {
            QVERIFY2(entries.contains(QLatin1StringView(list)), list);
        }
        for (const QString &inherited : inheritedToolBarActions) {
            QVERIFY2(!entries.contains(inherited), qPrintable(inherited));
        }
    }

    void builtToolBarKeepsInheritedButtonsAvailable()
    {
        ToolBarWindow window;
        KToolBar *bar = window.toolBar(u"mainToolBar"_s);
        QVERIFY(bar);
        QCOMPARE(window.toolBarArea(bar), Qt::LeftToolBarArea);
        QCOMPARE(bar->orientation(), Qt::Vertical);
        QCOMPARE(bar->iconSize(), QSize(22, 22));
        QCOMPARE(bar->toolButtonStyle(), Qt::ToolButtonIconOnly);

        QStringList onToolBar;
        for (QAction *action : bar->actions()) {
            if (!action->objectName().isEmpty() && window.actionCollection()->action(action->objectName()) == action) {
                onToolBar << action->objectName();
            }
        }
        QCOMPARE(onToolBar, expectedToolBarOrder);

        // Still registered, so Configure Toolbars lists them as available.
        for (const QString &inherited : inheritedToolBarActions) {
            QVERIFY2(window.actionCollection()->action(inherited), qPrintable(inherited));
            QVERIFY2(!onToolBar.contains(inherited), qPrintable(inherited));
        }
    }

    void spacerPushesUtilitiesToTheEnd()
    {
        ToolBarWindow window;
        window.resize(500, 900);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        KToolBar *bar = window.toolBar(u"mainToolBar"_s);

        QWidget *notes = bar->widgetForAction(window.actionCollection()->action(QLatin1StringView(MainToolBarActions::notesActionName)));
        QWidget *sync = bar->widgetForAction(window.actionCollection()->action(QLatin1StringView(MainToolBarActions::syncActionName)));
        QWidget *menu = bar->widgetForAction(window.actionCollection()->action(QLatin1StringView(MainToolBarActions::applicationMenuActionName)));
        QVERIFY(notes && sync && menu);
        // The expanding spacer leaves a gap, anchoring Sync and the
        // Application menu at the bottom of a vertical toolbar.
        QVERIFY(sync->geometry().top() - notes->geometry().bottom() > notes->height());
        QVERIFY(menu->geometry().top() >= sync->geometry().bottom());
        QVERIFY(bar->height() - menu->geometry().bottom() < 2 * menu->height());
    }
};

QTEST_MAIN(MainToolBarActionsTest)
#include "maintoolbaractionstest.moc"
