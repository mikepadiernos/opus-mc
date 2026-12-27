/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../widgets/folderaccordion.h"
#include "../accounts/accountcolors.h"
#include "../widgets/folderaccordionheader_p.h"
#include "namedtesticon.h"

#include <Akonadi/Collection>
#include <Akonadi/CollectionStatistics>
#include <Akonadi/CollectionStatisticsDelegate>
#include <Akonadi/EntityTreeModel>
#include <Akonadi/EntityTreeView>
#include <Akonadi/SpecialCollectionAttribute>
#include <KAcceleratorManager>
#include <KConfig>
#include <KConfigGroup>
#include <QAccessible>
#include <QApplication>
#include <QDragEnterEvent>
#include <QHash>
#include <QHeaderView>
#include <QImage>
#include <QMimeData>
#include <QPalette>
#include <QPixmap>
#include <QScrollBar>
#include <QSignalSpy>
#include <QSortFilterProxyModel>
#include <QStandardItemModel>
#include <QTemporaryDir>
#include <QTest>
#include <QToolButton>
#include <QTreeView>
#include <QVBoxLayout>

namespace
{
class FolderTreePane final : public QWidget
{
public:
    FolderTreePane()
    {
        layout.setContentsMargins({});
        layout.setSpacing(0);
        layout.addWidget(&view);
    }

    QTreeView view{this};
    QVBoxLayout layout{this};
};

class EntityFolderTreePane final : public QWidget
{
public:
    EntityFolderTreePane()
    {
        layout.setContentsMargins({});
        layout.setSpacing(0);
        layout.addWidget(&view);
    }

    Akonadi::EntityTreeView view{this};
    QVBoxLayout layout{this};
};

class FetchRecordingModel final : public QStandardItemModel
{
public:
    void fetchMore(const QModelIndex &parent) override
    {
        fetched.append(parent.data(Akonadi::EntityTreeModel::CollectionIdRole).toLongLong());
    }

    QList<qint64> fetched;
};

class CollectionItem final : public QStandardItem
{
public:
    CollectionItem(const QString &name, const Akonadi::Collection &collection)
        : QStandardItem(name)
        , mCollection(collection)
    {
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

    void setCollection(const Akonadi::Collection &collection)
    {
        mCollection = collection;
        emitDataChanged();
    }

private:
    Akonadi::Collection mCollection;
};

CollectionItem *folder(const QString &name, qint64 id, const QString &resource, qint64 unread = 0, qint64 total = 0)
{
    Akonadi::Collection collection(id);
    collection.setResource(resource);
    collection.setParentCollection(Akonadi::Collection::root());
    collection.setContentMimeTypes({QStringLiteral("message/rfc822")});
    Akonadi::CollectionStatistics statistics;
    statistics.setUnreadCount(unread);
    statistics.setCount(total);
    collection.setStatistics(statistics);
    return new CollectionItem(name, collection);
}

void populate(QStandardItemModel &model)
{
    model.setColumnCount(4);
    auto accountB = folder(QStringLiteral("second@example.org"), 5, QStringLiteral("akonadi_imap_resource_2"));
    accountB->appendRow(folder(QStringLiteral("Inbox"), 51, QStringLiteral("akonadi_imap_resource_2"), 2, 17));
    model.appendRow(accountB);
    auto local = folder(QStringLiteral("Localized local name"), 3, QStringLiteral("akonadi_maildir_resource_0"));
    auto collection = local->data(Akonadi::EntityTreeModel::CollectionRole).value<Akonadi::Collection>();
    collection.addAttribute(new Akonadi::SpecialCollectionAttribute(QByteArrayLiteral("local-mail")));
    local->setCollection(collection);
    model.appendRow(local);
    model.appendRow(folder(QStringLiteral("Localized snoozed name"), 2, QStringLiteral("akonadi_snooze_agent")));
    auto unified = folder(QStringLiteral("Localized unified name"), 1, QStringLiteral("akonadi_unifiedmailbox_agent"));
    unified->appendRow(folder(QStringLiteral("Unified Inbox"), 11, QStringLiteral("akonadi_unifiedmailbox_agent")));
    model.appendRow(unified);
    auto accountA = folder(QStringLiteral("first@example.org"), 4, QStringLiteral("akonadi_imap_resource_1"));
    accountA->appendRow(folder(QStringLiteral("Inbox"), 41, QStringLiteral("akonadi_imap_resource_1"), 0, 27500));
    accountA->appendRow(folder(QStringLiteral("Drafts"), 42, QStringLiteral("akonadi_imap_resource_1"), 0, 38));
    model.appendRow(accountA);
}

QList<qint64> rootIds(const QTreeView &view)
{
    QList<qint64> ids;
    for (int row = 0; row < view.model()->rowCount(); ++row) {
        ids.append(view.model()->index(row, 0).data(Akonadi::EntityTreeModel::CollectionIdRole).toLongLong());
    }
    return ids;
}

QWidget *sectionWidget(QTreeView &view, int row)
{
    const auto id = view.model()->index(row, 0).data(Akonadi::EntityTreeModel::CollectionIdRole).toLongLong();
    return view.parentWidget()->findChild<QWidget *>(QStringLiteral("folderAccordionSection_%1").arg(id));
}

QToolButton *disclosure(QTreeView &view, int row)
{
    auto widget = sectionWidget(view, row);
    return widget ? widget->findChild<QToolButton *>(QStringLiteral("folderAccordionToggle")) : nullptr;
}
}

class FolderAccordionTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void initTestCase()
    {
        QLocale::setDefault(QLocale::c());
    }

