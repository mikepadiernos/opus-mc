/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "folderaccordion.h"
#include "folderaccordionheader_p.h"
#include "folderaccordionmodel_p.h"

#include <Akonadi/CollectionStatisticsDelegate>
#include <Akonadi/EntityTreeModel>
#include <KConfig>
#include <KConfigGroup>
#include <KLocalizedString>
#include <QAccessible>
#include <QApplication>
#include <QContextMenuEvent>
#include <QHeaderView>
#include <QKeyEvent>
#include <QMenu>
#include <QPointer>
#include <QSignalBlocker>
#include <QTimer>
#include <QToolButton>
#include <QTreeView>
#include <QVBoxLayout>

using namespace KMail;
using namespace Qt::Literals::StringLiterals;

namespace
{
class SectionWidget final : public QWidget
{
public:
    explicit SectionWidget(QWidget *parent)
        : QWidget(parent)
        , toggle(new FolderAccordionButton(this))
        , open(new QToolButton(this))
    {
        setAutoFillBackground(true);
        setBackgroundRole(QPalette::Base);
        auto layout = new QVBoxLayout(this);
        layout->setContentsMargins({});
        layout->setSpacing(0);
        layout->addWidget(toggle);
        open->setObjectName(u"folderAccordionOpen"_s);
        open->setAutoRaise(true);
        open->setIcon(QIcon::fromTheme(u"folder-open"_s));
        open->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        open->setFocusPolicy(Qt::StrongFocus);
        layout->addWidget(open, 0, Qt::AlignLeading);
    }

    FolderAccordionButton *const toggle;
    QToolButton *const open;
    bool hadChildren = false;
};
}

class FolderAccordion::Private
{
public:
    Private(FolderAccordion *owner, QTreeView *tree, const KConfigGroup &group)
        : q(owner)
        , view(tree)
        , config(group)
        , model(new FolderAccordionModel(owner))
        , enabled(config.readEntry("Enabled", true))
        , showLocal(config.readEntry("ShowLocal", true))
        , accountOrder(config.readEntry("AccountOrder", QStringList()))
        , classicHeader(config.readEntry("ClassicHeader", QByteArray()))
        , classicDecorated(view->rootIsDecorated())
        , classicUniformRows(view->uniformRowHeights())
        , classicHeaderHidden(view->header()->isHidden())
    {
    }

    void syncConfig()
    {
        if (!config.config()->syncNow()) {
            qWarning("Could not save folder-list presentation settings");
        }
    }

    void scheduleRefresh()
    {
        if (!refreshPending) {
            refreshPending = true;
            QTimer::singleShot(0, q, [this]() {
                refreshPending = false;
                q->refresh();
            });
        }
    }

    QModelIndex indexForKey(const QString &key) const
    {
        for (int row = 0; row < model->rowCount(); ++row) {
            const auto index = model->index(row, 0);
            if (sectionKey(index) == key) {
                return index;
            }
        }
        return {};
    }

    QStringList accountKeys() const
    {
        QStringList keys;
        for (int row = 0; row < model->rowCount(); ++row) {
            const auto index = model->index(row, 0);
            if (sectionKind(index) == SectionKind::Account) {
                keys.append(sectionKey(index));
            }
        }
        return keys;
    }

    void saveAccountOrder(const QStringList &order)
    {
        auto savedOrder = accountOrder;
        savedOrder.removeDuplicates();
        for (const auto &key : order) {
            if (!savedOrder.contains(key)) {
                savedOrder.append(key);
            }
        }
        // Keep filtered-out or temporarily unavailable accounts in their saved slots.
        qsizetype next = 0;
        for (auto &key : savedOrder) {
            if (order.contains(key)) {
                key = order.at(next++);
            }
        }
        accountOrder = savedOrder;
        config.writeEntry("AccountOrder", accountOrder);
        syncConfig();
        model->updatePresentation(enabled, accountOrder);
        q->refresh();
    }

    void focusSection(const QModelIndex &index)
    {
        if (const auto section = headers.value(sectionKey(index))) {
            view->scrollTo(index);
            section->toggle->setFocus(Qt::TabFocusReason);
        }
    }

