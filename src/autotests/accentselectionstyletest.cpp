/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../widgets/accentselectionstyle.h"
#include "../widgets/stylechain.h"

#include <KConfig>
#include <KConfigGroup>

#include <QApplication>
#include <QStandardItemModel>
#include <QStyleFactory>
#include <QStyledItemDelegate>
#include <QTemporaryDir>
#include <QTest>
#include <QTreeView>

using namespace Qt::Literals::StringLiterals;
using KMail::AccentSelectionStyle;

namespace
{
const QColor teal(0, 150, 136);
const QColor yellow(253, 216, 53);

void writeScheme(const QString &path, const QColor &focus)
{
    KConfig scheme(path, KConfig::SimpleConfig);
    scheme.group(u"Colors:View"_s).writeEntry("DecorationFocus", focus);
    scheme.sync();
}

/** Draws its rows as selected in a color of their own, as messagelib does for group headers. */
class OwnColorDelegate : public QStyledItemDelegate
{
public:
    using QStyledItemDelegate::QStyledItemDelegate;
    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override
    {
        QStyleOptionViewItem own = option;
        for (const QPalette::ColorGroup group : {QPalette::Active, QPalette::Inactive}) {
            own.palette.setColor(group, QPalette::Highlight, Qt::red);
        }
        QStyledItemDelegate::paint(painter, own, index);
    }
};
}

class AccentSelectionStyleTest : public QObject
{
    Q_OBJECT
private:
    QTemporaryDir mDir;
    QString mScheme;

    /** A thread: a parent row with two children, then two more rows, so rows alternate. */
    static QStandardItemModel *createModel(QObject *parent)
    {
        auto model = new QStandardItemModel(0, 2, parent);
        auto thread = new QStandardItem(u"Thread"_s);
        thread->appendRow({new QStandardItem(u"Reply one"_s), new QStandardItem(u"a"_s)});
        thread->appendRow({new QStandardItem(u"Reply two"_s), new QStandardItem(u"b"_s)});
        model->appendRow({thread, new QStandardItem(u"x"_s)});
        model->appendRow({new QStandardItem(u"Second"_s), new QStandardItem(u"y"_s)});
        model->appendRow({new QStandardItem(u"Third"_s), new QStandardItem(u"z"_s)});
        return model;
    }

    static QTreeView *createView(QWidget *parent)
    {
        auto view = new QTreeView(parent);
        view->setModel(createModel(view));
        view->setAlternatingRowColors(true);
        view->setSelectionBehavior(QAbstractItemView::SelectRows);
        view->setSelectionMode(QAbstractItemView::ExtendedSelection);
        view->expandAll();
        view->setGeometry(0, 0, 300, 200);
        return view;
    }

    static QColor pixel(QTreeView *view, const QModelIndex &index, int x)
    {
        const QImage image = view->viewport()->grab().toImage();
        return image.pixelColor(x, view->visualRect(index).center().y());
    }

private Q_SLOTS:
    void initTestCase()
    {
        QVERIFY(mDir.isValid());
        QApplication::setStyle(QStyleFactory::create(u"Fusion"_s));
        mScheme = mDir.filePath(u"Chosen.colors"_s);
        writeScheme(mScheme, teal);
        qApp->setProperty("KDE_COLOR_SCHEME_PATH", mScheme);
    }

    void textOnTheAccent()
    {
        QCOMPARE(AccentSelectionStyle::textOn(yellow), QColor(Qt::black));
        QCOMPARE(AccentSelectionStyle::textOn(QColor(255, 255, 255)), QColor(Qt::black));
        QCOMPARE(AccentSelectionStyle::textOn(QColor(13, 71, 161)), QColor(Qt::white));
        QCOMPARE(AccentSelectionStyle::textOn(QColor(0, 0, 0)), QColor(Qt::white));
        // Plasma's red is brighter than it looks: black reads better on it, as Plasma's own color settings find too.
        QCOMPARE(AccentSelectionStyle::textOn(QColor(218, 68, 83)), QColor(Qt::black));
        QCOMPARE(AccentSelectionStyle::textOn(QColor(142, 36, 170)), QColor(Qt::white));
    }

    void findsTheAccent()
    {
        KConfig globals(mDir.filePath(u"kdeglobals"_s), KConfig::SimpleConfig);
        QPalette palette;
        palette.setColor(QPalette::Active, QPalette::Accent, Qt::magenta);

        // A chosen scheme's focus color comes first.
        QCOMPARE(AccentSelectionStyle::accentColor(mScheme, globals, palette), teal);
        // Then the Plasma accent, then the platform's.
        QCOMPARE(AccentSelectionStyle::accentColor(QString(), globals, palette), QColor(Qt::magenta));
        globals.group(u"General"_s).writeEntry("AccentColor", yellow);
        QCOMPARE(AccentSelectionStyle::accentColor(QString(), globals, palette), yellow);
        QCOMPARE(AccentSelectionStyle::accentColor(mDir.filePath(u"missing.colors"_s), globals, palette), yellow);
    }

