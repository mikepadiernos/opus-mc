/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../widgets/featureworkspacestack.h"

#include <KActionCollection>
#include <QAction>
#include <QCoreApplication>
#include <QKeySequence>
#include <QLabel>
#include <QShortcutEvent>
#include <QSignalSpy>
#include <QTest>

using namespace Qt::Literals::StringLiterals;
using KMail::FeatureWorkspaceStack;
using Feature = KMail::MainToolBarActions::Feature;

namespace
{
QAction *addShortcutAction(KActionCollection *collection, const QString &name, const QKeySequence &key)
{
    auto action = new QAction(name, collection);
    collection->addAction(name, action);
    collection->setDefaultShortcut(action, key);
    return action;
}

/** Delivers a shortcut the way QShortcutMap does, through application event
 * filters. */
void pressShortcut(QAction *action)
{
    QShortcutEvent event(action->shortcut(), nullptr, false);
    QCoreApplication::sendEvent(action, &event);
}
} // namespace

class FeatureWorkspaceStackTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void firstWorkspaceIsCurrent()
    {
        FeatureWorkspaceStack stack;
        auto mail = new QLabel(u"mail"_s);
        stack.setWorkspace(Feature::Mail, mail);
        QCOMPARE(stack.currentWidget(), mail);
        QCOMPARE(stack.currentFeature(), Feature::Mail);
        QVERIFY(stack.hasWorkspace(Feature::Mail));
        QVERIFY(!stack.hasWorkspace(Feature::Contacts));
    }

    void featureWithoutWorkspaceKeepsTheCurrentOne()
    {
        FeatureWorkspaceStack stack;
        auto mail = new QLabel(u"mail"_s);
        stack.setWorkspace(Feature::Mail, mail);
        QCOMPARE(stack.showFeature(Feature::Calendar), nullptr);
        QCOMPARE(stack.currentWidget(), mail);
        QCOMPARE(stack.currentFeature(), Feature::Mail);
    }

    void factoryCreatesTheWorkspaceOnceOnFirstUse()
    {
        FeatureWorkspaceStack stack;
        auto mail = new QLabel(u"mail"_s);
        stack.setWorkspace(Feature::Mail, mail);
        int created = 0;
        stack.setWorkspaceFactory(Feature::Contacts, [&created](QWidget *parent) {
            ++created;
            return new QLabel(u"contacts"_s, parent);
        });
        QVERIFY(stack.hasWorkspace(Feature::Contacts));
        QCOMPARE(stack.workspace(Feature::Contacts), nullptr);
        QCOMPARE(created, 0);

        QWidget *contacts = stack.showFeature(Feature::Contacts);
        QVERIFY(contacts);
        QCOMPARE(stack.currentWidget(), contacts);
        QCOMPARE(stack.currentFeature(), Feature::Contacts);
        QCOMPARE(contacts->parent(), &stack);

        QCOMPARE(stack.showFeature(Feature::Mail), mail);
        QCOMPARE(stack.showFeature(Feature::Contacts), contacts);
        QCOMPARE(created, 1);
    }

    void mailShortcutsAreBlockedOnlyWhileMailIsHidden()
    {
        KActionCollection collection(this);
        QAction *deleteMessage = addShortcutAction(&collection, u"akonadi_move_to_trash"_s, QKeySequence(Qt::Key_Delete));
        QSignalSpy deleted(deleteMessage, &QAction::triggered);

        FeatureWorkspaceStack stack;
        stack.setWorkspace(Feature::Mail, new QLabel(u"mail"_s));
        stack.setWorkspaceFactory(Feature::Contacts, [](QWidget *parent) {
            return new QLabel(u"contacts"_s, parent);
        });
        stack.setMailActions(&collection, {});
        QVERIFY(!stack.mailShortcutsBlocked());

        pressShortcut(deleteMessage);
        QCOMPARE(deleted.count(), 1);

        stack.showFeature(Feature::Contacts);
        QVERIFY(stack.mailShortcutsBlocked());
        pressShortcut(deleteMessage);
        QCOMPARE(deleted.count(), 1);

        // A menu choice is explicit, so it still reaches the command.
        deleteMessage->trigger();
        QCOMPARE(deleted.count(), 2);

        stack.showFeature(Feature::Mail);
        QVERIFY(!stack.mailShortcutsBlocked());
        pressShortcut(deleteMessage);
        QCOMPARE(deleted.count(), 3);
    }

    void windowAndFeatureShortcutsStayAvailable()
    {
        KActionCollection collection(this);
        QAction *quit = addShortcutAction(&collection, u"file_quit"_s, QKeySequence(Qt::CTRL | Qt::Key_Q));
        QAction *mailButton = addShortcutAction(&collection, u"opus_feature_mail"_s, QKeySequence(Qt::CTRL | Qt::Key_1));
        QSignalSpy quitTriggered(quit, &QAction::triggered);
        QSignalSpy mailTriggered(mailButton, &QAction::triggered);

        FeatureWorkspaceStack stack;
        stack.setWorkspace(Feature::Mail, new QLabel(u"mail"_s));
        stack.setWorkspaceFactory(Feature::Contacts, [](QWidget *parent) {
            return new QLabel(u"contacts"_s, parent);
        });
        stack.setMailActions(&collection, {u"file_quit"_s});
        stack.showFeature(Feature::Contacts);
        QVERIFY(stack.mailShortcutsBlocked());

        pressShortcut(quit);
        pressShortcut(mailButton);
        QCOMPARE(quitTriggered.count(), 1);
        QCOMPARE(mailTriggered.count(), 1);
    }

    void actionsOutsideTheCollectionAreNotBlocked()
    {
        KActionCollection collection(this);
        QAction other(u"other"_s, this);
        other.setShortcut(QKeySequence(Qt::Key_F5));
        QSignalSpy triggered(&other, &QAction::triggered);

        FeatureWorkspaceStack stack;
        stack.setWorkspace(Feature::Mail, new QLabel(u"mail"_s));
        stack.setWorkspaceFactory(Feature::Contacts, [](QWidget *parent) {
            return new QLabel(u"contacts"_s, parent);
        });
        stack.setMailActions(&collection, {});
        stack.showFeature(Feature::Contacts);

        pressShortcut(&other);
        QCOMPARE(triggered.count(), 1);
    }
};

QTEST_MAIN(FeatureWorkspaceStackTest)
#include "featureworkspacestacktest.moc"
