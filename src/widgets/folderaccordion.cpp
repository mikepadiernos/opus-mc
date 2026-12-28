/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "folderaccordion.h"
#include "../accounts/accountcolors.h"
#include "folderaccordionheader_p.h"
#include "folderaccordionmodel_p.h"

#include <Akonadi/CollectionStatisticsDelegate>
#include <Akonadi/EntityTreeModel>
#include <Akonadi/EntityTreeView>
#include <Akonadi/Item>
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
#include <QScopedValueRollback>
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
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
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
        , hiddenSections(initialHiddenSections(config))
        , accountOrder(config.readEntry("AccountOrder", QStringList()))
        , classicHeader(config.readEntry("ClassicHeader", QByteArray()))
        , classicDecorated(view->rootIsDecorated())
        , classicUniformRows(view->uniformRowHeights())
        , classicHeaderHidden(view->header()->isHidden())
        , classicFrame(view->frameShape())
        , activeKey(config.readEntry("ActiveSection", QString()))
        , activeInitialized(config.hasKey("ActiveSection"))
        , layout(new QVBoxLayout)
    {
        auto parent = view->parentWidget() ? qobject_cast<QBoxLayout *>(view->parentWidget()->layout()) : nullptr;
        if (!parent || parent->indexOf(view) < 0) {
            qFatal("FolderAccordion requires a tree in a box layout");
        }
        const int position = parent->indexOf(view);
        const int stretch = parent->stretch(position);
        delete parent->takeAt(position);
        parent->insertLayout(position, layout, stretch);
        layout->setContentsMargins({});
        layout->setSpacing(0);
        layout->addWidget(view, 1);
    }

    ~Private()
    {
        for (auto it = headers.cbegin(); it != headers.cend(); ++it) {
            delete it.value().data();
        }
    }

    static QStringList initialHiddenSections(const KConfigGroup &config)
    {
        if (config.hasKey("HiddenSections")) {
            return config.readEntry("HiddenSections", QStringList());
        }
        // Before sections could be hidden individually, only Local could.
        return config.readEntry("ShowLocal", true) ? QStringList() : QStringList{QString::fromLatin1(FolderAccordion::localSectionId)};
    }

    bool shown(const QModelIndex &index) const
    {
        return !hiddenSections.contains(sectionId(index));
    }

    QList<FolderAccordion::Section> currentSections() const
    {
        QList<FolderAccordion::Section> list;
        for (int row = 0; row < model->rowCount(); ++row) {
            const auto index = model->index(row, 0);
            list.append({sectionId(index), title(index), shown(index)});
        }
        return list;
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

    bool focusSection(const QModelIndex &index)
    {
        if (const auto section = headers.value(sectionKey(index))) {
            section->toggle->setFocus(Qt::TabFocusReason);
            return true;
        }
        return false;
    }

    void navigate(const QString &key, int direction, bool enterContents = true)
    {
        const auto index = indexForKey(key);
        if (enterContents && direction > 0 && key == displayedKey && model->rowCount(index) > 0) {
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
        // Above the first header: whatever the feature put above the accordion.
        if (direction < 0) {
            Q_EMIT q->leftTop();
        }
    }

    void askToRename(const QString &key)
    {
        if (renameAccount) {
            renameAccount(accountResource(indexForKey(key)));
        }
    }

    void showMenu(const QString &key, const QPoint &globalPosition)
    {
        const auto index = indexForKey(key);
        QMenu menu(view);
        menu.addAction(openText.isEmpty() ? i18nc("@action:inmenu", "Open Folder") : openText, view, [this, key]() {
            view->setCurrentIndex(indexForKey(key));
        });
        // A section that can be shown or hidden itself, such as a calendar with its checkbox (#556).
        if (index.flags() & Qt::ItemIsUserCheckable) {
            auto shown = menu.addAction(i18nc("@action:inmenu show the section's entries", "Show"));
            shown->setObjectName(u"showSection"_s);
            shown->setCheckable(true);
            shown->setChecked(index.data(Qt::CheckStateRole).toInt() == Qt::Checked);
            QObject::connect(shown, &QAction::toggled, view, [this, key](bool on) {
                view->model()->setData(indexForKey(key), on ? Qt::Checked : Qt::Unchecked, Qt::CheckStateRole);
            });
        }
        menu.addAction(actionsText.isEmpty() ? i18nc("@action:inmenu", "Folder Actions…") : actionsText, view, [this, key, globalPosition]() {
            view->setCurrentIndex(indexForKey(key));
            QContextMenuEvent event(QContextMenuEvent::Other, view->viewport()->mapFromGlobal(globalPosition), globalPosition);
            QApplication::sendEvent(view->viewport(), &event);
        });
        if (sectionKind(index) == SectionKind::Account) {
            menu.addSeparator();
            if (renameAccount) {
                auto rename = menu.addAction(QIcon::fromTheme(u"edit-rename-symbolic"_s), i18nc("@action:inmenu", "Rename Account…"), q, [this, key]() {
                    askToRename(key);
                });
                rename->setObjectName(u"renameAccount"_s);
                rename->setShortcut(Qt::Key_F2);
            }
            if (accountColors) {
                accountColors->addMenu(&menu, accountResource(index), view);
            }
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
        activeKey = expanded ? key : QString();
        activeInitialized = true;
        config.writeEntry("ActiveSection", activeKey);
        syncConfig();
        if (applied) {
            q->refresh();
        } else {
            // Session restoration can select a folder before the main widget is fully constructed.
            scheduleRefresh();
        }
    }

    SectionWidget *createSection(const QModelIndex &index)
    {
        const QString key = sectionKey(index);
        auto section = new SectionWidget(view->parentWidget());
        section->setObjectName(u"folderAccordionSection_"_s + key);
        section->toggle->key = key;
        section->toggle->reorderable = sectionKind(index) == SectionKind::Account;
        QObject::connect(section->toggle, &QToolButton::toggled, q, [this, key](bool expanded) {
            toggleSection(key, expanded);
        });
        QObject::connect(section->toggle, &FolderAccordionButton::navigate, q, [this, key](int direction) {
            navigate(key, direction);
        });
        QObject::connect(section->toggle, &FolderAccordionButton::moveAccount, q, [this, key](int direction) {
            q->moveAccount(key, direction);
        });
        QObject::connect(section->toggle, &FolderAccordionButton::renameRequested, q, [this, key]() {
            askToRename(key);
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
        const auto root = view->rootIndex();
        const auto current = selection->currentIndex();
        const auto selected = selection->selection();
        const QSignalBlocker viewBlocker(view);
        const QSignalBlocker selectionBlocker(selection);
        model->setSourceModel(view->model());
        view->setModel(model);
        classicRoot = model->mapFromSource(root);
        auto generatedSelection = view->selectionModel();
        selection->setModel(model);
        view->setSelectionModel(selection);
        delete generatedSelection;
        if (auto entityView = qobject_cast<Akonadi::EntityTreeView *>(view)) {
            relayEntityViewSignals(entityView, selection);
        }
        selection->select(model->mapSelectionFromSource(selected), QItemSelectionModel::ClearAndSelect);
        selection->setCurrentIndex(model->mapFromSource(current), QItemSelectionModel::NoUpdate);
    }

    // EntityTreeView::setModel() wires its folder signals to the selection model it generates, which
    // installModel() discards to keep the existing one. Mirror that wiring: KMail opens a folder's
    // message list from currentChanged(Collection), and fetchMore() loads the folder's items.
    static void relayEntityViewSignals(Akonadi::EntityTreeView *entityView, QItemSelectionModel *selection)
    {
        QObject::connect(selection, &QItemSelectionModel::currentChanged, entityView, [entityView](const QModelIndex &current) {
            if (!current.isValid()) {
                return;
            }
            const auto index = current.siblingAtColumn(0);
            if (const auto collection = index.data(Akonadi::EntityTreeModel::CollectionRole).value<Akonadi::Collection>(); collection.isValid()) {
                Q_EMIT entityView->currentChanged(collection);
            } else if (const auto item = index.data(Akonadi::EntityTreeModel::ItemRole).value<Akonadi::Item>(); item.isValid()) {
                Q_EMIT entityView->currentChanged(item);
            }
        });
        QObject::connect(selection, &QItemSelectionModel::selectionChanged, entityView, [entityView](const QItemSelection &selected) {
            for (const auto &range : selected) {
                if (range.left() > 0) {
                    continue;
                }
                for (int row = range.top(); row <= range.bottom(); ++row) {
                    if (const auto index = entityView->model()->index(row, 0, range.parent()); index.isValid()) {
                        entityView->model()->fetchMore(index);
                    }
                }
            }
            if (selected.size() == 1 && selected.first().top() == selected.first().bottom()) {
                entityView->scrollTo(selected.first().topLeft(), QAbstractItemView::EnsureVisible);
            }
        });
    }

    void applyViewPresentation()
    {
        if (enabled) {
            view->setRootIsDecorated(true);
            view->setFrameShape(QFrame::NoFrame);
            view->header()->hide();
            for (int column = 1; column < model->columnCount(); ++column) {
                view->setColumnHidden(column, true);
            }
        } else if (applied) {
            view->setRootIsDecorated(classicDecorated);
            view->setUniformRowHeights(classicUniformRows);
            view->setFrameShape(classicFrame);
            view->header()->restoreState(classicHeader);
            view->header()->setHidden(classicHeaderHidden);
        }
        if (auto delegate = qobject_cast<Akonadi::CollectionStatisticsDelegate *>(view->itemDelegate())) {
            delegate->setUnreadCountShown(enabled || view->header()->isSectionHidden(1));
        }
    }

    void initializeActiveSection()
    {
        if (activeInitialized || model->rowCount() == 0) {
            return;
        }
        QString first;
        bool legacy = false;
        for (int row = 0; row < model->rowCount(); ++row) {
            const auto index = model->index(row, 0);
            if (!shown(index)) {
                continue;
            }
            const auto key = sectionKey(index);
            if (first.isEmpty()) {
                first = key;
            }
            const auto entry = u"Expanded_"_s + key;
            legacy |= config.hasKey(entry);
            if (config.readEntry(entry, false)) {
                activeKey = key;
                break;
            }
        }
        if (activeKey.isEmpty() && !legacy) {
            activeKey = first;
        }
        activeInitialized = true;
        config.writeEntry("ActiveSection", activeKey);
        syncConfig();
    }

    QModelIndex displayedRoot() const
    {
        if (activeKey.isEmpty()) {
            return {};
        }
        const auto preferred = indexForKey(activeKey);
        if (preferred.isValid() && shown(preferred)) {
            return preferred;
        }
        for (int row = 0; row < model->rowCount(); ++row) {
            const auto index = model->index(row, 0);
            if (shown(index)) {
                return index;
            }
        }
        return {};
    }

    static QString accountResource(const QModelIndex &index)
    {
        return index.data(Akonadi::EntityTreeModel::CollectionRole).value<Akonadi::Collection>().resource();
    }

    /** Returns the title of the section at @p index: an account's own name, which changes before its folder's does. */
    QString title(const QModelIndex &index) const
    {
        const QString name = accountName && sectionKind(index) == SectionKind::Account ? accountName(accountResource(index)) : QString();
        return name.isEmpty() ? index.data(Qt::DisplayRole).toString() : name;
    }

    /** Fills a colored account's header with its color and black or white text; others follow the theme. */
    void applyAccountColor(SectionWidget *section, const QModelIndex &index) const
    {
        const QColor fill = accountColors && sectionKind(index) == SectionKind::Account ? accountColors->color(accountResource(index)) : QColor();
        if (!fill.isValid() || accountColors->highContrast()) {
            // High contrast keeps the theme's colors; the account color becomes a stripe.
            section->toggle->setPalette(QPalette());
            section->toggle->stripe = fill;
            return;
        }
        section->toggle->stripe = QColor();
        QPalette palette = view->palette();
        const QColor text = AccountColors::readableTextColor(fill);
        palette.setColor(QPalette::Base, fill);
        for (const auto role : {QPalette::Text, QPalette::WindowText, QPalette::ButtonText, QPalette::PlaceholderText}) {
            palette.setColor(role, text);
        }
        section->toggle->setPalette(palette);
    }

    SectionWidget *updateSection(const QModelIndex &index)
    {
        const QString key = sectionKey(index);
        auto section = headers.value(key).data();
        if (!section) {
            section = createSection(index);
            headers.insert(key, section);
        }
        const bool children = model->hasChildren(index);
        const bool expanded = key == displayedKey;
        const bool changed = expanded != section->toggle->isChecked();
        {
            const QSignalBlocker blocker(section->toggle);
            section->toggle->setChecked(expanded);
        }
        if (changed) {
            QAccessible::State state;
            state.expanded = true;
            state.collapsed = true;
            QAccessibleStateChangeEvent event(section->toggle, state);
            QAccessible::updateAccessibility(&event);
        }
        section->setFont(view->font());
        section->setPalette(view->palette());
        applyAccountColor(section, index);
        section->setLayoutDirection(view->layoutDirection());
        const QString title = this->title(index);
        section->toggle->setText(title);
        section->toggle->setShortcut({});
        section->toggle->setIcon(index.data(Qt::DecorationRole).value<QIcon>());
        section->toggle->counts = countsText ? countsText(index) : model->countsText(index);
        section->toggle->setAccessibleName(title + u' ' + section->toggle->counts);
        section->toggle->setToolTip(title + u'\n' + section->toggle->counts);
        section->toggle->update();
        section->open->setText(i18nc("@action:button open the section's mailbox", "Open %1", title));
        section->open->setVisible(!children && expanded);
        return section;
    }

    QWidget *placeSection(const QModelIndex &index, const QModelIndex &root, QWidget *previous)
    {
        auto section = updateSection(index);
        const bool visible = !view->isRowHidden(index.row(), {});
        section->setVisible(visible);
        if (!visible) {
            return previous;
        }
        layout->addWidget(section);
        if (previous) {
            QWidget::setTabOrder(previous, section->toggle);
        }
        previous = section->toggle;
        if (index == root) {
            if (!model->hasChildren(index)) {
                QWidget::setTabOrder(previous, section->open);
                previous = section->open;
            }
            layout->addWidget(view, 1);
            QWidget::setTabOrder(previous, view);
            previous = view;
        }
        return previous;
    }

    void arrangeSections(const QModelIndex &root)
    {
        while (auto item = layout->takeAt(0)) {
            delete item;
        }
        QSet<QString> available;
        QWidget *previous = nullptr;
        for (int row = 0; row < model->rowCount(); ++row) {
            const auto index = model->index(row, 0);
            const auto key = sectionKey(index);
            available.insert(key);
            view->setRowHidden(row, {}, enabled && !shown(index));
            if (enabled) {
                previous = placeSection(index, root, previous);
            } else if (auto section = headers.value(key)) {
                section->hide();
            }
        }
        for (auto it = headers.begin(); it != headers.end();) {
            if (!available.contains(it.key())) {
                delete it.value().data();
                it = headers.erase(it);
            } else {
                ++it;
            }
        }
        view->setVisible(!enabled || root.isValid());
        if (!enabled) {
            layout->addWidget(view, 1);
        } else if (!root.isValid()) {
            layout->addStretch(1);
        }
        layout->activate();
    }

    FolderAccordion *const q;
    QTreeView *const view;
    KConfigGroup config;
    FolderAccordionModel *const model;
    bool enabled;
    QStringList hiddenSections;
    QList<FolderAccordion::Section> lastSections;
    QStringList accountOrder;
    QByteArray classicHeader;
    const bool classicDecorated;
    const bool classicUniformRows;
    const bool classicHeaderHidden;
    const QFrame::Shape classicFrame;
    QPersistentModelIndex classicRoot;
    QString activeKey;
    QString displayedKey;
    bool activeInitialized;
    QVBoxLayout *const layout;
    bool refreshing = false;
    bool applied = false;
    bool refreshPending = false;
    QHash<QString, QPointer<SectionWidget>> headers;
    QPointer<AccountColors> accountColors;
    std::function<QString(const QString &)> accountName;
    std::function<void(const QString &)> renameAccount;
    std::function<QString(const QModelIndex &)> countsText;
    QString openText;
    QString actionsText;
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
    connect(view->selectionModel(), &QItemSelectionModel::currentChanged, this, [this](QModelIndex index) {
        if (d->enabled && !d->refreshing && index.isValid()) {
            while (index.parent().isValid()) {
                index = index.parent();
            }
            if (sectionKey(index) != d->displayedKey && d->shown(index)) {
                d->toggleSection(sectionKey(index), true);
            }
        }
    });
    view->installEventFilter(this);
    d->scheduleRefresh();
}

FolderAccordion::~FolderAccordion() = default;

bool FolderAccordion::isEnabled() const
{
    return d->enabled;
}

QList<FolderAccordion::Section> FolderAccordion::sections() const
{
    return d->currentSections();
}

bool FolderAccordion::isSectionVisible(const QString &id) const
{
    return !d->hiddenSections.contains(id);
}

void FolderAccordion::setSectionVisible(const QString &id, bool visible)
{
    if (isSectionVisible(id) == visible) {
        return;
    }
    if (visible) {
        d->hiddenSections.removeAll(id);
    } else {
        d->hiddenSections.append(id);
    }
    d->config.writeEntry("HiddenSections", d->hiddenSections);
    // Kept for older versions, which read only the Local choice.
    d->config.writeEntry("ShowLocal", isSectionVisible(QString::fromLatin1(localSectionId)));
    d->syncConfig();
    refresh();
    if (id == QLatin1StringView(localSectionId)) {
        Q_EMIT localFoldersVisibleChanged(visible);
    }
}

bool FolderAccordion::localFoldersVisible() const
{
    return isSectionVisible(QString::fromLatin1(localSectionId));
}

void FolderAccordion::setAccountColors(AccountColors *colors)
{
    if (d->accountColors == colors) {
        return;
    }
    if (d->accountColors) {
        disconnect(d->accountColors, nullptr, this, nullptr);
    }
    d->accountColors = colors;
    if (colors) {
        connect(colors, &AccountColors::colorChanged, this, &FolderAccordion::refresh);
        connect(colors, &AccountColors::highContrastChanged, this, &FolderAccordion::refresh);
    }
    refresh();
}

void FolderAccordion::setAccountNames(std::function<QString(const QString &)> name, std::function<void(const QString &)> rename)
{
    d->accountName = std::move(name);
    d->renameAccount = std::move(rename);
    refresh();
}

void FolderAccordion::setMenuTexts(const QString &openText, const QString &actionsText)
{
    d->openText = openText;
    d->actionsText = actionsText;
}

void FolderAccordion::setCountsText(std::function<QString(const QModelIndex &)> counts)
{
    d->countsText = std::move(counts);
    refresh();
}

bool FolderAccordion::focusFirstSection()
{
    if (!d->enabled) {
        return false;
    }
    for (int row = 0; row < d->model->rowCount(); ++row) {
        if (!d->view->isRowHidden(row, {})) {
            return d->focusSection(d->model->index(row, 0));
        }
    }
    return false;
}

void FolderAccordion::refresh()
{
    if (d->refreshing) {
        return;
    }
    const QScopedValueRollback refreshing(d->refreshing, true);
    if (d->enabled && !d->applied && d->classicHeader.isEmpty()) {
        d->classicHeader = d->view->header()->saveState();
        d->config.writeEntry("ClassicHeader", d->classicHeader);
        d->syncConfig();
    }
    d->model->updatePresentation(d->enabled, d->accountOrder);
    if (d->enabled) {
        d->initializeActiveSection();
    }
    const auto root = d->enabled ? d->displayedRoot() : QModelIndex(d->classicRoot);
    d->displayedKey = root.isValid() ? sectionKey(root) : QString();
    if (d->view->rootIndex() != root) {
        d->view->setRootIndex(root);
    }
    d->applyViewPresentation();
    d->arrangeSections(root);
    d->applied = d->enabled;
    if (auto current = d->currentSections(); current != d->lastSections) {
        d->lastSections = current;
        Q_EMIT sectionsChanged();
    }
}

void FolderAccordion::setEnabled(bool enabled)
{
    if (d->enabled == enabled) {
        return;
    }
    if (enabled) {
        d->classicRoot = d->view->rootIndex();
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
    setSectionVisible(QString::fromLatin1(localSectionId), visible);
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
        if (!target.isValid() && current.parent() == d->view->rootIndex()) {
            target = d->view->rootIndex();
        }
    } else if (key->key() == Qt::Key_Down) {
        target = d->view->indexBelow(current);
        if (!target.isValid()) {
            d->navigate(d->displayedKey, 1, false);
            return true;
        }
    } else if (key->key() == parentKey && !d->view->isExpanded(current)) {
        target = current.parent();
    } else if (key->key() == Qt::Key_Home) {
        target = d->model->index(0, 0);
    }
    if (target.isValid() && (target == d->view->rootIndex() || !target.parent().isValid())) {
        d->focusSection(target);
        return true;
    }
    return QObject::eventFilter(watched, event);
}