    void pinnedOrderAndReversibleSelection()
    {
        QTemporaryDir directory;
        KConfig config(directory.filePath(QStringLiteral("settings")), KConfig::SimpleConfig);
        QStandardItemModel source;
        populate(source);
        FolderTreePane pane;
        auto &view = pane.view;
        view.setModel(&source);
        view.setColumnHidden(2, true);
        view.setUniformRowHeights(true);
        auto delegate = new Akonadi::CollectionStatisticsDelegate(&view);
        view.setItemDelegate(delegate);
        KMail::FolderAccordion accordion(&view, KConfigGroup(&config, QStringLiteral("FolderAccordion")));
        accordion.refresh();
        QVERIFY(accordion.isEnabled());
        QVERIFY(delegate->unreadCountShown());
        QCOMPARE(rootIds(view), (QList<qint64>{1, 2, 3, 5, 4}));
        auto model = view.model();
        auto selection = view.selectionModel();
        const QPersistentModelIndex inbox = model->index(0, 0, model->index(3, 0));
        view.setCurrentIndex(inbox);
        QSignalSpy currentChanged(selection, &QItemSelectionModel::currentChanged);

        accordion.setEnabled(false);
        QCOMPARE(rootIds(view), (QList<qint64>{5, 3, 2, 1, 4}));
        QCOMPARE(view.currentIndex(), QModelIndex(inbox));
        QCOMPARE(view.selectionModel()->selectedRows(), QModelIndexList{inbox});
        QCOMPARE(view.selectionModel(), selection);
        QCOMPARE(view.model(), model);
        QCOMPARE(view.itemDelegate(), delegate);
        QVERIFY(view.rootIsDecorated());
        QVERIFY(view.uniformRowHeights());
        QVERIFY(view.isColumnHidden(2));
        QVERIFY(!view.isColumnHidden(1));
        QVERIFY(!delegate->unreadCountShown());
        QVERIFY(!view.indexWidget(model->index(0, 0)));
        accordion.setEnabled(true);
        QCOMPARE(rootIds(view), (QList<qint64>{1, 2, 3, 5, 4}));
        QCOMPARE(view.currentIndex(), QModelIndex(inbox));
        QCOMPARE(view.selectionModel()->selectedRows(), QModelIndexList{inbox});
        QCOMPARE(view.selectionModel(), selection);
        QCOMPARE(currentChanged.count(), 0);
    }

    void literalHeaderTitles()
    {
        QTemporaryDir directory;
        KConfig config(directory.filePath(QStringLiteral("settings")), KConfig::SimpleConfig);
        QStandardItemModel source;
        populate(source);
        source.item(4)->setText(QStringLiteral("R&D@example.org"));
        FolderTreePane pane;
        auto &view = pane.view;
        view.setModel(&source);
        KMail::FolderAccordion accordion(&view, KConfigGroup(&config, QStringLiteral("FolderAccordion")));
        accordion.refresh();
        KAcceleratorManager::manage(&pane);
        QCOMPARE(disclosure(view, 0)->text(), QStringLiteral("Localized unified name"));
        QCOMPARE(disclosure(view, 4)->text(), QStringLiteral("R&D@example.org"));
        QVERIFY(disclosure(view, 4)->accessibleName().startsWith(QStringLiteral("R&D@example.org ")));
        QVERIFY(disclosure(view, 4)->shortcut().isEmpty());
    }

    void accountColorsFillOnlyAccountHeaders()
    {
        QTemporaryDir directory;
        KConfig config(directory.filePath(QStringLiteral("settings")), KConfig::SimpleConfig);
        KMail::AccountColors colors(KSharedConfig::openConfig(directory.filePath(QStringLiteral("colors")), KConfig::SimpleConfig));
        const QColor blue(0x3d, 0xae, 0xe9);
        colors.setColor(QStringLiteral("akonadi_imap_resource_1"), blue);
        QStandardItemModel source;
        populate(source);
        FolderTreePane pane;
        auto &view = pane.view;
        view.setModel(&source);
        KMail::FolderAccordion accordion(&view, KConfigGroup(&config, QStringLiteral("FolderAccordion")));
        accordion.setAccountColors(&colors);
        accordion.refresh();
        const auto toggle = [&view](qint64 id) {
            auto section = view.parentWidget()->findChild<QWidget *>(QStringLiteral("folderAccordionSection_%1").arg(id));
            return section ? section->findChild<QToolButton *>(QStringLiteral("folderAccordionToggle")) : nullptr;
        };
        const QColor themeBase = view.palette().color(QPalette::Base);
        QVERIFY(toggle(4) && toggle(5) && toggle(3));

        // The colored account fills its header, with black or white text that stays readable.
        QCOMPARE(toggle(4)->palette().color(QPalette::Base), blue);
        const QColor text = toggle(4)->palette().color(QPalette::Text);
        QCOMPARE(text, KMail::AccountColors::readableTextColor(blue));
        QCOMPARE(toggle(4)->palette().color(QPalette::PlaceholderText), text);
        QVERIFY(KMail::AccountColors::contrastRatio(blue, text) >= 4.5);
        QCOMPARE(toggle(5)->palette().color(QPalette::Base), themeBase);

        // Local Folders is not an account section, so it keeps the theme.
        colors.setColor(QStringLiteral("akonadi_maildir_resource_0"), QColor(Qt::red));
        QCOMPARE(toggle(3)->palette().color(QPalette::Base), themeBase);

        // A change applies at once; None follows the theme again.
        colors.setColor(QStringLiteral("akonadi_imap_resource_2"), QColor(Qt::black));
        QCOMPARE(toggle(5)->palette().color(QPalette::Base), QColor(Qt::black));
        QCOMPARE(toggle(5)->palette().color(QPalette::Text), QColor(Qt::white));
        colors.setColor(QStringLiteral("akonadi_imap_resource_1"), QColor());
        QCOMPARE(toggle(4)->palette().color(QPalette::Base), themeBase);

        // High contrast keeps the theme's colors and shows the color as a leading stripe.
        colors.setColor(QStringLiteral("akonadi_imap_resource_1"), blue);
        colors.setHighContrastOverride(true);
        QCOMPARE(toggle(4)->palette().color(QPalette::Base), themeBase);
        QCOMPARE(static_cast<KMail::FolderAccordionButton *>(toggle(4))->stripe, blue);
        QVERIFY(!static_cast<KMail::FolderAccordionButton *>(toggle(3))->stripe.isValid());
        colors.setHighContrastOverride(false);
        QCOMPARE(toggle(4)->palette().color(QPalette::Base), blue);
        QVERIFY(!static_cast<KMail::FolderAccordionButton *>(toggle(4))->stripe.isValid());
    }

