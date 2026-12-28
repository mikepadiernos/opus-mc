/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "featureaccordion.h"
#include "../accounts/accountcolors.h"
#include "../accounts/accountnames.h"
#include "folderaccordion.h"

#include <KConfigGroup>
#include <KLocalizedString>
#include <KSharedConfig>

#include <QAction>
#include <QTreeView>
#include <QVBoxLayout>

using namespace Qt::Literals::StringLiterals;

namespace KMail::FeatureAccordion
{
namespace
{
QString accordionOpenText(Kind kind)
{
    switch (kind) {
    case Kind::Calendars:
        return i18nc("@action:inmenu", "Open Calendar");
    case Kind::TaskLists:
        return i18nc("@action:inmenu", "Open Task List");
    case Kind::AddressBooks:
        return i18nc("@action:inmenu", "Open Address Book");
    case Kind::NoteFolders:
        return i18nc("@action:inmenu", "Open Folder");
    case Kind::Feeds:
        return i18nc("@action:inmenu", "Open Source");
    }
    return {};
}

QString accordionActionsText(Kind kind)
{
    switch (kind) {
    case Kind::Calendars:
        return i18nc("@action:inmenu", "Calendar Actions…");
    case Kind::TaskLists:
        return i18nc("@action:inmenu", "Task List Actions…");
    case Kind::AddressBooks:
        return i18nc("@action:inmenu", "Address Book Actions…");
    case Kind::NoteFolders:
        return i18nc("@action:inmenu", "Folder Actions…");
    case Kind::Feeds:
        return i18nc("@action:inmenu", "Source Actions…");
    }
    return {};
}

QString accordionEntries(Kind kind, int count)
{
    switch (kind) {
    case Kind::Calendars:
        return i18ncp("@info:status in an accordion header", "1 calendar", "%1 calendars", count);
    case Kind::TaskLists:
        return i18ncp("@info:status in an accordion header", "1 list", "%1 lists", count);
    case Kind::AddressBooks:
        return i18ncp("@info:status in an accordion header", "1 address book", "%1 address books", count);
    case Kind::NoteFolders:
        return i18ncp("@info:status in an accordion header", "1 folder", "%1 folders", count);
    case Kind::Feeds:
        return i18ncp("@info:status in an accordion header", "1 entry", "%1 entries", count);
    }
    return {};
}
}

QWidget *column(QTreeView *view, QWidget *parent)
{
    auto box = new QWidget(parent);
    box->setObjectName(view->objectName() + u"Column"_s);
    auto layout = new QVBoxLayout(box);
    layout->setContentsMargins({});
    layout->setSpacing(0);
    view->setParent(box);
    layout->addWidget(view, 1);
    return box;
}

FolderAccordion *install(QTreeView *view, Kind kind, const QString &group)
{
    auto accordion = new FolderAccordion(view, KConfigGroup(KSharedConfig::openConfig(), group));
    accordion->setMenuTexts(accordionOpenText(kind), accordionActionsText(kind));
    // Each account looks and is named as in Mail and the Accounts window.
    accordion->setAccountColors(new AccountColors(KSharedConfig::openConfig(), accordion));
    auto names = AccountNames::self();
    accordion->setAccountNames(&AccountNames::name, [names, view](const QString &identifier) {
        names->askAndRename(identifier, view);
    });
    QObject::connect(names, &AccountNames::nameChanged, accordion, &FolderAccordion::refresh);
    // News keeps Mail's unread and total counts; the others count what they list.
    if (kind != Kind::Feeds) {
        accordion->setCountsText([kind](const QModelIndex &section) {
            return countsText(section, kind);
        });
    }
    return accordion;
}

QAction *toggleAction(FolderAccordion *accordion, Kind kind, QObject *parent)
{
    QString text;
    switch (kind) {
    case Kind::Calendars:
        text = i18nc("@action:inmenu", "Accordion Calendar List");
        break;
    case Kind::TaskLists:
        text = i18nc("@action:inmenu", "Accordion Task Lists");
        break;
    case Kind::AddressBooks:
        text = i18nc("@action:inmenu", "Accordion Address Book List");
        break;
    case Kind::NoteFolders:
        text = i18nc("@action:inmenu", "Accordion Folder List");
        break;
    case Kind::Feeds:
        text = i18nc("@action:inmenu", "Accordion Feed List");
        break;
    }
    auto action = new QAction(text, parent);
    action->setObjectName(u"accordionToggle"_s);
    action->setToolTip(i18nc("@info:tooltip", "One account at a time, under its header, as in Mail; off shows the plain tree"));
    action->setCheckable(true);
    action->setChecked(accordion->isEnabled());
    QObject::connect(action, &QAction::toggled, accordion, &FolderAccordion::setEnabled);
    QObject::connect(accordion, &FolderAccordion::enabledChanged, action, &QAction::setChecked);
    return action;
}

QString countsText(const QModelIndex &section, Kind kind)
{
    const QAbstractItemModel *model = section.model();
    if (!model) {
        return {};
    }
    const int rows = model->rowCount(section);
    if (rows == 0) {
        // The section is itself a calendar or list: say when it is hidden.
        const bool checkable = section.flags() & Qt::ItemIsUserCheckable;
        return checkable && section.data(Qt::CheckStateRole).toInt() == Qt::Unchecked ? i18nc("@info:status in an accordion header", "(hidden)") : QString();
    }
    int hidden = 0;
    for (int row = 0; row < rows; ++row) {
        const QModelIndex child = model->index(row, 0, section);
        if ((child.flags() & Qt::ItemIsUserCheckable) && child.data(Qt::CheckStateRole).toInt() == Qt::Unchecked) {
            ++hidden;
        }
    }
    const QString count = accordionEntries(kind, rows);
    return hidden > 0 ? i18nc("@info:status in an accordion header, %1 is a count such as 3 calendars", "(%1, %2 hidden)", count, hidden)
                      : i18nc("@info:status in an accordion header, %1 is a count such as 3 calendars", "(%1)", count);
}
}
