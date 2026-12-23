/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QIdentityProxyModel>

#include <functional>

namespace KMail
{
/**
 * Labels the calendars or task lists of a collection tree with their
 * permissions and account (#359): one that cannot take new or changed entries
 * of @p mimeType reads "(read-only)", and every one has a tooltip naming its
 * account and what can be done in it.
 */
class SourceLabelModel : public QIdentityProxyModel
{
    Q_OBJECT
public:
    /** Returns the name of the account an Akonadi resource identifier belongs to. */
    using AccountName = std::function<QString(const QString &resource)>;

    SourceLabelModel(const QString &mimeType, AccountName accountName, QObject *parent = nullptr);
    ~SourceLabelModel() override;

    [[nodiscard]] QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;

private:
    const QString mMimeType;
    const AccountName mAccountName;
};
} // namespace KMail