    void accountNamesTitleAndRenameAccounts()
    {
        QTemporaryDir directory;
        KConfig config(directory.filePath(QStringLiteral("settings")), KConfig::SimpleConfig);
        QStandardItemModel source;
        populate(source);
        FolderTreePane pane;
        auto &view = pane.view;
        view.setModel(&source);
        KMail::FolderAccordion accordion(&view, KConfigGroup(&config, QStringLiteral("FolderAccordion")));
        const auto toggle = [&view](qint64 id) {
            return view.parentWidget()
                ->findChild<QWidget *>(QStringLiteral("folderAccordionSection_%1").arg(id))
                ->findChild<QToolButton *>(QStringLiteral("folderAccordionToggle"));
        };
        accordion.refresh();
        const QString folderName = toggle(5)->text();
        const QString localName = toggle(3)->text();

        QHash<QString, QString> names{{QStringLiteral("akonadi_imap_resource_1"), QStringLiteral("Work")},
                                      {QStringLiteral("akonadi_maildir_resource_0"), QStringLiteral("Other")}};
        QStringList renamed;
        accordion.setAccountNames(
            [&names](const QString &resource) {
                return names.value(resource);
            },
            [&renamed](const QString &resource) {
                renamed.append(resource);
            });
        QCOMPARE(toggle(4)->text(), QStringLiteral("Work"));
        // An account without a name yet keeps its folder's; Local Folders is not an account section.
        QCOMPARE(toggle(5)->text(), folderName);
        QCOMPARE(toggle(3)->text(), localName);

        QSignalSpy sections(&accordion, &KMail::FolderAccordion::sectionsChanged);
        names[QStringLiteral("akonadi_imap_resource_1")] = QStringLiteral("Home");
        accordion.refresh();
        QCOMPARE(toggle(4)->text(), QStringLiteral("Home"));
        QVERIFY(toggle(4)->accessibleName().startsWith(QStringLiteral("Home")));
        QCOMPARE(sections.size(), 1);

        QTest::keyClick(toggle(4), Qt::Key_F2);
        QTest::keyClick(toggle(3), Qt::Key_F2);
        QCOMPARE(renamed, QStringList{QStringLiteral("akonadi_imap_resource_1")});
    }

    void flatTopAlignedHeaders_data()
    {
        QTest::addColumn<bool>("rightToLeft");
        QTest::addColumn<int>("pointSize");
        QTest::newRow("left-to-right") << false << 10;
        QTest::newRow("right-to-left") << true << 10;
        QTest::newRow("large-text") << false << 24;
    }

    void flatTopAlignedHeaders()
    {
        QFETCH(bool, rightToLeft);
        QFETCH(int, pointSize);
        QTemporaryDir directory;
        KConfig config(directory.filePath(QStringLiteral("settings")), KConfig::SimpleConfig);
        QStandardItemModel source;
        populate(source);
        QPixmap pixels(16, 16);
        pixels.fill(Qt::magenta);
        const QIcon icon(pixels);
        source.item(3)->setIcon(icon);
        source.item(3)->child(0)->setIcon(icon);
        FolderTreePane pane;
        auto &view = pane.view;
        pane.resize(360, 700);
        view.setLayoutDirection(rightToLeft ? Qt::RightToLeft : Qt::LeftToRight);
        QFont font = view.font();
        font.setPointSize(pointSize);
        view.setFont(font);
        view.setModel(&source);
        KMail::FolderAccordion accordion(&view, KConfigGroup(&config, QStringLiteral("FolderAccordion")));
        accordion.refresh();
        pane.show();
        QTRY_VERIFY(disclosure(view, 0));
        const QPersistentModelIndex root = view.model()->index(0, 0);
        const auto child = view.model()->index(0, 0, root);
        auto button = disclosure(view, 0);
        QCOMPARE(button->icon().cacheKey(), icon.cacheKey());
        QCOMPARE(root.data(Qt::DecorationRole).value<QIcon>().cacheKey(), icon.cacheKey());
        QCOMPARE(child.data(Qt::DecorationRole).value<QIcon>().cacheKey(), icon.cacheKey());
        button->clearFocus();
        auto palette = button->palette();
        palette.setColor(QPalette::Base, Qt::black);
        palette.setColor(QPalette::Mid, Qt::red);
        button->setPalette(palette);
        QImage image(button->size(), QImage::Format_ARGB32_Premultiplied);
        button->render(&image);
        QRect paintedIcon;
        for (int y = 0; y < image.height(); ++y) {
            for (int x = 0; x < image.width(); ++x) {
                if (image.pixelColor(x, y) == QColor(Qt::magenta)) {
                    paintedIcon |= QRect(x, y, 1, 1);
                }
            }
        }
        QVERIFY(!paintedIcon.isEmpty());
        QVERIFY(paintedIcon.bottom() < 4 + qMax(button->fontMetrics().height(), 16));
        QCOMPARE(paintedIcon.center().x() > image.width() / 2, rightToLeft);
        for (int x = 0; x < image.width(); ++x) {
            QCOMPARE(image.pixelColor(x, image.height() - 1), QColor(Qt::black));
        }
        accordion.setEnabled(false);
        QCOMPARE(root.data(Qt::DecorationRole).value<QIcon>().cacheKey(), icon.cacheKey());
    }

