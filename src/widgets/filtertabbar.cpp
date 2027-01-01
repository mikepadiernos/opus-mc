/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "filtertabbar.h"
#include "../accounts/accountcolors.h"
#include "statusfilteractions.h"

#include <KConfigGroup>
#include <KLocalizedString>

#include <QAction>
#include <QActionGroup>
#include <QContextMenuEvent>
#include <QGuiApplication>
#include <QIcon>
#include <QInputDialog>
#include <QKeyEvent>
#include <QLineEdit>
#include <QMenu>
#include <QMouseEvent>
#include <QPaintEvent>
#include <QPainter>
#include <QSet>
#include <QStyle>
#include <QStyleHints>
#include <QTimer>
#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
#include <QAccessibilityHints>
#endif

#include <algorithm>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
namespace
{
constexpr auto onKey = "Visible";
constexpr auto placementKey = "Placement";
constexpr auto showLabelsKey = "ShowLabels";
// The tabs as parallel lists; each tab's statuses are joined with commas.
constexpr auto namesKey = "TabNames";
constexpr auto iconsKey = "TabIcons";
constexpr auto statusesKey = "TabStatuses";
constexpr auto searchesKey = "TabSearches";
// Each tab's color as #rrggbb, or empty for none.
constexpr auto colorsKey = "TabColors";
// messagelib's name for the search field in its row.
constexpr auto searchFieldName = "quicksearch"_L1;
constexpr auto savedTabIcon = "view-filter-symbolic"_L1;

// The color stripe: its distance from the tab's leading edge, its width, and the room added on each side of a colored
// tab so the stripe never covers the icon.
constexpr int stripeMargin = 3;
constexpr int stripeWidth = 3;
constexpr int outlinedStripeWidth = 5;
constexpr int stripeRoom = 5;
// WCAG's minimum contrast for parts of the interface other than text.
constexpr double minimumStripeContrast = 3.0;

QSet<QString> setOf(const QStringList &list)
{
    return {list.cbegin(), list.cend()};
}

QColor colorOf(const QVariant &data)
{
    return data.canConvert<QColor>() ? data.value<QColor>() : QColor();
}
}

QList<FilterTabBar::Tab> FilterTabBar::defaultTabs()
{
    return {
        {i18nc("@title:tab filter tab showing every message", "All"), u"mail-message-symbolic"_s, {}, {}, {}},
        {i18nc("@title:tab filter tab", "Unread"), u"mail-unread-symbolic"_s, {u"messagelist_status_unread"_s}, {}, {}},
        {i18nc("@title:tab filter tab for important messages", "Flagged"), u"mail-mark-important-symbolic"_s, {u"messagelist_status_important"_s}, {}, {}},
        {i18nc("@title:tab filter tab", "With Attachments"), u"mail-attachment-symbolic"_s, {u"messagelist_status_has_attachment"_s}, {}, {}},
    };
}

