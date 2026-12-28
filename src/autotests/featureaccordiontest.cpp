/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

// The other features' accordions (#556): Calendar's calendars as sections,
// their counts, Show in a header's menu, the on and off action, and the keys
// from an entry to its header and on to feature choice.

#include "../widgets/featureaccordion.h"
#include "../widgets/columnnavigator.h"
#include "../widgets/folderaccordion.h"
#include "../widgets/pinnedviews.h"

#include <Akonadi/Collection>
#include <Akonadi/EntityTreeModel>
#include <KConfig>
#include <KConfigGroup>
#include <QAction>
#include <QApplication>
#include <QContextMenuEvent>
#include <QHBoxLayout>
#include <QListView>
#include <QMenu>
#include <QSignalSpy>
#include <QStandardItemModel>
#include <QStandardPaths>
#include <QStringListModel>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>
#include <QToolButton>
#include <QTreeView>
#include <QVBoxLayout>

using namespace Qt::Literals::StringLiterals;
using KMail::ColumnNavigator;
using KMail::FolderAccordion;
using KMail::PinnedViews;
namespace FeatureAccordion = KMail::FeatureAccordion;

namespace
{
class CollectionItem final : public QStandardItem
{
public:
    CollectionItem(const QString &name, qint64 id, const QString &resource)
        : QStandardItem(name)
    {
        mCollection = Akonadi::Collection(id);
        mCollection.setResource(resource);
        mCollection.setParentCollection(Akonadi::Collection::root());
        mCollection.setContentMimeTypes({u"application/x-vnd.akonadi.calendar.event"_s});
    }

    QVariant data(int role) const override
    {
        if (role == Akonadi::EntityTreeModel::CollectionRole) {
            return QVariant::fromValue(mCollection);
        }
        if (role == Akonadi::EntityTreeModel::CollectionIdRole) {
            return mCollection.id();
        }
        return QStandardItem::data(role);
    }

private:
    Akonadi::Collection mCollection;
};

/** A calendar with its checkbox, as Calendar's list shows it. */
CollectionItem *calendar(const QString &name, qint64 id, const QString &resource, Qt::CheckState state = Qt::Checked)
{
    auto item = new CollectionItem(name, id, resource);
    item->setCheckable(true);
    item->setCheckState(state);
    return item;
}

/** A Nextcloud account holding three calendars, one hidden, and a local calendar of its own. */
void populate(QStandardItemModel &model)
{
    const QString dav = u"akonadi_davgroupware_resource_0"_s;
    auto account = new CollectionItem(u"Nextcloud"_s, 4, dav);
    account->appendRow(calendar(u"Personal"_s, 41, dav));
    account->appendRow(calendar(u"Work"_s, 42, dav, Qt::Unchecked));
    account->appendRow(calendar(u"Birthdays"_s, 43, dav));
    model.appendRow(account);
    model.appendRow(calendar(u"Local"_s, 3, u"akonadi_ical_resource_0"_s));
}

QModelIndex find(const QAbstractItemModel *model, const QString &name, const QModelIndex &parent = {})
{
    for (int row = 0; row < model->rowCount(parent); ++row) {
        const QModelIndex index = model->index(row, 0, parent);
        if (index.data().toString() == name) {
            return index;
        }
        if (const QModelIndex found = find(model, name, index); found.isValid()) {
            return found;
        }
    }
    return {};
}

QToolButton *header(QWidget *column, qint64 id)
{
    auto section = column->findChild<QWidget *>(u"folderAccordionSection_%1"_s.arg(id));
    return section ? section->findChild<QToolButton *>(u"folderAccordionToggle"_s) : nullptr;
}

void press(Qt::Key key)
{
    QTest::keyClick(QApplication::focusWidget(), key);
}
}

class FeatureAccordionTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QLocale::setDefault(QLocale::c());
    }

    void countsSayHowManyAndHowManyAreHidden()
    {
        QStandardItemModel model;
        populate(model);
        model.appendRow(new CollectionItem(u"Empty"_s, 5, u"akonadi_davgroupware_resource_1"_s));
        const QModelIndex account = find(&model, u"Nextcloud"_s);
        QCOMPARE(FeatureAccordion::countsText(account, FeatureAccordion::Kind::Calendars), u"(3 calendars, 1 hidden)"_s);
        QCOMPARE(FeatureAccordion::countsText(account, FeatureAccordion::Kind::TaskLists), u"(3 lists, 1 hidden)"_s);
        model.itemFromIndex(find(&model, u"Work"_s))->setCheckState(Qt::Checked);
        QCOMPARE(FeatureAccordion::countsText(account, FeatureAccordion::Kind::Calendars), u"(3 calendars)"_s);
        QCOMPARE(FeatureAccordion::countsText(account, FeatureAccordion::Kind::AddressBooks), u"(3 address books)"_s);
        QCOMPARE(FeatureAccordion::countsText(account, FeatureAccordion::Kind::NoteFolders), u"(3 folders)"_s);

        // A section that is itself a calendar says only whether it is hidden.
        const QModelIndex local = find(&model, u"Local"_s);
        QCOMPARE(FeatureAccordion::countsText(local, FeatureAccordion::Kind::Calendars), QString());
        model.itemFromIndex(local)->setCheckState(Qt::Unchecked);
        QCOMPARE(FeatureAccordion::countsText(local, FeatureAccordion::Kind::Calendars), u"(hidden)"_s);
        QCOMPARE(FeatureAccordion::countsText(find(&model, u"Empty"_s), FeatureAccordion::Kind::Calendars), QString());
        QCOMPARE(FeatureAccordion::countsText({}, FeatureAccordion::Kind::Calendars), QString());
    }

    void columnHoldsTheViewAndTheActionTurnsItOnAndOff()
    {
        QWidget window;
        auto view = new QTreeView(&window);
        view->setObjectName(u"calendarView"_s);
        QWidget *column = FeatureAccordion::column(view, &window);
        QCOMPARE(view->parentWidget(), column);
        QCOMPARE(column->objectName(), u"calendarViewColumn"_s);
        QVERIFY(qobject_cast<QVBoxLayout *>(column->layout()));
        QCOMPARE(column->layout()->indexOf(view), 0);

        QStandardItemModel model;
        populate(model);
        view->setModel(&model);
        QTemporaryDir directory;
        KConfig config(directory.filePath(u"settings"_s), KConfig::SimpleConfig);
        FolderAccordion accordion(view, KConfigGroup(&config, u"CalendarAccordion"_s));
        QAction *action = FeatureAccordion::toggleAction(&accordion, FeatureAccordion::Kind::Calendars, &window);
        QCOMPARE(action->text(), u"Accordion Calendar List"_s);
        QVERIFY(action->isCheckable());
        QCOMPARE(action->isChecked(), accordion.isEnabled());
        action->setChecked(false);
        QVERIFY(!accordion.isEnabled());
        QVERIFY(view->rootIsDecorated());
        accordion.setEnabled(true);
        QVERIFY(action->isChecked());
        QCOMPARE(KConfigGroup(&config, u"CalendarAccordion"_s).readEntry("Enabled", false), true);
    }

    void headerMenuShowsAndHidesASectionThatIsACalendar()
    {
        QStandardItemModel model;
        populate(model);
        QWidget window;
        auto view = new QTreeView(&window);
        QWidget *column = FeatureAccordion::column(view, &window);
        auto layout = new QHBoxLayout(&window);
        layout->addWidget(column);
        view->setModel(&model);
        QTemporaryDir directory;
        KConfig config(directory.filePath(u"settings"_s), KConfig::SimpleConfig);
        FolderAccordion accordion(view, KConfigGroup(&config, u"CalendarAccordion"_s));
        accordion.setMenuTexts(u"Open Calendar"_s, u"Calendar Actions…"_s);
        accordion.setCountsText([](const QModelIndex &section) {
            return FeatureAccordion::countsText(section, FeatureAccordion::Kind::Calendars);
        });
        accordion.refresh();
        window.resize(360, 600);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QTRY_VERIFY(header(column, 3));
        QTRY_VERIFY(header(column, 4)->accessibleName().contains(u"(3 calendars, 1 hidden)"_s));

        QStringList texts;
        bool showChecked = false;
        auto chooseShow = [&texts, &showChecked]() {
            auto menu = qobject_cast<QMenu *>(QApplication::activePopupWidget());
            QVERIFY(menu);
            for (QAction *action : menu->actions()) {
                if (!action->isSeparator()) {
                    texts.append(action->text());
                }
            }
            auto show = menu->findChild<QAction *>(u"showSection"_s);
            QVERIFY(show);
            showChecked = show->isChecked();
            show->trigger();
            menu->close();
        };
        // The Menu key on a header opens its menu, as the keyboard sends it.
        QToolButton *local = header(column, 3);
        QTimer::singleShot(0, this, chooseShow);
        QContextMenuEvent menuKey(QContextMenuEvent::Keyboard, local->rect().center(), local->mapToGlobal(local->rect().center()));
        QApplication::sendEvent(local, &menuKey);
        QVERIFY(texts.contains(u"Open Calendar"_s));
        QVERIFY(texts.contains(u"Show"_s));
        QVERIFY(texts.contains(u"Calendar Actions…"_s));
        QVERIFY(showChecked);
        QCOMPARE(model.itemFromIndex(find(&model, u"Local"_s))->checkState(), Qt::Unchecked);
        QTRY_VERIFY(header(column, 3)->accessibleName().contains(u"(hidden)"_s));

        // An account's header has nothing to show or hide of its own.
        QToolButton *account = header(column, 4);
        bool accountHasShow = true;
        QTimer::singleShot(0, this, [&accountHasShow]() {
            auto menu = qobject_cast<QMenu *>(QApplication::activePopupWidget());
            QVERIFY(menu);
            accountHasShow = menu->findChild<QAction *>(u"showSection"_s) != nullptr;
            menu->close();
        });
        QContextMenuEvent accountMenuKey(QContextMenuEvent::Keyboard, account->rect().center(), account->mapToGlobal(account->rect().center()));
        QApplication::sendEvent(account, &accountMenuKey);
        QVERIFY(!accountHasShow);
    }

    void keysGoFromAnEntryToItsHeaderAndOnToFeatureChoice()
    {
        QStandardItemModel model;
        populate(model);
        QWidget window;
        auto row = new QHBoxLayout(&window);
        auto view = new QTreeView(&window);
        QWidget *column = FeatureAccordion::column(view, &window);
        view->setModel(&model);
        QTemporaryDir directory;
        KConfig config(directory.filePath(u"settings"_s), KConfig::SimpleConfig);
        FolderAccordion accordion(view, KConfigGroup(&config, u"CalendarAccordion"_s));
        accordion.refresh();
        QStringListModel events({u"Standup"_s});
        auto eventList = new QListView(&window);
        eventList->setModel(&events);
        row->addWidget(column);
        row->addWidget(eventList, 1);

        ColumnNavigator navigator;
        navigator.setColumns({{column,
                               [view]() {
                                   view->setFocus();
                               }},
                              {eventList}});
        QSignalSpy featureChoice(&navigator, &ColumnNavigator::leftFirstColumn);
        window.resize(800, 500);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QTRY_VERIFY(header(column, 4));

        const QPersistentModelIndex personal = find(view->model(), u"Personal"_s);
        QVERIFY(personal.isValid());
        view->setFocus();
        view->setCurrentIndex(personal);
        QTRY_VERIFY(view->isVisible());

        // Right goes on to the events, and Left comes back.
        press(Qt::Key_Right);
        QCOMPARE(QApplication::focusWidget(), eventList);
        press(Qt::Key_Left);
        QCOMPARE(QApplication::focusWidget(), view);
        QCOMPARE(QPersistentModelIndex(view->currentIndex()), personal);

        // Left on the top entry goes to its header, and Left again to feature choice.
        press(Qt::Key_Left);
        QCOMPARE(QApplication::focusWidget(), header(column, 4));
        QCOMPARE(featureChoice.count(), 0);
        press(Qt::Key_Left);
        QCOMPARE(featureChoice.count(), 1);

        // Down from the header goes back into its calendars, and Enter closes it.
        QToolButton *nextcloud = header(column, 4);
        nextcloud->setFocus();
        QVERIFY(nextcloud->isChecked());
        press(Qt::Key_Return);
        QVERIFY(!nextcloud->isChecked());
        press(Qt::Key_Return);
        QVERIFY(nextcloud->isChecked());
    }

    void pinnedViewsContinueIntoTheAccordion()
    {
        QStandardItemModel model;
        populate(model);
        QWidget window;
        auto row = new QHBoxLayout(&window);
        auto view = new QTreeView(&window);
        QWidget *column = FeatureAccordion::column(view, &window);
        view->setModel(&model);
        QTemporaryDir directory;
        KConfig config(directory.filePath(u"settings"_s), KConfig::SimpleConfig);
        FolderAccordion accordion(view, KConfigGroup(&config, u"TaskListAccordion"_s));
        accordion.refresh();
        auto pinned = new PinnedViews(column);
        static_cast<QBoxLayout *>(column->layout())->insertWidget(0, pinned);
        pinned->addView(0, {}, u"All Tasks"_s);
        pinned->addView(1, {}, u"Today"_s, u"Open tasks due today or earlier"_s);
        pinned->setCount(1, 3);
        QCOMPARE(pinned->viewCount(1), 3);
        QCOMPARE(pinned->viewCount(0), -1);
        QCOMPARE(pinned->item(1)->data(Qt::AccessibleTextRole).toString(), u"Today 3"_s);
        QCOMPARE(pinned->item(1)->toolTip(), u"Open tasks due today or earlier"_s);
        QSignalSpy chosen(pinned, &PinnedViews::chosen);
        pinned->choose(1);
        QCOMPARE(pinned->chosenView(), 1);
        QCOMPARE(chosen.count(), 0);
        pinned->continueInto(&accordion, view);
        row->addWidget(column);
        window.resize(360, 600);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QTRY_VERIFY(header(column, 4));

        pinned->setFocus();
        press(Qt::Key_Up);
        QCOMPARE(chosen.count(), 1);
        QCOMPARE(chosen.constLast().at(0).toInt(), 0);
        press(Qt::Key_Down);
        QCOMPARE(pinned->chosenView(), 1);
        // Down past the last view goes on to the first header, and Up comes back.
        press(Qt::Key_Down);
        auto first = qobject_cast<QToolButton *>(QApplication::focusWidget());
        QVERIFY(first);
        QCOMPARE(first->objectName(), u"folderAccordionToggle"_s);
        press(Qt::Key_Up);
        QCOMPARE(QApplication::focusWidget(), pinned);
        QCOMPARE(pinned->chosenView(), 1);

        // Coming back from below without a chosen view chooses nothing.
        press(Qt::Key_Down);
        QVERIFY(qobject_cast<QToolButton *>(QApplication::focusWidget()));
        pinned->choose(-1);
        chosen.clear();
        press(Qt::Key_Up);
        QCOMPARE(QApplication::focusWidget(), pinned);
        QCOMPARE(pinned->currentRow(), 1);
        QCOMPARE(chosen.count(), 0);
        QCOMPARE(pinned->chosenView(), 1);
        pinned->choose(-1);
        // Tabbing in chooses nothing either; moving does.
        view->setFocus();
        pinned->setFocus(Qt::TabFocusReason);
        QCOMPARE(chosen.count(), 0);
        press(Qt::Key_Down);
        QCOMPARE(chosen.count(), 1);
        QCOMPARE(chosen.constLast().at(0).toInt(), 1);

        // With the accordion off, Down goes into the plain tree.
        accordion.setEnabled(false);
        press(Qt::Key_Down);
        QCOMPARE(QApplication::focusWidget(), view);
    }
};

QTEST_MAIN(FeatureAccordionTest)
#include "featureaccordiontest.moc"
