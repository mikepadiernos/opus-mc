/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../calendar/calendarsources.h"
#include "../calendar/calendarsourcefiltermodel.h"

#include <Akonadi/Collection>
#include <Akonadi/EntityTreeModel>

#include <KCheckableProxyModel>
#include <KConfig>
#include <KConfigGroup>

#include <QAbstractItemModelTester>
#include <QItemSelectionModel>
#include <QStandardItemModel>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

using namespace Qt::Literals::StringLiterals;
using KMail::CalendarSourceFilterModel;
using KMail::CalendarSources;

namespace
{
const QString eventType = u"application/x-vnd.akonadi.calendar.event"_s;
const QString folderType = Akonadi::Collection::mimeType();
const QString google = u"akonadi_google_resource_0"_s;
const QString nextcloud = u"akonadi_davgroupware_resource_0"_s;
const QString local = u"akonadi_ical_resource_0"_s;

QStandardItem *collectionRow(Akonadi::Collection::Id id, const QString &name, const QString &resource, const QStringList &mimeTypes)
{
    Akonadi::Collection collection(id);
    collection.setName(name);
    collection.setResource(resource);
    collection.setContentMimeTypes(mimeTypes);
    collection.setRights(Akonadi::Collection::AllRights);
    auto item = new QStandardItem(name);
    item->setData(QVariant::fromValue(collection), Akonadi::EntityTreeModel::CollectionRole);
    // As EntityTreeModel gives every collection row.
    item->setData(folderType, Akonadi::EntityTreeModel::MimeTypeRole);
    return item;
}

/**
 * A collection tree that answers EntityTreeModel's column count role, as the
 * real model does; Akonadi's filter proxies take their column count from it.
 */
class CollectionTreeModel : public QStandardItemModel
{
public:
    using QStandardItemModel::QStandardItemModel;
    [[nodiscard]] QVariant data(const QModelIndex &index, int role) const override
    {
        if (role % Akonadi::EntityTreeModel::TerminalUserRole == Akonadi::EntityTreeModel::ColumnCountRole) {
            return 1;
        }
        return QStandardItemModel::data(index, role);
    }
};

/**
 * The collection tree as Akonadi's calendar builds it: Local Calendar is a
 * calendar itself, the other accounts hold their calendars as children.
 */
void fill(QStandardItemModel &model)
{
    model.clear();
    model.appendRow(collectionRow(1, u"Local Calendar"_s, local, {eventType}));
    auto googleAccount = collectionRow(10, u"me@gmail.com"_s, google, {folderType});
    googleAccount->appendRow(collectionRow(11, u"Personal"_s, google, {eventType}));
    googleAccount->appendRow(collectionRow(12, u"Holidays"_s, google, {eventType}));
    model.appendRow(googleAccount);
    auto nextcloudAccount = collectionRow(20, u"Nextcloud"_s, nextcloud, {folderType});
    nextcloudAccount->appendRow(collectionRow(21, u"Work"_s, nextcloud, {eventType}));
    model.appendRow(nextcloudAccount);
}

/** One profile of the app: the collection model, the check boxes, and the sources on them. */
struct Profile {
    explicit Profile(const QString &configFile)
        : config(configFile, KConfig::SimpleConfig)
    {
        fill(source);
        selection = std::make_unique<QItemSelectionModel>(&source);
        checkable.setSelectionModel(selection.get());
        checkable.setSourceModel(&source);
        sources = std::make_unique<CalendarSources>(&checkable, config.group(u"CalendarWorkspace"_s), u"Calendars"_s, eventType);
    }

    [[nodiscard]] QModelIndex sourceIndex(Akonadi::Collection::Id id, const QModelIndex &parent = {}) const
    {
        for (int row = 0; row < source.rowCount(parent); ++row) {
            const QModelIndex index = source.index(row, 0, parent);
            if (index.data(Akonadi::EntityTreeModel::CollectionRole).value<Akonadi::Collection>().id() == id) {
                return index;
            }
            if (const QModelIndex found = sourceIndex(id, index); found.isValid()) {
                return found;
            }
        }
        return {};
    }

