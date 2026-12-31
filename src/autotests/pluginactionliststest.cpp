/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

// KMMainWin::slotUpdateGui() rebuilds the window from kmmainwin.rc with
// createGUI() after Configure Toolbars. KMMainWin itself needs the mail
// kernel and Akonadi, so this test builds the same rc file in a bare
// KXmlGuiWindow and checks what the rebuild relies on: each plugin action list
// that KMailPluginInterface plugs under the "kmail" prefix has a place in a
// menu, the rebuild drops what was plugged there, and plugging the list again,
// as KMMainWidget::initializePluginActions() does, brings it back.

#include <PimCommonAkonadi/PluginInterface>

#include <KXmlGuiWindow>

#include <QAction>
#include <QMenu>
#include <QStandardPaths>
#include <QTest>

#include <algorithm>

using namespace Qt::Literals::StringLiterals;

namespace
{
bool isInAMenu(const QAction *action)
{
    const QList<QObject *> objects = action->associatedObjects();
    return std::ranges::any_of(objects, [](const QObject *object) {
        return qobject_cast<const QMenu *>(object) != nullptr;
    });
}

void plug(KXmlGuiWindow &window, const QString &listName, QAction *action)
{
    // As PimCommon::PluginInterface::initializePluginActions() does.
    window.unplugActionList(listName);
    window.plugActionList(listName, {action});
}
} // namespace

class PluginActionListsTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
    }

    void pluginListSurvivesAGuiRebuild_data()
    {
        QTest::addColumn<int>("type");
        QTest::newRow("file") << int(PimCommon::ActionType::File);
        QTest::newRow("edit") << int(PimCommon::ActionType::Edit);
        QTest::newRow("folder") << int(PimCommon::ActionType::Folder);
        QTest::newRow("message") << int(PimCommon::ActionType::Message);
        QTest::newRow("tools") << int(PimCommon::ActionType::Tools);
    }

    void pluginListSurvivesAGuiRebuild()
    {
        QFETCH(int, type);
        const QString listName = u"kmail"_s + PimCommon::PluginInterface::actionXmlExtension(static_cast<PimCommon::ActionType::Type>(type));
        const QString rcFile = QStringLiteral(KMMAINWIN_RC_PATH);

        KXmlGuiWindow window;
        auto pluginAction = new QAction(u"Plugin"_s, &window);
        window.createGUI(rcFile);

        plug(window, listName, pluginAction);
        QVERIFY2(isInAMenu(pluginAction), qPrintable(listName + u" has no place in a menu of kmmainwin.rc"_s));

        // What KMMainWin::slotUpdateGui() does after Configure Toolbars.
        window.createGUI(rcFile);
        QVERIFY2(!isInAMenu(pluginAction), "The rebuild kept the plugin action, so plugging it again is no longer needed");

        plug(window, listName, pluginAction);
        QVERIFY(isInAMenu(pluginAction));
    }
};

QTEST_MAIN(PluginActionListsTest)

#include "pluginactionliststest.moc"