    void navigate(const QString &key, int direction)
    {
        const auto index = indexForKey(key);
        if (direction > 0 && view->isExpanded(index) && model->rowCount(index) > 0) {
            view->setCurrentIndex(model->index(0, 0, index));
            view->setFocus(Qt::TabFocusReason);
            return;
        }
        for (int row = index.row() + direction; row >= 0 && row < model->rowCount(); row += direction) {
            if (!view->isRowHidden(row, {})) {
                focusSection(model->index(row, 0));
                return;
            }
        }
    }

    void showMenu(const QString &key, const QPoint &globalPosition)
    {
        const auto index = indexForKey(key);
        QMenu menu(view);
        menu.addAction(i18nc("@action:inmenu", "Open Folder"), view, [this, key]() {
            view->setCurrentIndex(indexForKey(key));
        });
        menu.addAction(i18nc("@action:inmenu", "Folder Actions…"), view, [this, key, globalPosition]() {
            view->setCurrentIndex(indexForKey(key));
            QContextMenuEvent event(QContextMenuEvent::Other, view->viewport()->mapFromGlobal(globalPosition), globalPosition);
            QApplication::sendEvent(view->viewport(), &event);
        });
        if (sectionKind(index) == SectionKind::Account) {
            menu.addSeparator();
            const auto keys = accountKeys();
            auto up = menu.addAction(i18nc("@action:inmenu", "Move Account Up"), q, [this, key]() {
                q->moveAccount(key, -1);
            });
            up->setEnabled(keys.indexOf(key) > 0);
            auto down = menu.addAction(i18nc("@action:inmenu", "Move Account Down"), q, [this, key]() {
                q->moveAccount(key, 1);
            });
            down->setEnabled(keys.indexOf(key) + 1 < keys.size());
        }
        menu.exec(globalPosition);
    }

    void toggleSection(const QString &key, bool expanded)
    {
        config.writeEntry(u"Expanded_"_s + key, expanded);
        syncConfig();
        view->setExpanded(indexForKey(key), expanded);
        QAccessible::State state;
        state.expanded = true;
        state.collapsed = true;
        if (auto section = headers.value(key)) {
            QAccessibleStateChangeEvent event(section->toggle, state);
            QAccessible::updateAccessibility(&event);
        }
        q->refresh();
    }

    SectionWidget *createSection(const QModelIndex &index)
    {
        const QString key = sectionKey(index);
        auto section = new SectionWidget(view->viewport());
        section->toggle->key = key;
        section->toggle->reorderable = sectionKind(index) == SectionKind::Account;
        view->setIndexWidget(index, section);
        QObject::connect(section->toggle, &QToolButton::toggled, q, [this, key](bool expanded) {
            toggleSection(key, expanded);
        });
        QObject::connect(section->toggle, &FolderAccordionButton::navigate, q, [this, key](int direction) {
            navigate(key, direction);
        });
        QObject::connect(section->toggle, &FolderAccordionButton::moveAccount, q, [this, key](int direction) {
            q->moveAccount(key, direction);
        });
        QObject::connect(section->toggle, &FolderAccordionButton::accountDropped, q, [this, key](const QString &source) {
            auto keys = accountKeys();
            if (source != key && keys.contains(source) && keys.contains(key)) {
                keys.removeAll(source);
                keys.insert(keys.indexOf(key), source);
                saveAccountOrder(keys);
            }
        });
        QObject::connect(section->toggle, &QWidget::customContextMenuRequested, q, [this, section, key](const QPoint &position) {
            showMenu(key, section->toggle->mapToGlobal(position));
        });
        QObject::connect(section->open, &QToolButton::clicked, q, [this, key]() {
            view->setCurrentIndex(indexForKey(key));
        });
        return section;
    }

    void installModel()
    {
        auto selection = view->selectionModel();
        const auto current = selection->currentIndex();
        const auto selected = selection->selection();
        const QSignalBlocker viewBlocker(view);
        const QSignalBlocker selectionBlocker(selection);
        model->setSourceModel(view->model());
        view->setModel(model);
        auto generatedSelection = view->selectionModel();
        selection->setModel(model);
        view->setSelectionModel(selection);
        delete generatedSelection;
        selection->select(model->mapSelectionFromSource(selected), QItemSelectionModel::ClearAndSelect);
        selection->setCurrentIndex(model->mapFromSource(current), QItemSelectionModel::NoUpdate);
    }

