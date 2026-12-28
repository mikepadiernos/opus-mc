/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "featureselector.h"
#include "columnnavigator.h"

#include <KLocalizedString>

#include <QKeyEvent>
#include <QLabel>
#include <QListWidget>
#include <QVBoxLayout>

#include <algorithm>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
namespace
{
constexpr int IdRole = Qt::UserRole + 1;
constexpr int AvailableRole = Qt::UserRole + 2;
constexpr int ReasonRole = Qt::UserRole + 3;
}

FeatureSelector::FeatureSelector(QWidget *parent)
    : QFrame(parent, Qt::Popup)
    , mList(new QListWidget(this))
    , mReason(new QLabel(this))
{
    setObjectName(u"featureSelector"_s);
    setAccessibleName(i18nc("@info:whatsthis", "Choose a feature"));
    setFrameShape(QFrame::StyledPanel);
    auto title = new QLabel(i18nc("@title the keyboard feature selector", "Go To"), this);
    QFont font = title->font();
    font.setBold(true);
    title->setFont(font);
    mList->setObjectName(u"featureSelectorList"_s);
    mList->setAccessibleName(i18nc("@info:whatsthis", "Features"));
    mList->setFrameShape(QFrame::NoFrame);
    mList->setSelectionMode(QAbstractItemView::SingleSelection);
    mList->installEventFilter(this);
    title->setBuddy(mList);
    mReason->setObjectName(u"featureSelectorReason"_s);
    mReason->setWordWrap(true);
    mReason->hide();
    auto hint = new QLabel(i18nc("@info keys of the feature selector", "Enter to switch, Escape to go back"), this);
    hint->setEnabled(false);
    connect(mList, &QListWidget::currentRowChanged, this, &FeatureSelector::updateReason);
    connect(mList, &QListWidget::itemClicked, this, &FeatureSelector::activate);
    auto layout = new QVBoxLayout(this);
    layout->setContentsMargins(6, 6, 6, 6);
    layout->addWidget(title);
    layout->addWidget(mList, 1);
    layout->addWidget(mReason);
    layout->addWidget(hint);
}

FeatureSelector::~FeatureSelector() = default;

void FeatureSelector::open(const QList<Entry> &entries, int current, const QPoint &position, QWidget *returnFocus)
{
    mReturnFocus = returnFocus;
    mChosen = false;
    mList->clear();
    int currentRow = 0;
    for (const Entry &entry : entries) {
        auto item = new QListWidgetItem(entry.icon, entry.name, mList);
        item->setData(IdRole, entry.id);
        item->setData(AvailableRole, entry.available);
        item->setData(ReasonRole, entry.reason);
        if (!entry.available) {
            // Listed, so the order stays the toolbar's, but reads as unavailable.
            item->setForeground(palette().color(QPalette::Disabled, QPalette::Text));
            item->setToolTip(entry.reason);
        }
        if (entry.id == current) {
            currentRow = mList->count() - 1;
        }
    }
    mList->setCurrentRow(currentRow);
    const int rows = mList->count();
    mList->setFixedHeight(rows * mList->sizeHintForRow(0) + 2 * mList->frameWidth() + 4);
    mList->setMinimumWidth(mList->sizeHintForColumn(0) + 24);
    adjustSize();
    move(position);
    show();
    raise();
    mList->setFocus(Qt::PopupFocusReason);
    updateReason();
}

int FeatureSelector::chosenId() const
{
    const QListWidgetItem *item = mList->currentItem();
    return item ? item->data(IdRole).toInt() : -1;
}

void FeatureSelector::updateReason()
{
    const QListWidgetItem *item = mList->currentItem();
    const bool unavailable = item && !item->data(AvailableRole).toBool();
    const QString reason = item ? item->data(ReasonRole).toString() : QString();
    mReason->setText(unavailable ? (reason.isEmpty() ? i18nc("@info", "This feature is not available.") : reason) : QString());
    mReason->setVisible(unavailable);
    if (isVisible()) {
        adjustSize();
    }
}

void FeatureSelector::activate()
{
    const QListWidgetItem *item = mList->currentItem();
    if (!item || !item->data(AvailableRole).toBool()) {
        updateReason();
        return;
    }
    mChosen = true;
    hide();
    Q_EMIT chosen(item->data(IdRole).toInt());
}

void FeatureSelector::dismiss()
{
    hide();
}

void FeatureSelector::hideEvent(QHideEvent *event)
{
    QFrame::hideEvent(event);
    if (!mChosen) {
        // Closed without switching, also by clicking elsewhere: focus goes back.
        if (mReturnFocus) {
            mReturnFocus->setFocus(Qt::PopupFocusReason);
        }
        Q_EMIT dismissed();
    }
    mChosen = true;
}

bool FeatureSelector::eventFilter(QObject *watched, QEvent *event)
{
    if (watched != mList || (event->type() != QEvent::KeyPress && event->type() != QEvent::ShortcutOverride)) {
        return QFrame::eventFilter(watched, event);
    }
    const auto key = static_cast<QKeyEvent *>(event);
    if ((key->modifiers() & ~Qt::KeypadModifier) != Qt::NoModifier) {
        return QFrame::eventFilter(watched, event);
    }
    // The navigation letters, h, j, k, and l unless chosen otherwise (#560).
    const ColumnNavigator::Move letter = ColumnNavigator::letterMove(key->key(), key->modifiers());
    if (event->type() == QEvent::ShortcutOverride) {
        // The selector's letters are its own, never single-key shortcuts.
        if (letter != ColumnNavigator::Move::None) {
            event->accept();
            return true;
        }
        return QFrame::eventFilter(watched, event);
    }
    switch (letter) {
    case ColumnNavigator::Move::Down:
        mList->setCurrentRow(std::min(mList->currentRow() + 1, mList->count() - 1));
        return true;
    case ColumnNavigator::Move::Up:
        mList->setCurrentRow(std::max(mList->currentRow() - 1, 0));
        return true;
    case ColumnNavigator::Move::Next:
        dismiss();
        return true;
    case ColumnNavigator::Move::Previous:
        // Already the leftmost place: nothing further to go back to.
        return true;
    case ColumnNavigator::Move::None:
        break;
    }
    switch (key->key()) {
    case Qt::Key_Return:
    case Qt::Key_Enter:
        activate();
        return true;
    case Qt::Key_Escape:
    case Qt::Key_Right:
        dismiss();
        return true;
    case Qt::Key_Left:
        // Already the leftmost place: nothing further to go back to.
        return true;
    default:
        break;
    }
    return QFrame::eventFilter(watched, event);
}
} // namespace KMail

#include "moc_featureselector.cpp"
