/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../widgets/senderavatarstrip.h"

#include <QApplication>
#include <QHash>
#include <QItemSelectionModel>
#include <QSet>
#include <QStandardItemModel>
#include <QTest>
#include <QTreeView>
#include <QVBoxLayout>

using namespace Qt::Literals::StringLiterals;
using KMail::SenderAvatarStrip;

namespace
{
constexpr int fromRole = Qt::UserRole + 1;
constexpr int toRole = Qt::UserRole + 2;

/** Rows hold "Name <address>" in two roles; rows without them are group headers. */
SenderAvatarStrip::Sender senderOf(const QModelIndex &index, bool outgoing)
{
    const QStringList parts = index.data(outgoing ? toRole : fromRole).toStringList();
    if (parts.size() != 2) {
        return {};
    }
    return {parts.at(0), parts.at(1)};
}

class FakePhotos : public KMail::SenderPhotoProvider
{
public:
    using SenderPhotoProvider::SenderPhotoProvider;
    QImage photo(const QString &address) override
    {
        asked.insert(address);
        return photos.value(address);
    }
    bool isOrganization(const QString &address) override
    {
        return organizations.contains(address);
    }
    void announce()
    {
        Q_EMIT changed();
    }
    QHash<QString, QImage> photos;
    QSet<QString> organizations;
    QSet<QString> asked;
};
}

class SenderAvatarStripTest : public QObject
{
    Q_OBJECT
private:
    QStandardItemModel *createModel(QObject *parent)
    {
        auto model = new QStandardItemModel(parent);
        auto header = new QStandardItem(u"Today"_s);
        model->appendRow(header);
        const auto message = [](const QString &subject, const QStringList &from, const QStringList &to) {
            auto item = new QStandardItem(subject);
            item->setData(from, fromRole);
            item->setData(to, toRole);
            return item;
        };
        model->appendRow(message(u"Hello"_s, {u"Ana Lima"_s, u"ana@example.org"_s}, {u"Bob Day"_s, u"bob@example.org"_s}));
        model->appendRow(message(u"Invoice"_s, {u"Acme"_s, u"billing@acme.com"_s}, {u"Bob Day"_s, u"bob@example.org"_s}));
        model->appendRow(message(u"Plans"_s, {u"Lima, Ana"_s, u"ana@example.org"_s}, {u"Cy"_s, u"cy@example.org"_s}));
        return model;
    }

private Q_SLOTS:
    void installsBesideTheList()
    {
        QWidget window;
        auto layout = new QVBoxLayout(&window);
        auto above = new QWidget(&window);
        auto view = new QTreeView(&window);
        auto below = new QWidget(&window);
        layout->addWidget(above);
        layout->addWidget(view, 3);
        layout->addWidget(below);
        view->setModel(createModel(view));

        QVERIFY(!SenderAvatarStrip::of(view));
        auto strip = SenderAvatarStrip::install(view, senderOf);
        QVERIFY(strip);
        QCOMPARE(SenderAvatarStrip::of(view), strip);
        QCOMPARE(SenderAvatarStrip::install(view, senderOf), strip);

        // The list keeps its place and stretch, with the strip at its left.
        auto row = view->parentWidget();
        QCOMPARE(row->objectName(), u"senderAvatarRow"_s);
        QCOMPARE(strip->parentWidget(), row);
        QCOMPARE(row->parentWidget(), &window);
        QCOMPARE(layout->indexOf(row), 1);
        QCOMPARE(layout->stretch(1), 3);

        window.resize(400, 300);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QVERIFY(strip->geometry().right() < view->geometry().left());
        QVERIFY(strip->width() > 0);
    }