    void fillsSelectedRows()
    {
        QWidget window;
        auto view = createView(&window);
        auto other = createView(&window);
        other->move(300, 0);
        AccentSelectionStyle::mark(view);
        AccentSelectionStyle::apply(true);
        QVERIFY(KMail::StyleChain::find<AccentSelectionStyle>(QApplication::style()));
        window.resize(600, 200);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));

        QVERIFY(AccentSelectionStyle::showsAccent(view));
        QVERIFY(!AccentSelectionStyle::showsAccent(other));
        QCOMPARE(view->palette().color(QPalette::Active, QPalette::Highlight), teal);
        QCOMPARE(view->palette().color(QPalette::Inactive, QPalette::Highlight), teal);
        QCOMPARE(view->palette().color(QPalette::Active, QPalette::HighlightedText), AccentSelectionStyle::textOn(teal));

        auto model = static_cast<QStandardItemModel *>(view->model());
        const QModelIndex thread = model->index(0, 0);
        const QModelIndex reply = model->index(0, 0, thread); // an alternate row
        const QModelIndex second = model->index(1, 0);
        view->selectionModel()->select(reply, QItemSelectionModel::Select | QItemSelectionModel::Rows);
        view->selectionModel()->select(second, QItemSelectionModel::Select | QItemSelectionModel::Rows);
        other->selectionModel()->select(other->model()->index(1, 0), QItemSelectionModel::Select | QItemSelectionModel::Rows);

        // Solid from edge to edge, on either stripe, and across the thread indentation.
        const int right = view->viewport()->width() - 1;
        for (const QModelIndex &index : {reply, second}) {
            QCOMPARE(pixel(view, index, 0), teal);
            QCOMPARE(pixel(view, index, view->visualRect(index).left() - 2), teal);
            QCOMPARE(pixel(view, index, right), teal);
        }
        // Unselected rows and unmarked lists keep the style's look.
        QVERIFY(pixel(view, thread, right) != teal);
        QVERIFY(pixel(other, other->model()->index(1, 0), other->viewport()->width() - 1) != teal);

        // Unfocused, the selection stays in the accent.
        view->clearFocus();
        window.activateWindow();
        QCOMPARE(pixel(view, second, right), teal);
    }

    void rowsInTheirOwnColor()
    {
        QWidget window;
        auto view = createView(&window);
        view->setItemDelegate(new OwnColorDelegate(view));
        AccentSelectionStyle::mark(view);
        AccentSelectionStyle::apply(true);
        window.resize(300, 200);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        const QModelIndex second = view->model()->index(1, 1);
        view->selectionModel()->select(second, QItemSelectionModel::Select | QItemSelectionModel::Rows);
        // The item keeps its own color; only what the list itself draws is in the accent.
        QVERIFY(pixel(view, second, view->visualRect(second).center().x()) != teal);
    }

    void followsTheAccentAndTurnsOff()
    {
        QWidget window;
        auto view = createView(&window);
        AccentSelectionStyle::mark(view);
        AccentSelectionStyle::apply(true);
        window.resize(300, 200);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QCOMPARE(view->palette().color(QPalette::Active, QPalette::Highlight), teal);

        // A new accent reaches the list with the application's palette change.
        writeScheme(mScheme, yellow);
        QPalette changed = QApplication::palette();
        changed.setColor(QPalette::Window, QColor(240, 240, 240));
        QApplication::setPalette(changed);
        QTRY_COMPARE(view->palette().color(QPalette::Active, QPalette::Highlight), yellow);
        QCOMPARE(view->palette().color(QPalette::Active, QPalette::HighlightedText), QColor(Qt::black));
        // Roles the list does not set keep following the application.
        QCOMPARE(view->palette().color(QPalette::Active, QPalette::Window), QColor(240, 240, 240));

        // Classic: the style's own selection again, and the application's colors.
        AccentSelectionStyle::apply(false);
        QVERIFY(!AccentSelectionStyle::showsAccent(view));
        QCOMPARE(view->palette().color(QPalette::Active, QPalette::Highlight), QApplication::palette().color(QPalette::Active, QPalette::Highlight));
        const QModelIndex second = view->model()->index(1, 0);
        view->selectionModel()->select(second, QItemSelectionModel::Select | QItemSelectionModel::Rows);
        QVERIFY(pixel(view, second, view->viewport()->width() - 1) != yellow);
        writeScheme(mScheme, teal);
    }
};

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    AccentSelectionStyleTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "accentselectionstyletest.moc"
