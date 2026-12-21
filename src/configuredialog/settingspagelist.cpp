/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "settingspagelist.h"
#include "../widgets/iconnormalizationstyle.h"

#include <KConfigGroup>
#include <KLocalizedString>
#include <KPageView>
#include <KSharedConfig>
#include <QActionGroup>
#include <QApplication>
#include <QContextMenuEvent>
#include <QHelpEvent>
#include <QListView>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QScrollBar>
#include <QStyledItemDelegate>
#include <QTimer>
#include <QToolTip>

#include <algorithm>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
namespace
{
constexpr auto configGroupName = "Settings Page List"_L1;
constexpr auto iconSizeKey = "IconSize"_L1;
constexpr auto showLabelsKey = "ShowLabels"_L1;
constexpr auto classicKey = "Classic"_L1;

KConfigGroup configGroup()
{
    return KSharedConfig::openConfig()->group(configGroupName);
}
} // namespace

/**
 * Draws a settings page as a symbolic icon at the chosen size, with its name
 * beside the icon or, without labels, as a tooltip.
 */
class SettingsPageDelegate final : public QStyledItemDelegate
{
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    int iconSize = SettingsPageList::defaultIconSize;
    bool showLabels = SettingsPageList::defaultShowLabels;

    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override
    {
        QStyleOptionViewItem opt(option);
        initStyleOption(&opt, index);
        QStyle *style = opt.widget ? opt.widget->style() : QApplication::style();
        if (showLabels) {
            style->drawControl(QStyle::CE_ItemViewItem, &opt, painter, opt.widget);
            return;
        }
        // Draw the background, selection, and focus without text, then the
        // icon centred in the row.
        const QIcon icon = opt.icon;
        opt.icon = QIcon();
        opt.text.clear();
        opt.features &= ~(QStyleOptionViewItem::HasDisplay | QStyleOptionViewItem::HasDecoration);
        style->drawControl(QStyle::CE_ItemViewItem, &opt, painter, opt.widget);
        const QRect iconRect = QStyle::alignedRect(opt.direction, Qt::AlignCenter, QSize(iconSize, iconSize), opt.rect);
        KMail::IconNormalizationStyle::iconFor(icon, opt.widget).paint(painter, iconRect, Qt::AlignCenter, iconMode(opt));
    }

    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override
    {
        const int padding = option.fontMetrics.height() / 2;
        QSize size = showLabels ? QStyledItemDelegate::sizeHint(option, index) : QSize(iconSize, iconSize);
        size += QSize(2 * padding, 2 * padding);
        // The search field above the list takes the list's width, so an
        // icon-only list keeps enough room to type a query.
        size.setWidth(std::max(size.width(), 14 * option.fontMetrics.averageCharWidth()));
        return size;
    }

    bool helpEvent(QHelpEvent *event, QAbstractItemView *view, const QStyleOptionViewItem &option, const QModelIndex &index) override
    {
        if (event->type() == QEvent::ToolTip && !showLabels && index.isValid()) {
            QToolTip::showText(event->globalPos(), index.data(Qt::DisplayRole).toString(), view);
            return true;
        }
        return QStyledItemDelegate::helpEvent(event, view, option, index);
    }

protected:
    void initStyleOption(QStyleOptionViewItem *option, const QModelIndex &index) const override
    {
        QStyledItemDelegate::initStyleOption(option, index);
        const QIcon source = index.data(Qt::DecorationRole).value<QIcon>();
        // Icons without a theme name, such as one with a warning overlay, are
        // drawn as they are; tests guard that every page icon has a symbolic
        // variant.
        if (!source.name().isEmpty()) {
            const QIcon symbolic = QIcon::fromTheme(SettingsPageList::symbolicIconName(source.name()));
            option->icon = symbolic.isNull() ? source : symbolic;
        }
        option->features |= QStyleOptionViewItem::HasDecoration;
        option->decorationSize = QSize(iconSize, iconSize);
        option->decorationPosition = QStyleOptionViewItem::Left;
        option->displayAlignment = Qt::AlignLeading | Qt::AlignVCenter;
    }

private:
    static QIcon::Mode iconMode(const QStyleOptionViewItem &option)
    {
        if (!(option.state & QStyle::State_Enabled)) {
            return QIcon::Disabled;
        }
        return (option.state & QStyle::State_Selected) && (option.state & QStyle::State_Active) ? QIcon::Selected : QIcon::Normal;
    }
};

