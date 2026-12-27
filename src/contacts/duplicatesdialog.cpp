/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "duplicatesdialog.h"

#include <KLocalizedString>

#include <QDialogButtonBox>
#include <QHeaderView>
#include <QLabel>
#include <QLocale>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTreeWidget>
#include <QVBoxLayout>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
namespace
{
constexpr int IndexRole = Qt::UserRole + 1;
constexpr int KeptRole = Qt::UserRole + 2;

QString nameOf(const KContacts::Addressee &contact)
{
    QString name = contact.formattedName().trimmed();
    if (name.isEmpty()) {
        name = contact.assembledName().trimmed();
    }
    if (name.isEmpty()) {
        name = contact.preferredEmail();
    }
    return name.isEmpty() ? i18nc("@item a contact without a name", "(No name)") : name;
}

QString detailsOf(const KContacts::Addressee &contact)
{
    QStringList details = contact.emails();
    const KContacts::PhoneNumber::List numbers = contact.phoneNumbers();
    for (const KContacts::PhoneNumber &number : numbers) {
        details.append(number.number());
    }
    if (!contact.organization().isEmpty()) {
        details.append(contact.organization());
    }
    return details.join(u", "_s);
}

QString reasonsOf(int reasons)
{
    QStringList parts;
    if (reasons & ContactDuplicates::SameEmail) {
        parts.append(i18nc("@item why contacts look the same", "the same email address"));
    }
    if (reasons & ContactDuplicates::SamePhone) {
        parts.append(i18nc("@item why contacts look the same", "the same phone number"));
    }
    if (reasons & ContactDuplicates::SameName) {
        parts.append(i18nc("@item why contacts look the same", "the same name"));
    }
    return QLocale().createSeparatedList(parts);
}
}

DuplicatesDialog::DuplicatesDialog(const KContacts::Addressee::List &contacts, const QList<ContactDuplicates::Group> &groups, QWidget *parent)
    : QDialog(parent)
    , mTree(new QTreeWidget(this))
{
    setObjectName(u"contactDuplicatesDialog"_s);
    setWindowTitle(i18nc("@title:window", "Duplicate Contacts"));
    auto intro = new QLabel(i18nc("@info",
                                  "These contacts look like the same person. Tick the sets to merge; in each, the contact in bold is kept and the "
                                  "others' details are added to it before they are deleted. Choose another contact and Keep This One to keep it instead."),
                            this);
    intro->setWordWrap(true);

    mTree->setColumnCount(2);
    mTree->setHeaderLabels({i18nc("@title:column", "Contact"), i18nc("@title:column", "Details")});
    mTree->header()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    mTree->setAccessibleName(i18nc("@info:whatsthis", "Duplicate contacts"));
    for (const ContactDuplicates::Group &group : groups) {
        const int kept = ContactDuplicates::mostComplete(contacts, group.members);
        auto set = new QTreeWidgetItem(mTree);
        set->setText(0,
                     i18ncp("@item %2 is a name, %3 why they match",
                            "%2 and 1 other, with %3",
                            "%2 and %1 others, with %3",
                            group.members.size() - 1,
                            nameOf(contacts.at(kept)),
                            reasonsOf(group.reasons)));
        set->setFirstColumnSpanned(true);
        set->setFlags(set->flags() | Qt::ItemIsUserCheckable);
        set->setCheckState(0, Qt::Checked);
        set->setData(0, KeptRole, kept);
        for (const int member : group.members) {
            auto row = new QTreeWidgetItem(set);
            row->setText(0, nameOf(contacts.at(member)));
            row->setText(1, detailsOf(contacts.at(member)));
            row->setData(0, IndexRole, member);
        }
        set->setExpanded(true);
    }
    connect(mTree, &QTreeWidget::itemChanged, this, &DuplicatesDialog::update);
    connect(mTree, &QTreeWidget::currentItemChanged, this, &DuplicatesDialog::update);
    connect(mTree, &QTreeWidget::itemActivated, this, &DuplicatesDialog::keep);

    auto buttons = new QDialogButtonBox(QDialogButtonBox::Cancel, this);
    mKeepButton = buttons->addButton(i18nc("@action:button", "Keep This One"), QDialogButtonBox::ActionRole);
    mKeepButton->setObjectName(u"contactDuplicatesKeep"_s);
    mMergeButton = buttons->addButton(i18nc("@action:button", "Merge…"), QDialogButtonBox::AcceptRole);
    mMergeButton->setObjectName(u"contactDuplicatesMerge"_s);
    connect(mKeepButton, &QPushButton::clicked, this, [this]() {
        keep(mTree->currentItem());
    });
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto layout = new QVBoxLayout(this);
    layout->addWidget(intro);
    layout->addWidget(mTree, 1);
    layout->addWidget(buttons);
    resize(640, 420);
    update();
}

DuplicatesDialog::~DuplicatesDialog() = default;

void DuplicatesDialog::keep(QTreeWidgetItem *item)
{
    if (!item || !item->parent()) {
        return;
    }
    item->parent()->setData(0, KeptRole, item->data(0, IndexRole));
    update();
}

void DuplicatesDialog::update()
{
    const QSignalBlocker blocker(mTree);
    bool anyTicked = false;
    for (int i = 0; i < mTree->topLevelItemCount(); ++i) {
        QTreeWidgetItem *set = mTree->topLevelItem(i);
        anyTicked = anyTicked || set->checkState(0) == Qt::Checked;
        const int kept = set->data(0, KeptRole).toInt();
        for (int j = 0; j < set->childCount(); ++j) {
            QTreeWidgetItem *row = set->child(j);
            QFont font = row->font(0);
            font.setBold(row->data(0, IndexRole).toInt() == kept);
            row->setFont(0, font);
            row->setToolTip(0, font.bold() ? i18nc("@info:tooltip", "Kept, with the others' details added") : QString());
        }
    }
    const QTreeWidgetItem *current = mTree->currentItem();
    mKeepButton->setEnabled(current && current->parent() && current->data(0, IndexRole) != current->parent()->data(0, KeptRole));
    mMergeButton->setEnabled(anyTicked);
}

QList<DuplicatesDialog::Merge> DuplicatesDialog::merges() const
{
    QList<Merge> result;
    for (int i = 0; i < mTree->topLevelItemCount(); ++i) {
        const QTreeWidgetItem *set = mTree->topLevelItem(i);
        if (set->checkState(0) != Qt::Checked) {
            continue;
        }
        Merge merge;
        merge.kept = set->data(0, KeptRole).toInt();
        for (int j = 0; j < set->childCount(); ++j) {
            const int member = set->child(j)->data(0, IndexRole).toInt();
            if (member != merge.kept) {
                merge.others.append(member);
            }
        }
        result.append(merge);
    }
    return result;
}
} // namespace KMail

#include "moc_duplicatesdialog.cpp"