    void folderIconsFollowAccent()
    {
        const QColor accent(181, 20, 19);
        QPalette palette = QApplication::palette();
        palette.setColor(QPalette::Accent, accent);
        QApplication::setPalette(palette);
        QTemporaryDir directory;
        KConfig config(directory.filePath(QStringLiteral("settings")), KConfig::SimpleConfig);
        QStandardItemModel source;
        populate(source);
        source.item(3)->setIcon(TestIcon::folder(QStringLiteral("folder")));
        source.item(3)->child(0)->setIcon(TestIcon::folder(QStringLiteral("mail-folder-inbox")));
        FolderTreePane pane;
        auto &view = pane.view;
        view.setModel(&source);
        KMail::FolderAccordion accordion(&view, KConfigGroup(&config, QStringLiteral("FolderAccordion")));
        accordion.refresh();
        const auto centre = [](const QIcon &icon) {
            return icon.pixmap(QSize(16, 16), 1.0).toImage().pixelColor(7, 7);
        };
        const QPersistentModelIndex root = view.model()->index(0, 0);
        const auto child = view.model()->index(0, 0, root);
        QCOMPARE(root.data(Qt::DecorationRole).value<QIcon>().name(), QStringLiteral("folder"));
        QCOMPARE(centre(root.data(Qt::DecorationRole).value<QIcon>()), accent);
        QCOMPARE(centre(child.data(Qt::DecorationRole).value<QIcon>()), accent);
        QTRY_VERIFY(disclosure(view, 0));
        QCOMPARE(centre(disclosure(view, 0)->icon()), accent);
        accordion.setEnabled(false);
        QCOMPARE(centre(root.data(Qt::DecorationRole).value<QIcon>()), accent);
    }

    void disclosureCountsAndLeafAccess()
    {
        QTemporaryDir directory;
        KConfig config(directory.filePath(QStringLiteral("settings")), KConfig::SimpleConfig);
        QStandardItemModel source;
        populate(source);
        FolderTreePane pane;
        auto &view = pane.view;
        pane.resize(360, 700);
        view.setModel(&source);
        KMail::FolderAccordion accordion(&view, KConfigGroup(&config, QStringLiteral("FolderAccordion")));
        accordion.refresh();
        pane.show();
        QTRY_VERIFY(disclosure(view, 4));
        auto account = view.model()->index(4, 0);
        view.setCurrentIndex(view.model()->index(0, 0, account));
        const QPersistentModelIndex selected = view.currentIndex();
        QSignalSpy currentChanged(view.selectionModel(), &QItemSelectionModel::currentChanged);
        auto button = disclosure(view, 4);
        QVERIFY(button->accessibleName().contains(QStringLiteral("27538")));
        QVERIFY(button->height() >= 2 * view.fontMetrics().height());
        QTest::mouseClick(button, Qt::LeftButton);
        QCOMPARE(view.currentIndex(), QModelIndex(selected));
        QCOMPARE(view.selectionModel()->selectedRows(), QModelIndexList{selected});
        QCOMPARE(currentChanged.count(), 0);
        auto accessible = QAccessible::queryAccessibleInterface(button);
        QVERIFY(accessible);
        QVERIFY(accessible->state().expandable);
        QCOMPARE(accessible->state().expanded, button->isChecked());
        QTest::keyClick(button, Qt::Key_Return);
        QCOMPARE(view.currentIndex(), QModelIndex(selected));
        QVERIFY(button->isChecked());

        auto snoozed = disclosure(view, 1);
        QVERIFY(snoozed);
        snoozed->click();
        QCOMPARE(view.currentIndex(), QModelIndex(selected));
        auto open = sectionWidget(view, 1)->findChild<QToolButton *>(QStringLiteral("folderAccordionOpen"));
        QVERIFY(open);
        QVERIFY(open->isVisible());
        open->click();
        QCOMPARE(view.currentIndex().data(Akonadi::EntityTreeModel::CollectionIdRole).toLongLong(), 2);

        auto inbox = static_cast<CollectionItem *>(source.item(4)->child(0));
        auto collection = inbox->data(Akonadi::EntityTreeModel::CollectionRole).value<Akonadi::Collection>();
        auto statistics = collection.statistics();
        statistics.setUnreadCount(7);
        collection.setStatistics(statistics);
        inbox->setCollection(collection);
        QTRY_VERIFY(disclosure(view, 4)->accessibleName().contains(QStringLiteral("7 + 27538")));
    }