SettingsPageList::SettingsPageList(KPageView *pageView, QObject *parent)
    : QObject(parent)
    , mPageView(pageView)
    , mView(pageView->findChild<QListView *>(QString(), Qt::FindDirectChildrenOnly))
{
    if (!mView) {
        return;
    }
    // Kept for the Classic choice; the page view owns the inherited delegate.
    mClassicDelegate = pageView->itemDelegate();
    mClassicIconSize = mView->iconSize();
    KMail::IconNormalizer::setArea(mView, KMail::IconNormalizer::Area::SettingsList);
    mDelegate = new SettingsPageDelegate(this);
    mView->installEventFilter(this);
    mView->viewport()->installEventFilter(this);
    reload();
}

SettingsPageList::~SettingsPageList() = default;

QList<int> SettingsPageList::iconSizes()
{
    return {16, 22, 32};
}

int SettingsPageList::savedIconSize()
{
    return configGroup().readEntry(iconSizeKey, defaultIconSize);
}

bool SettingsPageList::savedShowLabels()
{
    return configGroup().readEntry(showLabelsKey, defaultShowLabels);
}

void SettingsPageList::save(int size, bool showLabels)
{
    KConfigGroup group = configGroup();
    if (size == defaultIconSize) {
        group.revertToDefault(iconSizeKey);
    } else {
        group.writeEntry(iconSizeKey, size);
    }
    if (showLabels == defaultShowLabels) {
        group.revertToDefault(showLabelsKey);
    } else {
        group.writeEntry(showLabelsKey, showLabels);
    }
    group.syncNow();
}

bool SettingsPageList::savedClassic()
{
    return configGroup().readEntry(classicKey, defaultClassic);
}

void SettingsPageList::saveClassic(bool classic)
{
    KConfigGroup group = configGroup();
    if (classic == defaultClassic) {
        group.revertToDefault(classicKey);
    } else {
        group.writeEntry(classicKey, classic);
    }
    group.syncNow();
}

QString SettingsPageList::symbolicIconName(const QString &iconName)
{
    if (iconName.endsWith("-symbolic"_L1)) {
        return iconName;
    }
    // Page icons from plugin metadata that have no symbolic variant in Breeze.
    if (iconName == "accessories-text-editor"_L1) {
        return u"document-edit-symbolic"_s;
    }
    if (iconName == "preferences-desktop-theme"_L1) {
        return u"preferences-desktop-theme-global-symbolic"_s;
    }
    return iconName + "-symbolic"_L1;
}

int SettingsPageList::iconSize() const
{
    return mIconSize;
}

bool SettingsPageList::showLabels() const
{
    return mShowLabels;
}

bool SettingsPageList::isClassic() const
{
    return mClassic;
}

void SettingsPageList::setClassic(bool classic)
{
    saveClassic(classic);
    mClassic = classic;
    apply();
}

QAbstractItemView *SettingsPageList::view() const
{
    return mView;
}

void SettingsPageList::setPresentation(int size, bool showLabels)
{
    save(size, showLabels);
    mIconSize = size;
    mShowLabels = showLabels;
    apply();
}

void SettingsPageList::restoreDefaults()
{
    saveClassic(defaultClassic);
    mClassic = defaultClassic;
    setPresentation(defaultIconSize, defaultShowLabels);
}

void SettingsPageList::reload()
{
    mIconSize = savedIconSize();
    mShowLabels = savedShowLabels();
    mClassic = savedClassic();
    apply();
}

