/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QObject>
#include <memory>

class KConfigGroup;
class QTreeView;

namespace KMail
{
/** Reversible section presentation of the existing collection tree. */
class FolderAccordion final : public QObject
{
    Q_OBJECT
public:
    /** Installs one presentation proxy; the view must belong to a box layout. */
    explicit FolderAccordion(QTreeView *view, const KConfigGroup &config);
    ~FolderAccordion() override;

    /** Returns the saved presentation choice. */
    [[nodiscard]] bool isEnabled() const;
    /** Returns whether the Local section is visible in accordion mode. */
    [[nodiscard]] bool localFoldersVisible() const;
    /** Reapplies presentation after native view configuration is restored. */
    void refresh();
    /** Switches appearance without replacing the view or its selection model. */
    void setEnabled(bool enabled);
    /** Hides only the Local section, without filtering out its collections. */
    void setLocalFoldersVisible(bool visible);
    /** Reorders an account by one section without moving its mail collections. */
    bool moveAccount(const QString &key, int offset);

Q_SIGNALS:
    void enabledChanged(bool enabled);
    void localFoldersVisibleChanged(bool visible);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    class Private;
    std::unique_ptr<Private> const d;
};
}