    void filteredCountsAndKeyboardAccess()
    {
        QTemporaryDir directory;
        KConfig config(directory.filePath(QStringLiteral("settings")), KConfig::SimpleConfig);
        QStandardItemModel source;
        populate(source);
        source.appendRow(folder(QStringLiteral("hidden@example.org"), 6, QStringLiteral("akonadi_imap_resource_3")));
        KConfigGroup group(&config, QStringLiteral("FolderAccordion"));
        group.writeEntry("AccountOrder", QStringList{QStringLiteral("5"), QStringLiteral("6"), QStringLiteral("4")});
        QSortFilterProxyModel filter;
        filter.setSourceModel(&source);
        filter.setRecursiveFilteringEnabled(true);
        filter.setFilterFixedString(QStringLiteral("Inbox"));
        FolderTreePane pane;
        auto &view = pane.view;
        pane.resize(360, 700);
        view.setModel(&filter);
        KMail::FolderAccordion accordion(&view, KConfigGroup(&config, QStringLiteral("FolderAccordion")));
        accordion.refresh();
        pane.show();
        QTRY_COMPARE(rootIds(view), (QList<qint64>{1, 5, 4}));
        auto account = view.model()->index(2, 0);
        auto button = disclosure(view, 2);
        QVERIFY(button->accessibleName().contains(QStringLiteral("27538")));
        view.setCurrentIndex(view.model()->index(0, 0, account));
        const QPersistentModelIndex selected = view.currentIndex();
        QTest::keyClick(&view, Qt::Key_Up);
        QTRY_VERIFY(button->hasFocus());
        QCOMPARE(view.currentIndex(), QModelIndex(selected));
        QTest::keyClick(button, Qt::Key_Down);
        QCOMPARE(view.currentIndex(), QModelIndex(selected));
        // The header keeps Alt+Up/Down ahead of window shortcuts such as thread stepping.
        QKeyEvent overrideUp(QEvent::ShortcutOverride, Qt::Key_Up, Qt::AltModifier);
        overrideUp.ignore();
        QCoreApplication::sendEvent(button, &overrideUp);
        QVERIFY(overrideUp.isAccepted());
        QKeyEvent overridePlain(QEvent::ShortcutOverride, Qt::Key_Up, Qt::NoModifier);
        overridePlain.ignore();
        QCoreApplication::sendEvent(button, &overridePlain);
        QVERIFY(!overridePlain.isAccepted());
        QTest::keyClick(button, Qt::Key_Up, Qt::AltModifier);
        QCOMPARE(rootIds(view), (QList<qint64>{1, 4, 5}));

        auto drafts = static_cast<CollectionItem *>(source.item(4)->child(1));
        auto collection = drafts->data(Akonadi::EntityTreeModel::CollectionRole).value<Akonadi::Collection>();
        auto statistics = collection.statistics();
        statistics.setUnreadCount(2);
        collection.setStatistics(statistics);
        drafts->setCollection(collection);
        QTRY_VERIFY(disclosure(view, 1)->accessibleName().contains(QStringLiteral("2 + 27538")));
        statistics.setCount(-1);
        collection.setStatistics(statistics);
        drafts->setCollection(collection);
        QTRY_VERIFY(disclosure(view, 1)->accessibleName().contains(QStringLiteral("unknown")));
        filter.setFilterFixedString({});
        QTRY_COMPARE(rootIds(view), (QList<qint64>{1, 2, 3, 4, 6, 5}));
    }

