/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "searchfieldaction.h"
#include "messagelisttoolbarlayout.h"

#include <KLocalizedString>

#include <QBoxLayout>
#include <QEvent>
#include <QIcon>
#include <QResizeEvent>
#include <QWidget>

#include <algorithm>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
namespace
{
// Where a row's tab and its place there are remembered, and the tab's row.
constexpr auto homeProperty = "opusmc_search_home";
constexpr auto homeIndexProperty = "opusmc_search_home_index";
constexpr auto rowProperty = "opusmc_search_row";

// Guarded, as either may be deleted first.
QWidget *homeOf(const QWidget *row)
{
    return row ? row->property(homeProperty).value<QPointer<QWidget>>().data() : nullptr;
}
} // namespace

/** Holds the search row in a toolbar, and hands it back before it is destroyed. */
class SearchFieldHost : public QWidget
{
public:
    SearchFieldHost(SearchFieldAction *action, QWidget *parent)
        : QWidget(parent)
        , mAction(action)
    {
        setObjectName(u"searchFieldHost"_s);
        auto layout = new QVBoxLayout(this);
        layout->setContentsMargins({});
        layout->setSpacing(0);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    }

    ~SearchFieldHost() override
    {
        // Runs before QWidget deletes its children, so the row is not deleted with this host.
        if (mAction) {
            mAction->release(this);
        }
    }

    /** Returns the row's preferred size, as high as the row needs at the current width. */
    [[nodiscard]] QSize sizeHint() const override
    {
        return atCurrentWidth(QWidget::sizeHint());
    }

    /** Returns the row's smallest size, as high as the row needs at the current width. */
    [[nodiscard]] QSize minimumSizeHint() const override
    {
        return atCurrentWidth(QWidget::minimumSizeHint());
    }

    SearchFieldAction *mAction;

protected:
    /** Asks the toolbar for a new height when the width changes. */
    void resizeEvent(QResizeEvent *event) override
    {
        QWidget::resizeEvent(event);
        if (event->size().width() != event->oldSize().width() && layout()->hasHeightForWidth()) {
            updateGeometry();
        }
    }

private:
    // QToolBar ignores height for width, so the wrapping search buttons would get the height of their narrowest layout.
    [[nodiscard]] QSize atCurrentWidth(QSize size) const
    {
        if (layout()->hasHeightForWidth()) {
            size.setHeight(layout()->heightForWidth(std::max(width(), size.width())));
        }
        return size;
    }
};

SearchFieldAction::SearchFieldAction(QObject *parent)
    : QWidgetAction(parent)
{
    setObjectName(MessageListToolBarLayout::searchFieldActionName());
    setText(i18nc("@action toolbar item", "Search Field"));
    setIcon(QIcon::fromTheme(u"search-symbolic"_s));
    setToolTip(i18nc("@info:tooltip", "Search the messages of the current folder"));
    mPlaceTimer.setSingleShot(true);
    mPlaceTimer.setInterval(0);
    connect(&mPlaceTimer, &QTimer::timeout, this, &SearchFieldAction::place);
}

SearchFieldAction::~SearchFieldAction()
{
    for (const QPointer<SearchFieldHost> &host : std::as_const(mHosts)) {
        if (host) {
            host->mAction = nullptr;
        }
    }
    if (mRow && homeOf(mRow) && mRow->parentWidget() != homeOf(mRow)) {
        returnHome(mRow);
        mRow->show();
    }
}

QWidget *SearchFieldAction::searchRow() const
{
    return mRow;
}

QWidget *SearchFieldAction::searchRowOf(const QWidget *tab)
{
    return tab ? tab->property(rowProperty).value<QPointer<QWidget>>().data() : nullptr;
}

void SearchFieldAction::setSearchRow(QWidget *row)
{
    if (mRow == row) {
        updatePlacement();
        return;
    }
    if (mRow) {
        // The previous tab gets its own row back, as messagelib laid it out.
        returnHome(mRow);
        mRow->show();
    }
    mRow = row;
    if (row && !homeOf(row) && row->parentWidget()) {
        QWidget *home = row->parentWidget();
        auto layout = qobject_cast<QBoxLayout *>(home->layout());
        row->setProperty(homeProperty, QVariant::fromValue(QPointer<QWidget>(home)));
        row->setProperty(homeIndexProperty, layout ? layout->indexOf(row) : 0);
        home->setProperty(rowProperty, QVariant::fromValue(QPointer<QWidget>(row)));
        // A row still in a toolbar when its tab goes would be left behind.
        connect(home, &QObject::destroyed, row, [row]() {
            row->deleteLater();
        });
    }
    place();
}

void SearchFieldAction::updatePlacement()
{
    mPlaceTimer.start();
}

void SearchFieldAction::placeNow()
{
    mPlaceTimer.stop();
    place();
}

void SearchFieldAction::setShownAtHome(bool shown)
{
    if (mShownAtHome == shown) {
        return;
    }
    mShownAtHome = shown;
    updatePlacement();
}

bool SearchFieldAction::isShownAtHome() const
{
    return mShownAtHome;
}

QWidget *SearchFieldAction::createWidget(QWidget *parent)
{
    auto host = new SearchFieldHost(this, parent);
    host->installEventFilter(this);
    if (parent) {
        parent->installEventFilter(this);
    }
    mHosts.append(host);
    updatePlacement();
    return host;
}

void SearchFieldAction::deleteWidget(QWidget *widget)
{
    if (auto host = static_cast<SearchFieldHost *>(widget); mHosts.contains(host)) {
        release(host);
        host->mAction = nullptr;
    }
    QWidgetAction::deleteWidget(widget);
}

void SearchFieldAction::release(SearchFieldHost *host)
{
    mHosts.removeAll(host);
    mHosts.removeAll(nullptr);
    if (mRow && mRow->parentWidget() == host) {
        returnHome(mRow);
        mRow->setVisible(mHosts.isEmpty() && mShownAtHome);
    }
    updatePlacement();
}

bool SearchFieldAction::eventFilter(QObject *watched, QEvent *event)
{
    switch (event->type()) {
    case QEvent::Show:
    case QEvent::Hide:
    case QEvent::ShowToParent:
    case QEvent::HideToParent:
        updatePlacement();
        break;
    default:
        break;
    }
    return QWidgetAction::eventFilter(watched, event);
}

void SearchFieldAction::place()
{
    mHosts.removeAll(nullptr);
    if (!mRow) {
        return;
    }
    SearchFieldHost *target = nullptr;
    for (const QPointer<SearchFieldHost> &host : std::as_const(mHosts)) {
        // Visible once its window is: its toolbar is not hidden.
        if (host->isVisibleTo(host->window())) {
            target = host;
            break;
        }
    }
    if (target) {
        if (mRow->parentWidget() != target) {
            target->layout()->addWidget(mRow);
        }
        mRow->show();
        return;
    }
    returnHome(mRow);
    // Hidden with its toolbar; with no toolbar holding it, it stays where messagelib put it, unless hidden there too.
    mRow->setVisible(mHosts.isEmpty() && mShownAtHome);
}

void SearchFieldAction::returnHome(QWidget *row)
{
    QWidget *home = homeOf(row);
    if (!row || !home || row->parentWidget() == home) {
        return;
    }
    if (auto layout = qobject_cast<QBoxLayout *>(home->layout())) {
        layout->insertWidget(std::clamp(row->property(homeIndexProperty).toInt(), 0, static_cast<int>(layout->count())), row);
    } else {
        row->setParent(home);
    }
}
} // namespace KMail

#include "moc_searchfieldaction.cpp"
