/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "searchfieldactions.h"

#include <KActionCollection>
#include <KLocalizedString>

#include <QAction>
#include <QIcon>
#include <QLineEdit>
#include <QMenu>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
namespace
{
// messagelib's names: the search field, and the theme icons its lock button switches between.
constexpr auto searchFieldName = "quicksearch"_L1;
constexpr auto lockedIcon = "object-locked"_L1;
constexpr auto unlockedIcon = "object-unlocked"_L1;

// Where the field's own buttons are remembered, since they leave the field when hidden.
constexpr auto lockProperty = "opusmc_search_lock";
constexpr auto savedFiltersProperty = "opusmc_search_saved_filters";

QLineEdit *searchField(QWidget *searchRow)
{
    return searchRow ? searchRow->findChild<QLineEdit *>(searchFieldName) : nullptr;
}

/**
 * Finds the field's saved-filters button, its only action with a menu, and the
 * lock button, which messagelib adds just before it, and remembers both on the
 * field.
 */
void rememberButtons(QLineEdit *field)
{
    if (!field || field->property(savedFiltersProperty).isValid()) {
        return;
    }
    const QList<QAction *> actions = field->actions();
    for (qsizetype i = 1; i < actions.size(); ++i) {
        if (actions.at(i)->menu()) {
            field->setProperty(lockProperty, QVariant::fromValue<QObject *>(actions.at(i - 1)));
            field->setProperty(savedFiltersProperty, QVariant::fromValue<QObject *>(actions.at(i)));
            return;
        }
    }
}

QAction *fieldButton(QLineEdit *field, const char *property)
{
    rememberButtons(field);
    return field ? qobject_cast<QAction *>(field->property(property).value<QObject *>()) : nullptr;
}

/** Returns whether the field's lock button shows it locked: by its icon, or by messagelib's own tooltip without an icon theme. */
bool isLocked(const QAction *lock)
{
    if (!lock) {
        return false;
    }
    const QString icon = lock->icon().name();
    if (icon == lockedIcon || icon == unlockedIcon) {
        return icon == lockedIcon;
    }
    return lock->toolTip() == i18ndc("libmessagelist6", "@info:tooltip", "Prevent the quick search field from being cleared when changing folders");
}
} // namespace

SearchFieldActions::SearchFieldActions(KActionCollection *collection, QObject *parent)
    : QObject(parent)
    , mLockSearch(new QAction(QIcon::fromTheme(u"object-locked-symbolic"_s), i18nc("@action", "Lock Search"), this))
    , mSavedFilters(new QAction(QIcon::fromTheme(u"view-filter-symbolic"_s), i18nc("@action", "Saved Filters"), this))
    , mSavedFiltersMenu(new QMenu)
{
    mLockSearch->setObjectName(u"messagelist_lock_search"_s);
    mLockSearch->setCheckable(true);
    mLockSearch->setToolTip(i18nc("@info:tooltip", "Keep the quick search when changing folders"));
    mLockSearch->setEnabled(false);
    connect(mLockSearch, &QAction::triggered, this, [this](bool checked) {
        // The field's own button locks it, as when it is clicked.
        if (mFieldLock && isLocked(mFieldLock) != checked) {
            mFieldLock->trigger();
        }
        updateFromField();
        Q_EMIT lockSearchChanged(mLockSearch->isChecked());
    });

    mSavedFilters->setObjectName(u"messagelist_saved_filters"_s);
    mSavedFilters->setToolTip(i18nc("@info:tooltip", "Apply, save, or configure saved quick-search filters"));
    mSavedFilters->setMenu(mSavedFiltersMenu);
    mSavedFilters->setEnabled(false);
    connect(mSavedFiltersMenu, &QMenu::aboutToShow, this, &SearchFieldActions::fillSavedFilters);

    if (collection) {
        collection->addAction(mLockSearch->objectName(), mLockSearch);
        collection->addAction(mSavedFilters->objectName(), mSavedFilters);
    }
}

SearchFieldActions::~SearchFieldActions()
{
    delete mSavedFiltersMenu;
}

QAction *SearchFieldActions::lockSearch() const
{
    return mLockSearch;
}

QAction *SearchFieldActions::savedFilters() const
{
    return mSavedFilters;
}

QList<QAction *> SearchFieldActions::actions() const
{
    return {mLockSearch, mSavedFilters};
}

void SearchFieldActions::setSearchRow(QWidget *searchRow)
{
    for (const QMetaObject::Connection &connection : std::as_const(mConnections)) {
        disconnect(connection);
    }
    mConnections.clear();
    QLineEdit *field = searchField(searchRow);
    mFieldLock = fieldButton(field, lockProperty);
    mFieldSavedFilters = fieldButton(field, savedFiltersProperty);
    if (mFieldLock) {
        // messagelib changes the lock's icon and tooltip whenever it locks or unlocks.
        mConnections.append(connect(mFieldLock, &QAction::changed, this, [this]() {
            // The field's button or shortcut; Lock Search mirrors it without a signal of its own.
            const bool before = mLockSearch->isChecked();
            updateFromField();
            if (mLockSearch->isChecked() != before) {
                Q_EMIT lockSearchChanged(mLockSearch->isChecked());
            }
        }));
    }
    if (field) {
        mConnections.append(connect(field, &QObject::destroyed, this, [this]() {
            setSearchRow(nullptr);
        }));
    }
    updateFromField();
}

void SearchFieldActions::updateFromField()
{
    const bool locked = isLocked(mFieldLock);
    mLockSearch->setEnabled(!mFieldLock.isNull());
    if (mLockSearch->isChecked() != locked) {
        const QSignalBlocker blocker(mLockSearch);
        mLockSearch->setChecked(locked);
    }
    mSavedFilters->setEnabled(!mFieldSavedFilters.isNull());
}

void SearchFieldActions::fillSavedFilters()
{
    mSavedFiltersMenu->clear();
    QMenu *fieldMenu = mFieldSavedFilters ? mFieldSavedFilters->menu() : nullptr;
    if (!fieldMenu) {
        return;
    }
    // The field's menu fills itself as it opens; its actions then act on the field from here too.
    Q_EMIT fieldMenu->aboutToShow();
    const QList<QAction *> entries = fieldMenu->actions();
    for (QAction *entry : entries) {
        if (entry->isSeparator()) {
            mSavedFiltersMenu->addSeparator();
        } else {
            mSavedFiltersMenu->addAction(entry);
        }
    }
}

void SearchFieldActions::setInlineButtonsVisible(QWidget *searchRow, bool visible)
{
    QLineEdit *field = searchField(searchRow);
    QAction *lock = fieldButton(field, lockProperty);
    QAction *saved = fieldButton(field, savedFiltersProperty);
    if (!lock || !saved || field->actions().contains(lock) == visible) {
        return;
    }
    // Taken out of the field rather than hidden: a hidden action is disabled, and messagelib still triggers them.
    if (visible) {
        field->addAction(lock, QLineEdit::TrailingPosition);
        field->addAction(saved, QLineEdit::LeadingPosition);
    } else {
        field->removeAction(lock);
        field->removeAction(saved);
    }
}

bool SearchFieldActions::isSearchLocked(QWidget *searchRow)
{
    return isLocked(fieldButton(searchField(searchRow), lockProperty));
}
} // namespace KMail

#include "moc_searchfieldactions.cpp"
