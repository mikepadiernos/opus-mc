/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "foldercolumns.h"

#include <KLocalizedString>

#include <QHBoxLayout>
#include <QItemSelectionModel>
#include <QLabel>
#include <QListView>
#include <QScrollArea>
#include <QScrollBar>
#include <QTreeView>
#include <QVBoxLayout>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
FolderColumns::FolderColumns(QTreeView *tree, QWidget *parent)
    : QWidget(parent)
    , mTree(tree)
    , mPath(new QLabel(this))
    , mScroll(new QScrollArea(this))
    , mStrip(new QWidget(mScroll))
    , mStripLayout(new QHBoxLayout(mStrip))
{
    setObjectName(u"folderColumns"_s);
    setAccessibleName(i18nc("@info:whatsthis", "Subfolders"));
    mPath->setObjectName(u"folderColumnsPath"_s);
    mPath->setTextFormat(Qt::PlainText);
    mStripLayout->setContentsMargins({});
    mStripLayout->setSpacing(2);
    mStripLayout->addStretch(1);
    mScroll->setWidget(mStrip);
    mScroll->setWidgetResizable(true);
    mScroll->setFrameShape(QFrame::NoFrame);
    // Columns slide sideways when there is no room, rather than shrinking.
    mScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    mScroll->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    mScroll->setFocusPolicy(Qt::NoFocus);
    auto layout = new QVBoxLayout(this);
    layout->setContentsMargins({});
    layout->setSpacing(2);
    layout->addWidget(mPath);
    layout->addWidget(mScroll, 1);

    if (mTree && mTree->selectionModel()) {
        connect(mTree->selectionModel(), &QItemSelectionModel::currentChanged, this, [this]() {
            if (!mChoosing) {
                restart();
            }
        });
    }
    if (mTree && mTree->model()) {
        QAbstractItemModel *model = mTree->model();
        connect(model, &QAbstractItemModel::rowsRemoved, this, &FolderColumns::prune);
        connect(model, &QAbstractItemModel::layoutChanged, this, &FolderColumns::prune);
        connect(model, &QAbstractItemModel::modelReset, this, &FolderColumns::restart);
        connect(model, &QAbstractItemModel::dataChanged, this, &FolderColumns::updatePath);
        // Subfolders that arrive later open their column.
        connect(model, &QAbstractItemModel::rowsInserted, this, [this](const QModelIndex &parent) {
            if (!mOn || !parent.isValid() || parent != QModelIndex(mChosen)) {
                return;
            }
            // The column after the chosen folder's own: none yet, so it opens.
            const int level = static_cast<int>(mRoots.indexOf(QPersistentModelIndex(parent.parent()))) + 1;
            if (mColumns.size() == level) {
                openAfter(level, parent);
            }
        });
    }
    updateVisibility();
}

FolderColumns::~FolderColumns() = default;

void FolderColumns::setOn(bool on)
{
    if (mOn == on) {
        return;
    }
    mOn = on;
    if (mOn) {
        restart();
    } else {
        openAfter(0, {});
    }
}

bool FolderColumns::isOn() const
{
    return mOn;
}

int FolderColumns::levels() const
{
    return static_cast<int>(mColumns.size());
}

QListView *FolderColumns::column(int level) const
{
    return mColumns.value(level);
}

QString FolderColumns::path() const
{
    QStringList names;
    for (QModelIndex index = mChosen; index.isValid(); index = index.parent()) {
        names.prepend(index.data(Qt::DisplayRole).toString());
    }
    return names.join(u" › "_s);
}

void FolderColumns::restart()
{
    if (!mOn || !mTree) {
        openAfter(0, {});
        return;
    }
    const QModelIndex current = mTree->currentIndex();
    mChosen = current;
    openAfter(0, current);
}

void FolderColumns::openAfter(int kept, const QModelIndex &parent)
{
    // Columns after the chosen folder belong to another branch now.
    while (mColumns.size() > kept) {
        QListView *view = mColumns.takeLast();
        mRoots.removeLast();
        view->hide();
        view->deleteLater();
    }
    QAbstractItemModel *model = mTree ? mTree->model() : nullptr;
    if (mOn && model && parent.isValid() && model->hasChildren(parent) && model->rowCount(parent) > 0) {
        auto view = new QListView(mStrip);
        const int level = static_cast<int>(mColumns.size());
        view->setObjectName(u"folderColumn%1"_s.arg(level));
        view->setAccessibleName(i18nc("@info:whatsthis %1 is a folder", "Subfolders of %1", parent.data(Qt::DisplayRole).toString()));
        view->setModel(model);
        view->setRootIndex(parent);
        view->setSelectionMode(QAbstractItemView::SingleSelection);
        view->setEditTriggers(QAbstractItemView::NoEditTriggers);
        view->setUniformItemSizes(true);
        view->setFixedWidth(fontMetrics().averageCharWidth() * 22);
        connect(view->selectionModel(), &QItemSelectionModel::currentChanged, this, [this, view](const QModelIndex &current) {
            columnChanged(static_cast<int>(mColumns.indexOf(view)), current);
        });
        mStripLayout->insertWidget(level, view);
        mColumns.append(view);
        mRoots.append(QPersistentModelIndex(parent));
        view->show();
    }
    updatePath();
    updateVisibility();
    Q_EMIT levelsChanged(levels());
}