FilterTabBar::FilterTabBar(StatusFilterActions *filters, QWidget *parent)
    : QTabBar(parent)
    , mFilters(filters)
{
    setObjectName(u"filterTabs"_s);
    setAccessibleName(i18nc("@info:whatsthis", "Filter tabs"));
    setDocumentMode(true);
    setExpanding(false);
    setUsesScrollButtons(true);
    setDrawBase(false);
    setMovable(true);
    setTabs(defaultTabs());
    setPlacement(mPlacement);
    connect(this, &QTabBar::currentChanged, this, [this](int index) {
        // Moving tabs, as when the chosen one is dragged, emits currentChanged() for its new place right after
        // tabMoved(): the same tab, in another place, which changes no filter.
        if (mMoving) {
            // Not while All is moved back first: the tabs are not in their final order yet, and the move reports the
            // chosen tab once they are.
            if (!mBusy) {
                Q_EMIT activeTabChanged(index);
            }
            return;
        }
        applyTab(index);
    });
    connect(this, &QTabBar::tabMoved, this, [this](int from, int to) {
        // A press that became a drag moving the tab is not a click on it.
        mPressedChosenTab = -1;
        // The currentChanged() that follows a move, in the same call, is no choice; cleared once the move is done.
        if (!mMoving) {
            mMoving = true;
            QTimer::singleShot(0, this, [this]() {
                mMoving = false;
            });
        }
        if (mBusy) {
            return;
        }
        mTabs.move(from, to);
        // All stays first.
        const int all = static_cast<int>(mTabs.indexOf(defaultTabs().constFirst()));
        if (all > 0) {
            mBusy = true;
            moveTab(all, 0);
            mBusy = false;
            mTabs.move(all, 0);
            // The chosen tab's place once All is first again; Qt does not report it when it ends where it began.
            Q_EMIT activeTabChanged(currentIndex());
        }
        Q_EMIT settingsChanged();
    });
    if (mFilters) {
        connect(mFilters, &StatusFilterActions::changed, this, &FilterTabBar::followFilters);
    }
#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
    if (qobject_cast<QGuiApplication *>(QCoreApplication::instance())) {
        connect(QGuiApplication::styleHints()->accessibility(), &QAccessibilityHints::contrastPreferenceChanged, this, [this]() {
            update();
        });
    }
#endif
    followFilters();
    setVisible(mOn);
}

FilterTabBar::~FilterTabBar() = default;

void FilterTabBar::setSearchRow(QWidget *searchRow)
{
    disconnect(mSearchConnection);
    mSearchField = searchRow ? searchRow->findChild<QLineEdit *>(searchFieldName) : nullptr;
    if (mSearchField) {
        mSearchConnection = connect(mSearchField, &QLineEdit::textChanged, this, &FilterTabBar::followFilters);
    }
    followFilters();
}

QString FilterTabBar::currentSearch() const
{
    return mSearchField ? mSearchField->text().trimmed() : QString();
}

QList<FilterTabBar::Tab> FilterTabBar::tabs() const
{
    return mTabs;
}

void FilterTabBar::setTabs(const QList<Tab> &tabs)
{
    const Tab all = defaultTabs().constFirst();
    QList<Tab> ordered{all};
    for (const Tab &tab : tabs) {
        // All is All whatever its color; it has none.
        Tab plain = tab;
        plain.color = QColor();
        if (!(plain == all) && !tab.name.isEmpty()) {
            ordered.append(tab);
        }
    }
    mTabs = ordered;
    rebuild(0);
}

void FilterTabBar::rebuild(int current)
{
    mBusy = true;
    while (count() > 0) {
        removeTab(0);
    }
    for (const Tab &tab : std::as_const(mTabs)) {
        const int index = addTab(QIcon::fromTheme(tab.iconName), tab.name);
        // Kept with the tab, so the color moves along while a tab is dragged.
        setTabData(index, tab.color.isValid() ? QVariant(tab.color) : QVariant());
    }
    applyLabels();
    setCurrentIndex(std::clamp(current, 0, static_cast<int>(mTabs.size()) - 1));
    mBusy = false;
    followFilters();
    Q_EMIT activeTabChanged(currentIndex());
}

int FilterTabBar::saveCurrentAsTab(const QString &name)
{
    const QString trimmed = name.trimmed();
    if (trimmed.isEmpty()) {
        return -1;
    }
    mTabs.append({trimmed, QString(savedTabIcon), mFilters ? mFilters->checkedNames() : QStringList(), currentSearch(), {}});
    rebuild(static_cast<int>(mTabs.size()) - 1);
    Q_EMIT settingsChanged();
    return static_cast<int>(mTabs.size()) - 1;
}

bool FilterTabBar::renameTab(int index, const QString &name)
{
    const QString trimmed = name.trimmed();
    if (index <= 0 || index >= mTabs.size() || trimmed.isEmpty() || mTabs.at(index).name == trimmed) {
        return false;
    }
    const QString before = mTabs.at(index).name;
    mTabs[index].name = trimmed;
    applyLabels();
    Q_EMIT tabRenamed(before, trimmed);
    Q_EMIT settingsChanged();
    return true;
}