    void applyViewPresentation()
    {
        if (enabled && !applied && classicHeader.isEmpty()) {
            classicHeader = view->header()->saveState();
            config.writeEntry("ClassicHeader", classicHeader);
            syncConfig();
        }
        model->updatePresentation(enabled, accountOrder);
        if (enabled) {
            view->setRootIsDecorated(false);
            view->setUniformRowHeights(false);
            view->header()->hide();
            for (int column = 1; column < model->columnCount(); ++column) {
                view->setColumnHidden(column, true);
            }
        } else if (applied) {
            view->setRootIsDecorated(classicDecorated);
            view->setUniformRowHeights(classicUniformRows);
            view->header()->restoreState(classicHeader);
            view->header()->setHidden(classicHeaderHidden);
        }
        if (auto delegate = qobject_cast<Akonadi::CollectionStatisticsDelegate *>(view->itemDelegate())) {
            delegate->setUnreadCountShown(view->header()->isSectionHidden(1));
        }
    }

    QWidget *updateSection(const QModelIndex &index, QWidget *previousButton)
    {
        const QString key = sectionKey(index);
        auto section = headers.value(key).data();
        const bool created = !section || view->indexWidget(index) != section;
        if (created) {
            section = createSection(index);
            headers.insert(key, section);
        }
        const bool children = model->hasChildren(index);
        if (children && (created || !section->hadChildren)) {
            view->setExpanded(index, config.readEntry(u"Expanded_"_s + key, sectionKind(index) == SectionKind::Account));
        }
        const bool expanded = children ? view->isExpanded(index) : config.readEntry(u"Expanded_"_s + key, false);
        section->hadChildren = children;
        {
            const QSignalBlocker blocker(section->toggle);
            section->toggle->setChecked(expanded);
        }
        const QString title = index.data(Qt::DisplayRole).toString();
        section->toggle->setText(title);
        section->toggle->setShortcut({});
        section->toggle->setIcon(model->sourceModel()->data(model->mapToSource(index), Qt::DecorationRole).value<QIcon>());
        section->toggle->counts = model->countsText(index);
        section->toggle->setAccessibleName(title + u' ' + section->toggle->counts);
        section->toggle->setToolTip(title + u'\n' + section->toggle->counts);
        section->toggle->update();
        section->open->setText(i18nc("@action:button open the section's mailbox", "Open %1", title));
        section->open->setVisible(!children && expanded);
        model->setSectionHeight(index, section->toggle->sizeHint().height() + (!children && expanded ? section->open->sizeHint().height() : 0));
        if (view->isRowHidden(index.row(), {})) {
            return previousButton;
        }
        QWidget::setTabOrder(previousButton, section->toggle);
        if (!children && expanded) {
            QWidget::setTabOrder(section->toggle, section->open);
            return section->open;
        }
        return section->toggle;
    }

    FolderAccordion *const q;
    QTreeView *const view;
    KConfigGroup config;
    FolderAccordionModel *const model;
    bool enabled;
    bool showLocal;
    QStringList accountOrder;
    QByteArray classicHeader;
    const bool classicDecorated;
    const bool classicUniformRows;
    const bool classicHeaderHidden;
    bool applied = false;
    bool refreshPending = false;
    QHash<QString, QPointer<SectionWidget>> headers;
};

FolderAccordion::FolderAccordion(QTreeView *view, const KConfigGroup &config)
    : QObject(view)
    , d(std::make_unique<Private>(this, view, config))
{
    FolderAccordionButton::installAccessibility();
    d->installModel();
    const auto schedule = [this]() {
        d->scheduleRefresh();
    };
    connect(d->model, &QAbstractItemModel::rowsInserted, this, schedule);
    connect(d->model, &QAbstractItemModel::rowsRemoved, this, schedule);
    connect(d->model, &QAbstractItemModel::modelReset, this, schedule);
    connect(d->model, &QAbstractItemModel::layoutChanged, this, schedule);
    connect(d->model, &QAbstractItemModel::dataChanged, this, schedule);
    // Changes hidden by the folder filter can still affect an account's totals.
    auto source = d->model->sourceModel();
    while (const auto proxy = qobject_cast<QAbstractProxyModel *>(source)) {
        source = proxy->sourceModel();
    }
    connect(source, &QAbstractItemModel::dataChanged, this, schedule);
    connect(source, &QAbstractItemModel::rowsInserted, this, schedule);
    connect(source, &QAbstractItemModel::rowsRemoved, this, schedule);
    const auto expansionChanged = [this](const QModelIndex &index) {
        if (!index.parent().isValid()) {
            d->config.writeEntry(u"Expanded_"_s + sectionKey(index), d->view->isExpanded(index));
            d->syncConfig();
            d->scheduleRefresh();
        }
    };
    connect(view, &QTreeView::expanded, this, expansionChanged);
    connect(view, &QTreeView::collapsed, this, expansionChanged);
    view->installEventFilter(this);
    d->scheduleRefresh();
}