    /** Whether the calendar's entries feed the views, as ETMCalendar decides it. */
    [[nodiscard]] bool checked(Akonadi::Collection::Id id) const
    {
        return selection->isSelected(sourceIndex(id));
    }

    [[nodiscard]] QModelIndex viewIndex(Akonadi::Collection::Id id, const QModelIndex &parent = {}) const
    {
        const QAbstractItemModel *model = sources->model();
        for (int row = 0; row < model->rowCount(parent); ++row) {
            const QModelIndex index = model->index(row, 0, parent);
            if (index.data(Akonadi::EntityTreeModel::CollectionRole).value<Akonadi::Collection>().id() == id) {
                return index;
            }
            if (const QModelIndex found = viewIndex(id, index); found.isValid()) {
                return found;
            }
        }
        return {};
    }

    /** A click on the check box in the list. */
    void click(Akonadi::Collection::Id id, Qt::CheckState state)
    {
        const QModelIndex index = viewIndex(id);
        QVERIFY(index.isValid());
        QVERIFY(sources->model()->setData(index, state, Qt::CheckStateRole));
    }

    KConfig config;
    CollectionTreeModel source;
    std::unique_ptr<QItemSelectionModel> selection;
    KCheckableProxyModel checkable;
    std::unique_ptr<CalendarSources> sources;
};
}

class CalendarSourcesTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
    }

    void init()
    {
        mDir = std::make_unique<QTemporaryDir>();
        QVERIFY(mDir->isValid());
        mConfigFile = mDir->filePath(u"opusmcrc"_s);
    }

    void everyCalendarStartsChecked()
    {
        Profile profile(mConfigFile);
        QAbstractItemModelTester tester(profile.sources->model(), QAbstractItemModelTester::FailureReportingMode::QtTest);
        for (const Akonadi::Collection::Id id : {1, 11, 12, 21}) {
            QVERIFY2(profile.checked(id), qPrintable(QString::number(id)));
        }
    }

    void nestedChoicesSurviveARestart()
    {
        {
            Profile profile(mConfigFile);
            profile.click(12, Qt::Unchecked);
            profile.click(21, Qt::Unchecked);
            QVERIFY(!profile.checked(12));
            QVERIFY(!profile.checked(21));
            QVERIFY(profile.checked(11));
            QVERIFY(profile.checked(1));
        }
        Profile reopened(mConfigFile);
        QVERIFY(reopened.checked(1));
        QVERIFY(reopened.checked(11));
        QVERIFY(!reopened.checked(12));
        QVERIFY(!reopened.checked(21));
        QCOMPARE(reopened.viewIndex(12).data(Qt::CheckStateRole).value<Qt::CheckState>(), Qt::Unchecked);
        QCOMPARE(reopened.viewIndex(11).data(Qt::CheckStateRole).value<Qt::CheckState>(), Qt::Checked);
    }

    void calendarsLeavingTheModelKeepTheirChoice()
    {
        {
            Profile profile(mConfigFile);
            profile.click(12, Qt::Unchecked);
            // Akonadi resyncs an account: its rows go and come back. The
            // selection model deselects rows before they go, which must not
            // count as the user unchecking them.
            profile.source.removeRow(1);
            profile.source.removeRow(1);
            fill(profile.source);
            QVERIFY(profile.checked(11));
            QVERIFY(profile.checked(21));
            QVERIFY(!profile.checked(12));
            // And as the app quits, everything goes.
            profile.source.clear();
        }
        Profile reopened(mConfigFile);
        QVERIFY(reopened.checked(1));
        QVERIFY(reopened.checked(11));
        QVERIFY(reopened.checked(21));
        QVERIFY(!reopened.checked(12));
    }

    void checkingAgainIsKept()
    {
        {
            Profile profile(mConfigFile);
            profile.click(11, Qt::Unchecked);
            profile.click(11, Qt::Checked);
        }
        Profile reopened(mConfigFile);
        QVERIFY(reopened.checked(11));
    }

    void legacyHiddenListIsDiscarded()
    {
        {
            KConfig config(mConfigFile, KConfig::SimpleConfig);
            // What the old code saved: calendars that merely left the model.
            config.group(u"CalendarWorkspace"_s).writeEntry("HiddenCalendars", QList<qint64>{11, 12, 21});
            config.sync();
        }
        {
            Profile profile(mConfigFile);
            for (const Akonadi::Collection::Id id : {1, 11, 12, 21}) {
                QVERIFY(profile.checked(id));
            }
            QVERIFY(!profile.config.group(u"CalendarWorkspace"_s).hasKey("HiddenCalendars"));
        }
    }

    void accountRowsHaveNoCheckBox()
    {
        Profile profile(mConfigFile);
        const QModelIndex account = profile.viewIndex(10);
        QVERIFY(account.isValid());
        QVERIFY(!account.flags().testFlag(Qt::ItemIsUserCheckable));
        QVERIFY(!account.data(Qt::CheckStateRole).isValid());
        // Local Calendar is a calendar itself, at the top.
        QVERIFY(profile.viewIndex(1).flags().testFlag(Qt::ItemIsUserCheckable));
    }

    void hidingACalendarKeepsItsCheckBoxForLater()
    {
        {
            Profile profile(mConfigFile);
            profile.click(12, Qt::Unchecked);
            profile.sources->setCalendarHidden(Akonadi::Collection(11), true);
            profile.sources->setCalendarHidden(Akonadi::Collection(12), true);
            QVERIFY(!profile.viewIndex(11).isValid());
            QVERIFY(!profile.viewIndex(12).isValid());
            // Hidden calendars leave the views.
            QVERIFY(!profile.checked(11));
            QVERIFY(!profile.sources->isShown(profile.sources->collection(11)));
            QCOMPARE(profile.sources->collection(11).displayName(), u"Personal"_s);
        }
        Profile reopened(mConfigFile);
        QVERIFY(!reopened.viewIndex(11).isValid());
        QVERIFY(!reopened.checked(11));
        QCOMPARE(reopened.sources->hiddenCalendars(), (QSet<Akonadi::Collection::Id>{11, 12}));
        reopened.sources->setCalendarHidden(Akonadi::Collection(11), false);
        reopened.sources->setCalendarHidden(Akonadi::Collection(12), false);
        // Shown again as they were: one checked, one unchecked.
        QVERIFY(reopened.viewIndex(11).isValid());
        QVERIFY(reopened.checked(11));
        QVERIFY(reopened.viewIndex(12).isValid());
        QVERIFY(!reopened.checked(12));
    }

    void hidingAnAccountHidesAllItsCalendars()
    {
        {
            Profile profile(mConfigFile);
            QAbstractItemModelTester tester(profile.sources->model(), QAbstractItemModelTester::FailureReportingMode::QtTest);
            profile.sources->setAccountHidden(google, true);
            QVERIFY(!profile.viewIndex(10).isValid());
            QVERIFY(!profile.viewIndex(11).isValid());
            QVERIFY(!profile.checked(11));
            QVERIFY(!profile.checked(12));
            QVERIFY(profile.checked(21));
            QVERIFY(profile.viewIndex(21).isValid());
        }
        Profile reopened(mConfigFile);
        QVERIFY(reopened.sources->isAccountHidden(google));
        QVERIFY(!reopened.viewIndex(10).isValid());
        QVERIFY(!reopened.checked(11));
        reopened.sources->setAccountHidden(google, false);
        QVERIFY(reopened.viewIndex(10).isValid());
        QVERIFY(reopened.checked(11));
        QVERIFY(reopened.checked(12));
    }

private:
    std::unique_ptr<QTemporaryDir> mDir;
    QString mConfigFile;
};

QTEST_MAIN(CalendarSourcesTest)
#include "calendarsourcestest.moc"