bool FilterTabBar::closeTab(int index)
{
    if (index <= 0 || index >= mTabs.size()) {
        return false;
    }
    mTabs.removeAt(index);
    // Closing removes the tab, not its filter: the list stays as it is.
    rebuild(std::min(currentIndex(), static_cast<int>(mTabs.size()) - 1));
    Q_EMIT settingsChanged();
    return true;
}

bool FilterTabBar::setTabColor(int index, const QColor &color)
{
    if (index <= 0 || index >= mTabs.size()) {
        return false;
    }
    const QColor value = color.isValid() ? color.toRgb() : QColor();
    if (mTabs.at(index).color == value) {
        return false;
    }
    mTabs[index].color = value;
    setTabData(index, value.isValid() ? QVariant(value) : QVariant());
    // Setting the labels again lays the tabs out again, with room for the stripe or without it.
    applyLabels();
    update();
    Q_EMIT settingsChanged();
    return true;
}

void FilterTabBar::restoreDefaultTabs()
{
    setTabs(defaultTabs());
    Q_EMIT settingsChanged();
}

int FilterTabBar::indexOfTab(const QString &name) const
{
    for (int i = 0; i < mTabs.size(); ++i) {
        if (mTabs.at(i).name == name) {
            return i;
        }
    }
    return -1;
}

void FilterTabBar::restoreTab(int index)
{
    mRestoring = true;
    chooseTab(index);
    mRestoring = false;
}

void FilterTabBar::chooseTab(int index)
{
    if (index < 0 || index >= mTabs.size()) {
        return;
    }
    if (index == currentIndex()) {
        applyTab(index);
    } else {
        setCurrentIndex(index);
    }
}

void FilterTabBar::chooseNextTab()
{
    if (count() > 0) {
        chooseTab((currentIndex() + 1) % count());
    }
}

void FilterTabBar::choosePreviousTab()
{
    if (count() > 0) {
        chooseTab((currentIndex() - 1 + count()) % count());
    }
}

QString FilterTabBar::unavailableReason(int index) const
{
    if (index < 0 || index >= mTabs.size()) {
        return {};
    }
    const Tab &tab = mTabs.at(index);
    if (!tab.search.isEmpty() && (!mSearchField || !mSearchField->isEnabled())) {
        return i18nc("@info:status why a filter tab cannot be used", "the search field is not available here");
    }
    const QList<QAction *> actions = mFilters ? mFilters->actions() : QList<QAction *>();
    for (const QString &status : tab.statuses) {
        const auto found = std::find_if(actions.cbegin(), actions.cend(), [&status](const QAction *action) {
            return action->objectName() == status;
        });
        if (found == actions.cend() || !(*found)->isEnabled()) {
            return i18nc("@info:status why a filter tab cannot be used", "its status filters are not available here");
        }
    }
    return {};
}

bool FilterTabBar::isOn() const
{
    return mOn;
}

void FilterTabBar::setOn(bool on)
{
    mOn = on;
    setVisible(on);
    if (on) {
        followFilters();
    }
}

FilterTabBar::Placement FilterTabBar::placement() const
{
    return mPlacement;
}

void FilterTabBar::setPlacement(Placement placement)
{
    mPlacement = placement;
    setShape(placement == Placement::Below ? QTabBar::RoundedSouth : QTabBar::RoundedNorth);
}

bool FilterTabBar::showLabels() const
{
    return mShowLabels;
}

void FilterTabBar::setShowLabels(bool show)
{
    mShowLabels = show;
    applyLabels();
}

void FilterTabBar::applyLabels()
{
    for (int i = 0; i < mTabs.size() && i < count(); ++i) {
        setTabText(i, mShowLabels ? mTabs.at(i).name : QString());
        // Without labels, the name stays available to read and to hover.
        setTabToolTip(i, mTabs.at(i).name);
#if QT_CONFIG(accessibility)
        setAccessibleTabName(i, mTabs.at(i).name);
#endif
    }
}