FolderAccordion::~FolderAccordion() = default;

bool FolderAccordion::isEnabled() const
{
    return d->enabled;
}

bool FolderAccordion::localFoldersVisible() const
{
    return d->showLocal;
}

void FolderAccordion::refresh()
{
    d->applyViewPresentation();
    QSet<QString> active;
    QWidget *previousButton = d->view;
    for (int row = 0; row < d->model->rowCount(); ++row) {
        const auto index = d->model->index(row, 0);
        const QString key = sectionKey(index);
        active.insert(key);
        d->view->setRowHidden(row, {}, d->enabled && !d->showLocal && sectionKind(index) == SectionKind::Local);
        d->view->setFirstColumnSpanned(row, {}, d->enabled);
        if (!d->enabled) {
            if (d->view->indexWidget(index)) {
                d->view->setIndexWidget(index, nullptr);
            }
            continue;
        }
        previousButton = d->updateSection(index, previousButton);
    }
    for (auto it = d->headers.begin(); it != d->headers.end();) {
        if (!d->enabled || !active.contains(it.key())) {
            it = d->headers.erase(it);
        } else {
            ++it;
        }
    }
    d->applied = d->enabled;
}

void FolderAccordion::setEnabled(bool enabled)
{
    if (d->enabled == enabled) {
        return;
    }
    if (enabled) {
        d->classicHeader = d->view->header()->saveState();
        d->config.writeEntry("ClassicHeader", d->classicHeader);
    }
    d->enabled = enabled;
    d->config.writeEntry("Enabled", enabled);
    d->syncConfig();
    refresh();
    Q_EMIT enabledChanged(enabled);
}

void FolderAccordion::setLocalFoldersVisible(bool visible)
{
    if (d->showLocal != visible) {
        d->showLocal = visible;
        d->config.writeEntry("ShowLocal", visible);
        d->syncConfig();
        refresh();
        Q_EMIT localFoldersVisibleChanged(visible);
    }
}

bool FolderAccordion::moveAccount(const QString &key, int offset)
{
    auto keys = d->accountKeys();
    const int from = keys.indexOf(key);
    const int to = from + offset;
    if (from < 0 || (offset != -1 && offset != 1) || to < 0 || to >= keys.size()) {
        return false;
    }
    keys.move(from, to);
    d->saveAccountOrder(keys);
    return true;
}

bool FolderAccordion::eventFilter(QObject *watched, QEvent *event)
{
    if (!d->enabled || watched != d->view) {
        return QObject::eventFilter(watched, event);
    }
    if (event->type() == QEvent::FontChange || event->type() == QEvent::StyleChange) {
        d->scheduleRefresh();
    }
    if (event->type() != QEvent::KeyPress) {
        return QObject::eventFilter(watched, event);
    }
    const auto key = static_cast<QKeyEvent *>(event);
    const auto current = d->view->currentIndex();
    if (key->modifiers() != Qt::NoModifier || !current.isValid()) {
        return QObject::eventFilter(watched, event);
    }
    QModelIndex target;
    const int parentKey = d->view->isRightToLeft() ? Qt::Key_Right : Qt::Key_Left;
    if (key->key() == Qt::Key_Up) {
        target = d->view->indexAbove(current);
    } else if (key->key() == Qt::Key_Down) {
        target = d->view->indexBelow(current);
    } else if (key->key() == parentKey && !d->view->isExpanded(current)) {
        target = current.parent();
    } else if (key->key() == Qt::Key_Home) {
        target = d->model->index(0, 0);
    }
    if (target.isValid() && !target.parent().isValid()) {
        d->focusSection(target);
        return true;
    }
    return QObject::eventFilter(watched, event);
}