void FolderColumns::choose(const QModelIndex &index)
{
    if (!mTree || !index.isValid()) {
        return;
    }
    mChosen = index;
    if (mTree->currentIndex() != index) {
        mChoosing = true;
        mTree->selectionModel()->setCurrentIndex(index, QItemSelectionModel::ClearAndSelect);
        mChoosing = false;
    }
    updatePath();
}

void FolderColumns::columnChanged(int level, const QModelIndex &current)
{
    if (level < 0 || !current.isValid()) {
        return;
    }
    choose(current);
    // Its subfolders replace the columns after it.
    openAfter(level + 1, current);
    if (QListView *view = mColumns.value(level)) {
        mScroll->ensureWidgetVisible(view, 0, 0);
    }
}

bool FolderColumns::enter()
{
    if (!mOn || mColumns.isEmpty()) {
        return false;
    }
    QListView *first = mColumns.constFirst();
    first->setFocus(Qt::OtherFocusReason);
    if (!first->currentIndex().isValid()) {
        first->setCurrentIndex(first->model()->index(0, 0, first->rootIndex()));
    } else {
        choose(first->currentIndex());
    }
    mScroll->ensureWidgetVisible(first, 0, 0);
    return true;
}

void FolderColumns::focusChosen()
{
    for (auto it = mColumns.crbegin(); it != mColumns.crend(); ++it) {
        if ((*it)->currentIndex().isValid() && QPersistentModelIndex((*it)->currentIndex()) == mChosen) {
            (*it)->setFocus(Qt::OtherFocusReason);
            mScroll->ensureWidgetVisible(*it, 0, 0);
            return;
        }
    }
    // Nothing chosen in the columns yet: the first one, as from the folder list.
    enter();
}

bool FolderColumns::step(QWidget *target, bool forward)
{
    const int level = static_cast<int>(mColumns.indexOf(qobject_cast<QListView *>(target)));
    if (!mOn || level < 0) {
        return false;
    }
    const int to = forward ? level + 1 : level - 1;
    if (to < 0) {
        // Back to the folder list, on the folder the columns start from.
        if (mRoots.value(0).isValid()) {
            choose(mRoots.value(0));
        }
        return false;
    }
    QListView *view = mColumns.value(to);
    if (!view) {
        // A folder without subfolders: the messages come next.
        return false;
    }
    view->setFocus(Qt::OtherFocusReason);
    if (!view->currentIndex().isValid()) {
        // Entering a column chooses its first folder; one chosen before stays chosen.
        view->setCurrentIndex(view->model()->index(0, 0, view->rootIndex()));
    } else {
        // Its folder is chosen again; the columns after it stay as they were chosen.
        choose(view->currentIndex());
    }
    mScroll->ensureWidgetVisible(view, 0, 0);
    return true;
}

void FolderColumns::prune()
{
    for (int level = 0; level < mRoots.size(); ++level) {
        if (!mRoots.at(level).isValid()) {
            openAfter(level, {});
            return;
        }
    }
    if (!mChosen.isValid() && mTree) {
        mChosen = mTree->currentIndex();
    }
    updatePath();
}

void FolderColumns::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    updatePath();
}

void FolderColumns::updatePath()
{
    const QString text = path();
    const int width = std::max(40, mPath->width());
    mPath->setText(mPath->fontMetrics().elidedText(text, Qt::ElideLeft, width));
    mPath->setToolTip(text);
    mPath->setAccessibleName(i18nc("@info:whatsthis %1 is a folder path", "Folder path: %1", text));
}

void FolderColumns::updateVisibility()
{
    const bool shown = mOn && !mColumns.isEmpty();
    setVisible(shown);
    if (shown) {
        // Room for up to three columns; more slide.
        const int width = mColumns.constFirst()->width() + mStripLayout->spacing();
        setMaximumWidth(width * std::min<int>(3, static_cast<int>(mColumns.size())) + mScroll->verticalScrollBar()->sizeHint().width());
    }
}
} // namespace KMail

#include "moc_foldercolumns.cpp"