bool FilterTabBar::highContrast() const
{
    return mHighContrastOverride ? *mHighContrastOverride : AccountColors::systemHighContrast();
}

void FilterTabBar::setHighContrastOverride(std::optional<bool> highContrast)
{
    mHighContrastOverride = highContrast;
    update();
}

bool FilterTabBar::outlinesColor(const QColor &color) const
{
    return highContrast() || AccountColors::contrastRatio(color, palette().color(QPalette::Window)) < minimumStripeContrast;
}

QRect FilterTabBar::colorStripeRect(int index) const
{
    const QColor color = colorOf(tabData(index));
    if (!color.isValid()) {
        return {};
    }
    const QRect tab = tabRect(index);
    const int inset = std::max(4, tab.height() / 5);
    const QRect stripe(tab.left() + stripeMargin, tab.top() + inset, outlinesColor(color) ? outlinedStripeWidth : stripeWidth, tab.height() - 2 * inset);
    // At the leading edge, also from right to left.
    return QStyle::visualRect(layoutDirection(), tab, stripe);
}

QSize FilterTabBar::tabSizeHint(int index) const
{
    QSize size = QTabBar::tabSizeHint(index);
    if (colorOf(tabData(index)).isValid()) {
        // On both sides, so the icon and label stay centered.
        size.rwidth() += 2 * stripeRoom;
    }
    return size;
}