    void avatarsFollowRows()
    {
        QWidget window;
        auto layout = new QVBoxLayout(&window);
        auto view = new QTreeView(&window);
        layout->addWidget(view);
        view->setModel(createModel(view));
        FakePhotos photos;
        photos.organizations.insert(u"billing@acme.com"_s);
        photos.photos.insert(u"ana@example.org"_s, QImage(8, 8, QImage::Format_ARGB32));
        auto strip = SenderAvatarStrip::install(view, senderOf, &photos);
        window.resize(400, 300);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));

        const auto shown = strip->avatars();
        // The group header gets none.
        QCOMPARE(shown.size(), 3);
        QCOMPARE(shown.at(0).index.row(), 1);
        QCOMPARE(shown.at(0).initials, u"AL"_s);
        QVERIFY(shown.at(0).hasPhoto);
        QCOMPARE(shown.at(1).initials, u"A"_s);
        QVERIFY(!shown.at(1).hasPhoto);
        QCOMPARE(shown.at(2).initials, u"AL"_s);

        for (const auto &avatar : shown) {
            // Level with its row, and inside the strip.
            const QRect row = view->visualRect(avatar.index);
            const QPoint rowCenter = strip->mapFromGlobal(view->viewport()->mapToGlobal(row.center()));
            QVERIFY(qAbs(avatar.rect.center().y() - rowCenter.y()) <= 1);
            QVERIFY(avatar.rect.height() <= row.height());
            QVERIFY(strip->rect().contains(avatar.rect));
        }
        QVERIFY(photos.asked.contains(u"ana@example.org"_s));
    }

    void outgoingShowsRecipient()
    {
        QWidget window;
        auto layout = new QVBoxLayout(&window);
        auto view = new QTreeView(&window);
        layout->addWidget(view);
        view->setModel(createModel(view));
        auto strip = SenderAvatarStrip::install(view, senderOf);
        window.resize(400, 300);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));

        bool outgoing = false;
        strip->setOutgoing([&outgoing]() {
            return outgoing;
        });
        QCOMPARE(strip->avatars().at(0).sender.address, u"ana@example.org"_s);
        outgoing = true;
        const auto shown = strip->avatars();
        QCOMPARE(shown.at(0).sender.address, u"bob@example.org"_s);
        QCOMPARE(shown.at(0).initials, u"BD"_s);
        QCOMPARE(shown.at(2).initials, u"C"_s);
    }

    void clickSelectsRow()
    {
        QWidget window;
        auto layout = new QVBoxLayout(&window);
        auto view = new QTreeView(&window);
        layout->addWidget(view);
        view->setModel(createModel(view));
        view->setSelectionMode(QAbstractItemView::ExtendedSelection);
        auto strip = SenderAvatarStrip::install(view, senderOf);
        window.resize(400, 300);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));

        const auto shown = strip->avatars();
        QTest::mouseClick(strip, Qt::LeftButton, {}, shown.at(1).rect.center());
        QCOMPARE(view->currentIndex().row(), 2);
        QCOMPARE(view->selectionModel()->selectedRows().size(), 1);

        QTest::mouseClick(strip, Qt::LeftButton, Qt::ControlModifier, shown.at(2).rect.center());
        QCOMPARE(view->selectionModel()->selectedRows().size(), 2);
    }

    void shapeAndVisibility()
    {
        QWidget window;
        auto layout = new QVBoxLayout(&window);
        auto view = new QTreeView(&window);
        layout->addWidget(view);
        view->setModel(createModel(view));
        auto strip = SenderAvatarStrip::install(view, senderOf);
        QCOMPARE(strip->shape(), KMail::SenderAvatar::Shape::Circle);
        strip->setShape(KMail::SenderAvatar::Shape::Squircle);
        QCOMPARE(strip->shape(), KMail::SenderAvatar::Shape::Squircle);

        window.resize(400, 300);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        const int withStrip = view->width();
        strip->setVisible(false);
        QTRY_VERIFY(view->width() > withStrip);
    }
};

int main(int argc, char **argv)
{
    // Kept to the end of the process, as the other widget tests do.
    auto app = new QApplication(argc, argv);
    Q_UNUSED(app)
    SenderAvatarStripTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "senderavatarstriptest.moc"