QMenu *SettingsPageList::createContextMenu(QWidget *parent)
{
    auto menu = new QMenu(parent);
    menu->addSection(i18nc("@title:menu", "Icon Size"));
    auto sizes = new QActionGroup(menu);
    for (const int size : iconSizes()) {
        const QString text = size == defaultIconSize ? i18nc("@item:inmenu icon size in pixels", "%1 px (default)", size)
                                                     : i18nc("@item:inmenu icon size in pixels", "%1 px", size);
        QAction *action = menu->addAction(text);
        action->setCheckable(true);
        action->setChecked(size == mIconSize);
        action->setEnabled(!mClassic);
        action->setData(size);
        sizes->addAction(action);
        connect(action, &QAction::triggered, this, [this, size]() {
            setPresentation(size, mShowLabels);
        });
    }
    menu->addSeparator();
    QAction *labels = menu->addAction(i18nc("@option:check", "Show Labels"));
    labels->setObjectName(u"settingsShowLabels"_s);
    labels->setCheckable(true);
    labels->setChecked(mShowLabels);
    labels->setEnabled(!mClassic);
    connect(labels, &QAction::toggled, this, [this](bool checked) {
        setPresentation(mIconSize, checked);
    });
    QAction *classic = menu->addAction(i18nc("@option:check", "Classic Page List"));
    classic->setObjectName(u"settingsClassic"_s);
    classic->setToolTip(i18nc("@info:tooltip", "Large full-colour icons with names below them, as in KMail"));
    classic->setCheckable(true);
    classic->setChecked(mClassic);
    connect(classic, &QAction::toggled, this, &SettingsPageList::setClassic);
    menu->addSeparator();
    QAction *restore = menu->addAction(i18nc("@action:inmenu", "Restore Default"));
    restore->setObjectName(u"settingsRestoreDefault"_s);
    restore->setEnabled(mClassic != defaultClassic || mIconSize != defaultIconSize || mShowLabels != defaultShowLabels);
    connect(restore, &QAction::triggered, this, &SettingsPageList::restoreDefaults);
    return menu;
}

bool SettingsPageList::eventFilter(QObject *watched, QEvent *event)
{
    if (!mView) {
        return false;
    }
    switch (event->type()) {
    case QEvent::MouseButtonPress:
    case QEvent::MouseButtonRelease:
    case QEvent::MouseButtonDblClick: {
        // A right-click opens the menu; it must not select, and so open,
        // another page. Consuming the press also stops Qt's own context menu
        // event, so the menu opens here.
        auto mouseEvent = static_cast<QMouseEvent *>(event);
        if (watched != mView->viewport() || mouseEvent->button() != Qt::RightButton) {
            break;
        }
        if (event->type() == QEvent::MouseButtonPress) {
            popupContextMenu(mouseEvent->globalPosition().toPoint());
        }
        return true;
    }
    case QEvent::ContextMenu: {
        // The Menu key; mouse requests were handled on the press.
        auto contextEvent = static_cast<QContextMenuEvent *>(event);
        if (contextEvent->reason() != QContextMenuEvent::Mouse) {
            popupContextMenu(contextEvent->globalPos());
        }
        return true;
    }
    case QEvent::FontChange:
    case QEvent::StyleChange:
        // The list recomputes its width after this filter returns.
        QTimer::singleShot(0, this, &SettingsPageList::updateViewWidth);
        break;
    default:
        break;
    }
    return false;
}

void SettingsPageList::popupContextMenu(const QPoint &globalPos)
{
    QMenu *menu = createContextMenu(mView);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    menu->popup(globalPos);
}

void SettingsPageList::apply()
{
    if (!mView) {
        return;
    }
    if (mClassic) {
        mPageView->setItemDelegate(mClassicDelegate);
        mView->setIconSize(mClassicIconSize);
    } else {
        mDelegate->iconSize = mIconSize;
        mDelegate->showLabels = mShowLabels;
        mPageView->setItemDelegate(mDelegate);
        mView->setIconSize(QSize(mIconSize, mIconSize));
    }
    // Re-query row heights; the model, selection, and hidden search rows are
    // untouched.
    mView->doItemsLayout();
    updateViewWidth();
    mView->viewport()->update();
    Q_EMIT presentationChanged();
}

void SettingsPageList::updateViewWidth()
{
    if (!mView) {
        return;
    }
    // Same width rule as the KPageView list face, from this delegate's sizes.
    mView->setFixedWidth(mView->sizeHintForColumn(0) + mView->verticalScrollBar()->sizeHint().width() + 5);
}
}

#include "moc_settingspagelist.cpp"