void FilterTabBar::paintEvent(QPaintEvent *event)
{
    QTabBar::paintEvent(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    for (int i = 0; i < count(); ++i) {
        const QRect stripe = colorStripeRect(i);
        if (stripe.isEmpty() || !stripe.intersects(event->rect())) {
            continue;
        }
        const QColor color = colorOf(tabData(i));
        painter.setBrush(color);
        if (outlinesColor(color)) {
            painter.setPen(QPen(palette().color(QPalette::WindowText), 1));
            painter.drawRoundedRect(QRectF(stripe).adjusted(0.5, 0.5, -0.5, -0.5), 1.5, 1.5);
        } else {
            painter.setPen(Qt::NoPen);
            painter.drawRoundedRect(QRectF(stripe), 1.5, 1.5);
        }
    }
}

void FilterTabBar::keyPressEvent(QKeyEvent *event)
{
    // Left and Right step between tabs as in any tab bar; Home and End go to the first and last.
    if (event->modifiers() == Qt::NoModifier && (event->key() == Qt::Key_Home || event->key() == Qt::Key_End)) {
        chooseTab(event->key() == Qt::Key_Home ? 0 : count() - 1);
        event->accept();
        return;
    }
    QTabBar::keyPressEvent(event);
}

void FilterTabBar::load(const KConfigGroup &group)
{
    setPlacement(group.readEntry(placementKey, QString()) == "Above"_L1 ? Placement::Above : Placement::Below);
    if (group.hasKey(namesKey)) {
        const QStringList names = group.readEntry(namesKey, QStringList());
        const QStringList icons = group.readEntry(iconsKey, QStringList());
        const QStringList statuses = group.readEntry(statusesKey, QStringList());
        const QStringList searches = group.readEntry(searchesKey, QStringList());
        const QStringList colors = group.readEntry(colorsKey, QStringList());
        QList<Tab> tabs;
        for (int i = 0; i < names.size(); ++i) {
            const QColor color = QColor::fromString(colors.value(i));
            tabs.append({names.at(i),
                         icons.value(i, QString(savedTabIcon)),
                         statuses.value(i).split(u',', Qt::SkipEmptyParts),
                         searches.value(i),
                         color.isValid() ? color : QColor()});
        }
        setTabs(tabs);
    }
    setShowLabels(group.readEntry(showLabelsKey, true));
    setOn(group.readEntry(onKey, false));
}

void FilterTabBar::save(KConfigGroup &group) const
{
    group.writeEntry(onKey, mOn);
    group.writeEntry(placementKey, mPlacement == Placement::Above ? u"Above"_s : u"Below"_s);
    group.writeEntry(showLabelsKey, mShowLabels);
    QStringList names;
    QStringList icons;
    QStringList statuses;
    QStringList searches;
    QStringList colors;
    for (const Tab &tab : mTabs) {
        names.append(tab.name);
        icons.append(tab.iconName);
        statuses.append(tab.statuses.join(u','));
        searches.append(tab.search);
        colors.append(tab.color.isValid() ? tab.color.name(QColor::HexRgb) : QString());
    }
    group.writeEntry(namesKey, names);
    group.writeEntry(iconsKey, icons);
    group.writeEntry(statusesKey, statuses);
    group.writeEntry(searchesKey, searches);
    group.writeEntry(colorsKey, colors);
}

void FilterTabBar::applyTab(int index)
{
    if (mBusy || index < 0 || index >= mTabs.size()) {
        return;
    }
    const Tab &tab = mTabs.at(index);
    mBusy = true;
    // The search first: messagelib clears the status filters with an emptied search.
    if (mSearchField && mSearchField->text().trimmed() != tab.search) {
        mSearchField->setText(tab.search);
    }
    if (mFilters) {
        mFilters->setCheckedNames(tab.statuses);
    }
    mBusy = false;
    Q_EMIT activeTabChanged(index);
    if (!mRestoring) {
        Q_EMIT tabApplied(index);
    }
}

void FilterTabBar::followFilters()
{
    if (mBusy || !mFilters) {
        return;
    }
    const QSet<QString> active = setOf(mFilters->checkedNames());
    const QString search = currentSearch();
    const auto matches = [this, &active, &search](int i) {
        return setOf(mTabs.at(i).statuses) == active && mTabs.at(i).search == search;
    };
    // The chosen tab stays chosen while it matches, also when an earlier tab has the same filter.
    if (currentIndex() >= 0 && currentIndex() < mTabs.size() && matches(currentIndex())) {
        return;
    }
    for (int i = 0; i < mTabs.size(); ++i) {
        if (matches(i)) {
            mBusy = true;
            setCurrentIndex(i);
            mBusy = false;
            Q_EMIT activeTabChanged(i);
            return;
        }
    }
    // A search or filters no tab has leave the current tab chosen.
}

void FilterTabBar::askSaveAsTab()
{
    bool ok = false;
    const QString suggested = currentSearch().isEmpty() ? i18nc("@item default name of a saved filter tab", "Filter") : currentSearch();
    const QString name = QInputDialog::getText(this,
                                               i18nc("@title:window", "Save as Tab"),
                                               i18nc("@label:textbox", "Name of the tab for the current search and filters:"),
                                               QLineEdit::Normal,
                                               suggested,
                                               &ok);
    if (ok) {
        saveCurrentAsTab(name);
    }
}

void FilterTabBar::fillColorMenu(QMenu *menu, int index)
{
    QMenu *colors = menu->addMenu(QIcon::fromTheme(u"color-management-symbolic"_s), i18nc("@action:inmenu", "Tab Color"));
    auto group = new QActionGroup(colors);
    const QColor current = mTabs.at(index).color;
    QAction *none = colors->addAction(i18nc("@item:inmenu filter tab color: no color", "None"), this, [this, index]() {
        setTabColor(index, QColor());
    });
    none->setCheckable(true);
    none->setChecked(!current.isValid());
    group->addAction(none);
    colors->addSeparator();
    const QList<AccountColors::NamedColor> choices = AccountColors::palette();
    for (const AccountColors::NamedColor &choice : choices) {
        QAction *action = colors->addAction(AccountColors::swatch(choice.color), choice.name, this, [this, index, value = choice.color]() {
            setTabColor(index, value);
        });
        action->setCheckable(true);
        action->setChecked(current.isValid() && current == choice.color.toRgb());
        group->addAction(action);
    }
}

void FilterTabBar::fillMenu(QMenu *menu, int index)
{
    menu->addAction(QIcon::fromTheme(u"tab-new-symbolic"_s), i18nc("@action:inmenu", "Save Current Filter as Tab…"), this, &FilterTabBar::askSaveAsTab);
    if (index > 0 && index < mTabs.size()) {
        menu->addAction(QIcon::fromTheme(u"edit-rename-symbolic"_s), i18nc("@action:inmenu", "Rename Tab…"), this, [this, index]() {
            bool ok = false;
            const QString name = QInputDialog::getText(this,
                                                       i18nc("@title:window", "Rename Tab"),
                                                       i18nc("@label:textbox", "Name:"),
                                                       QLineEdit::Normal,
                                                       mTabs.at(index).name,
                                                       &ok);
            if (ok) {
                renameTab(index, name);
            }
        });
        fillColorMenu(menu, index);
        menu->addAction(QIcon::fromTheme(u"tab-close-symbolic"_s), i18nc("@action:inmenu", "Close Tab"), this, [this, index]() {
            closeTab(index);
        });
    }
    menu->addAction(QIcon::fromTheme(u"edit-reset-symbolic"_s), i18nc("@action:inmenu", "Restore Default Tabs"), this, &FilterTabBar::restoreDefaultTabs);
    menu->addSeparator();
    auto group = new QActionGroup(menu);
    const auto addPlacement = [this, menu, group](const QString &text, Placement value) {
        QAction *action = menu->addAction(text);
        action->setCheckable(true);
        action->setChecked(mPlacement == value);
        group->addAction(action);
        connect(action, &QAction::triggered, this, [this, value]() {
            setPlacement(value);
            Q_EMIT settingsChanged();
        });
    };
    addPlacement(i18nc("@action:inmenu filter tabs position", "Above the Message List"), Placement::Above);
    addPlacement(i18nc("@action:inmenu filter tabs position", "Below the Message List"), Placement::Below);
    menu->addSeparator();
    QAction *labels = menu->addAction(i18nc("@action:inmenu", "Show Labels"));
    labels->setCheckable(true);
    labels->setChecked(mShowLabels);
    connect(labels, &QAction::toggled, this, [this](bool checked) {
        setShowLabels(checked);
        Q_EMIT settingsChanged();
    });
    // Showing and hiding is in the View menu and Settings only, the setting's two places.
}

void FilterTabBar::changeAppearance(Placement placement, bool showLabels)
{
    if (placement == mPlacement && showLabels == mShowLabels) {
        return;
    }
    setPlacement(placement);
    setShowLabels(showLabels);
    Q_EMIT settingsChanged();
}

void FilterTabBar::mousePressEvent(QMouseEvent *event)
{
    // A left click on the tab already chosen changes no current tab, so currentChanged() does not apply it; it is still
    // the user's choice, as when All is clicked to clear the filters. It is applied once the click completes, on the
    // release, unless the press became a drag that moved the tab. A click on another tab is applied by
    // currentChanged(), and other buttons, such as the right one for the tab's menu, apply nothing.
    const int index = event->button() == Qt::LeftButton ? tabAt(event->position().toPoint()) : -1;
    mPressedChosenTab = index >= 0 && index == currentIndex() ? index : -1;
    QTabBar::mousePressEvent(event);
}

void FilterTabBar::mouseReleaseEvent(QMouseEvent *event)
{
    const int pressed = mPressedChosenTab;
    mPressedChosenTab = -1;
    QTabBar::mouseReleaseEvent(event);
    if (event->button() == Qt::LeftButton && pressed >= 0 && pressed == currentIndex() && tabAt(event->position().toPoint()) == pressed) {
        applyTab(pressed);
    }
}

void FilterTabBar::contextMenuEvent(QContextMenuEvent *event)
{
    QMenu menu(this);
    fillMenu(&menu, tabAt(event->pos()));
    menu.exec(event->globalPos());
}
} // namespace KMail

#include "moc_filtertabbar.cpp"