    void dragReordersAccountsOnly()
    {
        QTemporaryDir directory;
        KConfig config(directory.filePath(QStringLiteral("settings")), KConfig::SimpleConfig);
        QStandardItemModel source;
        populate(source);
        QSignalSpy moved(&source, &QAbstractItemModel::rowsMoved);
        FolderTreePane pane;
        auto &view = pane.view;
        view.setModel(&source);
        KMail::FolderAccordion accordion(&view, KConfigGroup(&config, QStringLiteral("FolderAccordion")));
        accordion.refresh();
        QMimeData mime;
        mime.setData(QStringLiteral("application/x-opus-mc-account-section"), QByteArrayLiteral("4"));
        QDragEnterEvent enter(QPoint(4, 4), Qt::MoveAction, &mime, Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(disclosure(view, 3), &enter);
        QVERIFY(enter.isAccepted());
        QDropEvent drop(QPointF(4, 4), Qt::MoveAction, &mime, Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(disclosure(view, 3), &drop);
        QVERIFY(drop.isAccepted());
        QCOMPARE(rootIds(view), (QList<qint64>{1, 2, 3, 4, 5}));
        QDragEnterEvent pinned(QPoint(4, 4), Qt::MoveAction, &mime, Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(disclosure(view, 0), &pinned);
        QVERIFY(!pinned.isAccepted());
        QCOMPARE(moved.count(), 0);
    }

    void largeFontAndRightToLeft()
    {
        QTemporaryDir directory;
        KConfig config(directory.filePath(QStringLiteral("settings")), KConfig::SimpleConfig);
        QStandardItemModel source;
        populate(source);
        FolderTreePane pane;
        auto &view = pane.view;
        pane.resize(280, 700);
        view.setLayoutDirection(Qt::RightToLeft);
        QFont font = view.font();
        font.setPointSize(24);
        view.setFont(font);
        view.setModel(&source);
        KMail::FolderAccordion accordion(&view, KConfigGroup(&config, QStringLiteral("FolderAccordion")));
        accordion.refresh();
        pane.show();
        QTRY_VERIFY(disclosure(view, 0));
        auto button = disclosure(view, 0);
        QVERIFY(button->height() >= 2 * view.fontMetrics().height());
        QVERIFY(button->width() <= view.viewport()->width());
        QCOMPARE(button->layoutDirection(), Qt::RightToLeft);
        QVERIFY(!view.grab().isNull());
    }

    void startupSelectionIsDeferred()
    {
        QTemporaryDir directory;
        KConfig config(directory.filePath(QStringLiteral("settings")), KConfig::SimpleConfig);
        QStandardItemModel source;
        populate(source);
        FolderTreePane pane;
        auto &view = pane.view;
        view.setModel(&source);
        KMail::FolderAccordion accordion(&view, KConfigGroup(&config, QStringLiteral("FolderAccordion")));
        const auto folder = view.model()->index(0, 0, view.model()->index(4, 0));
        view.setCurrentIndex(folder);
        QVERIFY(!view.rootIndex().isValid());
        QTRY_COMPARE(view.rootIndex().data(Akonadi::EntityTreeModel::CollectionIdRole).toLongLong(), 4);
        QCOMPARE(view.currentIndex().data(Akonadi::EntityTreeModel::CollectionIdRole).toLongLong(), 41);
    }

    void entityViewStillReportsFolderChanges()
    {
        QTemporaryDir directory;
        KConfig config(directory.filePath(QStringLiteral("settings")), KConfig::SimpleConfig);
        FetchRecordingModel source;
        populate(source);
        EntityFolderTreePane pane;
        auto &view = pane.view;
        view.setModel(&source);
        KMail::FolderAccordion accordion(&view, KConfigGroup(&config, QStringLiteral("FolderAccordion")));
        accordion.refresh();
        QSignalSpy collectionChanged(&view, qOverload<const Akonadi::Collection &>(&Akonadi::EntityTreeView::currentChanged));
        // EntityTreeView enables sorting, so locate folders by collection rather than by row.
        const auto collectionIndex = [&view](qint64 id) {
            return view.model()
                ->match(view.model()->index(0, 0), Akonadi::EntityTreeModel::CollectionIdRole, id, 1, Qt::MatchExactly | Qt::MatchRecursive)
                .value(0);
        };
        // KMail loads the message list from this signal, and the folder's items from fetchMore().
        view.setCurrentIndex(collectionIndex(42));
        QCOMPARE(collectionChanged.count(), 1);
        QCOMPARE(collectionChanged.first().first().value<Akonadi::Collection>().id(), 42);
        QCOMPARE(source.fetched, QList<qint64>{42});
        view.setCurrentIndex(collectionIndex(11));
        QCOMPARE(collectionChanged.count(), 2);
        QCOMPARE(collectionChanged.last().first().value<Akonadi::Collection>().id(), 11);
    }

    void exclusiveSectionsFillPane()
    {
        QTemporaryDir directory;
        KConfig config(directory.filePath(QStringLiteral("settings")), KConfig::SimpleConfig);
        QStandardItemModel source;
        populate(source);
        FolderTreePane pane;
        pane.resize(360, 700);
        auto &view = pane.view;
        view.setModel(&source);
        KMail::FolderAccordion accordion(&view, KConfigGroup(&config, QStringLiteral("FolderAccordion")));
        accordion.refresh();
        pane.show();
        disclosure(view, 0)->setChecked(true);
        QTRY_COMPARE(view.rootIndex(), view.model()->index(0, 0));
        auto headerRect = [&pane](QWidget *header) {
            return QRect(header->mapTo(&pane, QPoint()), header->size());
        };
        auto last = disclosure(view, 4);
        QTRY_COMPARE(headerRect(last).bottom(), pane.height() - 1);
        QCOMPARE(view.y(), headerRect(disclosure(view, 0)).bottom() + 1);
        const QPersistentModelIndex selected = view.model()->index(0, 0, view.rootIndex());
        view.setCurrentIndex(selected);
        QSignalSpy currentChanged(view.selectionModel(), &QItemSelectionModel::currentChanged);
        auto selection = view.selectionModel();
        disclosure(view, 3)->click();
        QCOMPARE(view.rootIndex(), view.model()->index(3, 0));
        QVERIFY(disclosure(view, 3)->isChecked());
        for (const int row : {0, 1, 2, 4}) {
            QVERIFY(!disclosure(view, row)->isChecked());
        }
        QCOMPARE(view.currentIndex(), selected);
        QCOMPARE(view.selectionModel(), selection);
        QCOMPARE(currentChanged.count(), 0);
        pane.resize(360, 450);
        QTRY_COMPARE(headerRect(last).bottom(), pane.height() - 1);
        QVERIFY(view.height() > 0);
        QCOMPARE(view.y(), headerRect(disclosure(view, 3)).bottom() + 1);
        accordion.setEnabled(false);
        QVERIFY(!view.rootIndex().isValid());
        QTRY_COMPARE(view.height(), pane.height());
        QCOMPARE(view.currentIndex(), selected);
        accordion.setEnabled(true);
        QCOMPARE(view.rootIndex(), view.model()->index(3, 0));
        disclosure(view, 3)->click();
        QVERIFY(!disclosure(view, 3)->isChecked());
        QVERIFY(view.isHidden());
    }

    void folderOverflowKeepsHeadersVisible()
    {
        QTemporaryDir directory;
        KConfig config(directory.filePath(QStringLiteral("settings")), KConfig::SimpleConfig);
        QStandardItemModel source;
        populate(source);
        for (int row = 0; row < 100; ++row) {
            source.item(3)->appendRow(folder(QStringLiteral("Folder %1").arg(row), 100 + row, QStringLiteral("akonadi_unifiedmailbox_agent")));
        }
        FolderTreePane pane;
        pane.resize(360, 500);
        auto &view = pane.view;
        view.setModel(&source);
        KMail::FolderAccordion accordion(&view, KConfigGroup(&config, QStringLiteral("FolderAccordion")));
        accordion.refresh();
        pane.show();
        disclosure(view, 0)->setChecked(true);
        QTRY_VERIFY(view.verticalScrollBar()->maximum() > 0);
        auto lastHeader = disclosure(view, 4);
        const auto headerPosition = lastHeader->mapTo(&pane, QPoint());
        const auto lastFolder = view.model()->index(100, 0, view.model()->index(0, 0));
        view.scrollTo(lastFolder, QAbstractItemView::PositionAtBottom);
        QTRY_VERIFY(view.viewport()->rect().intersects(view.visualRect(lastFolder)));
        QCOMPARE(lastHeader->mapTo(&pane, QPoint()), headerPosition);
        QCOMPARE(headerPosition.y() + lastHeader->height(), pane.height());
        QVERIFY(disclosure(view, 0)->isVisible());
        QVERIFY(view.visualRect(lastFolder).height() < 3 * view.fontMetrics().height());
        view.setCurrentIndex(lastFolder);
        QTest::keyClick(&view, Qt::Key_Down);
        QTRY_VERIFY(disclosure(view, 1)->hasFocus());
        QCOMPARE(view.currentIndex(), lastFolder);
    }

    void activeSectionMigrationAndFiltering()
    {
        QTemporaryDir directory;
        KConfig config(directory.filePath(QStringLiteral("settings")), KConfig::SimpleConfig);
        KConfigGroup group(&config, QStringLiteral("FolderAccordion"));
        group.writeEntry("Expanded_1", true);
        group.writeEntry("Expanded_5", true);
        QStandardItemModel source;
        populate(source);
        {
            FolderTreePane pane;
            auto &view = pane.view;
            view.setModel(&source);
            KMail::FolderAccordion accordion(&view, group);
            accordion.refresh();
            QCOMPARE(view.rootIndex().data(Akonadi::EntityTreeModel::CollectionIdRole).toLongLong(), 1);
            QVERIFY(!disclosure(view, 3)->isChecked());
            disclosure(view, 1)->click();
            QCOMPARE(group.readEntry("ActiveSection", QString()), QStringLiteral("2"));
            accordion.setEnabled(false);
        }
        QSortFilterProxyModel filter;
        filter.setSourceModel(&source);
        filter.setRecursiveFilteringEnabled(true);
        FolderTreePane pane;
        auto &view = pane.view;
        view.setModel(&filter);
        KMail::FolderAccordion accordion(&view, group);
        accordion.refresh();
        QVERIFY(!accordion.isEnabled());
        pane.resize(360, 500);
        pane.show();
        QTRY_COMPARE(view.height(), pane.height());
        accordion.setEnabled(true);
        QCOMPARE(view.rootIndex().data(Akonadi::EntityTreeModel::CollectionIdRole).toLongLong(), 2);
        filter.setFilterFixedString(QStringLiteral("Inbox"));
        QTRY_COMPARE(view.rootIndex().data(Akonadi::EntityTreeModel::CollectionIdRole).toLongLong(), 1);
        QCOMPARE(group.readEntry("ActiveSection", QString()), QStringLiteral("2"));
        filter.setFilterFixedString({});
        QTRY_COMPARE(view.rootIndex().data(Akonadi::EntityTreeModel::CollectionIdRole).toLongLong(), 2);
        disclosure(view, 2)->click();
        accordion.setLocalFoldersVisible(false);
        QCOMPARE(view.rootIndex().data(Akonadi::EntityTreeModel::CollectionIdRole).toLongLong(), 1);
        accordion.setLocalFoldersVisible(true);
        QCOMPARE(view.rootIndex().data(Akonadi::EntityTreeModel::CollectionIdRole).toLongLong(), 3);
    }

    void accountOrderingLocalAndPersistence()
    {
        QTemporaryDir directory;
        const QString path = directory.filePath(QStringLiteral("settings"));
        QStandardItemModel source;
        populate(source);
        QSignalSpy moved(&source, &QAbstractItemModel::rowsMoved);
        {
            KConfig config(path, KConfig::SimpleConfig);
            FolderTreePane pane;
            auto &view = pane.view;
            view.setModel(&source);
            KMail::FolderAccordion accordion(&view, KConfigGroup(&config, QStringLiteral("FolderAccordion")));
            accordion.refresh();
            QVERIFY(accordion.moveAccount(QStringLiteral("4"), -1));
            QCOMPARE(rootIds(view), (QList<qint64>{1, 2, 3, 4, 5}));
            QVERIFY(!accordion.moveAccount(QStringLiteral("1"), 1));
            QVERIFY(!accordion.moveAccount(QStringLiteral("4"), -1));
            disclosure(view, 4)->setChecked(false);
            view.setCurrentIndex(view.model()->index(2, 0));
            QSignalSpy selectionChanged(view.selectionModel(), &QItemSelectionModel::currentChanged);
            accordion.setLocalFoldersVisible(false);
            QVERIFY(view.isRowHidden(2, {}));
            QCOMPARE(view.currentIndex().data(Akonadi::EntityTreeModel::CollectionIdRole).toLongLong(), 3);
            QCOMPARE(selectionChanged.count(), 0);
            accordion.setEnabled(false);
            QVERIFY(!view.isRowHidden(1, {}));
            QCOMPARE(moved.count(), 0);
        }
        {
            KConfig config(path, KConfig::SimpleConfig);
            FolderTreePane pane;
            auto &view = pane.view;
            view.setModel(&source);
            KMail::FolderAccordion accordion(&view, KConfigGroup(&config, QStringLiteral("FolderAccordion")));
            accordion.refresh();
            QVERIFY(!accordion.isEnabled());
            QVERIFY(!accordion.localFoldersVisible());
            accordion.setEnabled(true);
            QCOMPARE(rootIds(view), (QList<qint64>{1, 2, 3, 4, 5}));
            QVERIFY(view.isRowHidden(2, {}));
            QVERIFY(!disclosure(view, 4)->isChecked());
        }
    }

    void sectionsCanBeHiddenIndividually()
    {
        QTemporaryDir directory;
        const QString path = directory.filePath(QStringLiteral("settings"));
        QStandardItemModel source;
        populate(source);
        using Section = KMail::FolderAccordion::Section;
        {
            KConfig config(path, KConfig::SimpleConfig);
            FolderTreePane pane;
            auto &view = pane.view;
            view.setModel(&source);
            KMail::FolderAccordion accordion(&view, KConfigGroup(&config, QStringLiteral("FolderAccordion")));
            QSignalSpy changed(&accordion, &KMail::FolderAccordion::sectionsChanged);
            accordion.refresh();
            QCOMPARE(changed.count(), 1);
            const QList<Section> expected{
                {QStringLiteral("unified"), QStringLiteral("Localized unified name"), true},
                {QStringLiteral("snoozed"), QStringLiteral("Localized snoozed name"), true},
                {QStringLiteral("local"), QStringLiteral("Localized local name"), true},
                {QStringLiteral("account:5"), QStringLiteral("second@example.org"), true},
                {QStringLiteral("account:4"), QStringLiteral("first@example.org"), true},
            };
            QCOMPARE(accordion.sections().size(), expected.size());
            for (const auto &section : expected) {
                QVERIFY2(accordion.sections().contains(section), qPrintable(section.id));
            }
            QCOMPARE(view.rootIndex().data(Akonadi::EntityTreeModel::CollectionIdRole).toLongLong(), 1);

            accordion.setSectionVisible(QStringLiteral("unified"), false);
            QVERIFY(view.isRowHidden(0, {}));
            QCOMPARE(view.rootIndex().data(Akonadi::EntityTreeModel::CollectionIdRole).toLongLong(), 2);
            QCOMPARE(changed.count(), 2);
            accordion.setSectionVisible(QStringLiteral("unified"), false);
            QCOMPARE(changed.count(), 2);

            QSignalSpy local(&accordion, &KMail::FolderAccordion::localFoldersVisibleChanged);
            accordion.setSectionVisible(QStringLiteral("local"), false);
            QCOMPARE(local.count(), 1);
            QVERIFY(!accordion.localFoldersVisible());
            accordion.setSectionVisible(QStringLiteral("account:5"), false);
            accordion.setSectionVisible(QStringLiteral("account:99"), false);
            for (const auto &section : accordion.sections()) {
                const bool hidden = section.id == u"unified" || section.id == u"local" || section.id == u"account:5";
                QCOMPARE(section.visible, !hidden);
                const auto row = rootIds(view).indexOf(section.id.startsWith(u"account:") ? section.id.mid(8).toLongLong()
                                                           : section.id == u"unified"     ? 1
                                                           : section.id == u"snoozed"     ? 2
                                                                                          : 3);
                QCOMPARE(view.isRowHidden(row, {}), hidden);
            }
            accordion.setEnabled(false);
            QVERIFY(!view.isRowHidden(0, {}));
        }
        {
            KConfig config(path, KConfig::SimpleConfig);
            KConfigGroup group(&config, QStringLiteral("FolderAccordion"));
            QCOMPARE(group.readEntry("ShowLocal", true), false);
            FolderTreePane pane;
            auto &view = pane.view;
            view.setModel(&source);
            KMail::FolderAccordion accordion(&view, group);
            accordion.refresh();
            QVERIFY(!accordion.isSectionVisible(QStringLiteral("unified")));
            QVERIFY(!accordion.isSectionVisible(QStringLiteral("account:99")));
            QVERIFY(accordion.isSectionVisible(QStringLiteral("snoozed")));
            accordion.setSectionVisible(QStringLiteral("local"), true);
            QVERIFY(accordion.localFoldersVisible());
            QCOMPARE(group.readEntry("ShowLocal", false), true);
        }
    }

    void localSectionChoiceIsMigrated()
    {
        QTemporaryDir directory;
        KConfig config(directory.filePath(QStringLiteral("settings")), KConfig::SimpleConfig);
        KConfigGroup group(&config, QStringLiteral("FolderAccordion"));
        group.writeEntry("ShowLocal", false);
        QStandardItemModel source;
        populate(source);
        FolderTreePane pane;
        pane.view.setModel(&source);
        KMail::FolderAccordion accordion(&pane.view, group);
        accordion.refresh();
        QVERIFY(!accordion.localFoldersVisible());
        QVERIFY(!accordion.isSectionVisible(QStringLiteral("local")));
        QVERIFY(accordion.isSectionVisible(QStringLiteral("unified")));
    }
};

QTEST_MAIN(FolderAccordionTest)

#include "folderaccordiontest.moc"
