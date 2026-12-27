/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "contactduplicates.h"

#include <QDialog>

class QPushButton;
class QTreeWidget;
class QTreeWidgetItem;

namespace KMail
{
/**
 * Lists sets of duplicate contacts (#518): each set can be ticked to merge,
 * and any of its contacts chosen as the one kept, the most complete at first.
 */
class DuplicatesDialog : public QDialog
{
    Q_OBJECT
public:
    struct Merge {
        int kept = -1;
        QList<int> others;
    };

    DuplicatesDialog(const KContacts::Addressee::List &contacts, const QList<ContactDuplicates::Group> &groups, QWidget *parent = nullptr);
    ~DuplicatesDialog() override;

    /** The ticked sets, each with the contact kept and the ones merged into it. */
    [[nodiscard]] QList<Merge> merges() const;

private:
    void keep(QTreeWidgetItem *item);
    void update();

    QTreeWidget *const mTree;
    QPushButton *mKeepButton = nullptr;
    QPushButton *mMergeButton = nullptr;
};
} // namespace KMail
