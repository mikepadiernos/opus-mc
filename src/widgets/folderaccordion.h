/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QList>
#include <QObject>
#include <QString>
#include <functional>
#include <memory>

class KConfigGroup;
class QTreeView;

namespace KMail
{
class AccountColors;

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
    /** A section of the accordion, as View > Show lists it. */
    struct Section {
        /** Stable identifier: "unified", "snoozed", "local", or "account:" and the account's collection ID. */
        QString id;
        /** The section's title. */
        QString name;
        /** Whether the section is shown in accordion mode. */
        bool visible = true;
        [[nodiscard]] bool operator==(const Section &other) const = default;
    };

    /** Identifier of the Unified Mailboxes section. */
    static constexpr auto unifiedSectionId = "unified";
    /** Identifier of the Snoozed section. */
    static constexpr auto snoozedSectionId = "snoozed";
    /** Identifier of the Local Folders section. */
    static constexpr auto localSectionId = "local";

    /** Returns the current sections in display order, including hidden ones. */
    [[nodiscard]] QList<Section> sections() const;
    /** Returns whether the section @p id is shown in accordion mode; unknown sections are shown. */
    [[nodiscard]] bool isSectionVisible(const QString &id) const;
    /**
     * Shows or hides the section @p id in accordion mode, without filtering out
     * its collections. The choice is saved, also for a section that is not
     * currently listed. Hiding the open section opens the next visible one.
     */
    void setSectionVisible(const QString &id, bool visible);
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
    /**
     * Fills account headers with their account colors, follows color changes,
     * and offers Account Color in the header's context menu. Without it,
     * headers follow the theme.
     */
    void setAccountColors(AccountColors *colors);
    /**
     * Titles account headers with the name @p name returns for the account's
     * resource, unless it is empty, and offers @p rename in the header's
     * context menu and with F2. Call refresh() when a name changes. Without
     * them, headers show the name of the account's folder.
     */
    void setAccountNames(std::function<QString(const QString &)> name, std::function<void(const QString &)> rename);

    /**
     * Words for a feature other than Mail (#556): @p openText and
     * @p actionsText name the header menu's Open Folder and Folder Actions
     * entries, such as "Open Calendar" and "Calendar Actions…".
     */
    void setMenuTexts(const QString &openText, const QString &actionsText);
    /**
     * Writes a section header's counts with @p counts, given the section's
     * index in the view's model, instead of the unread and total messages;
     * an empty text shows none.
     */
    void setCountsText(std::function<QString(const QModelIndex &)> counts);

    /**
     * Focuses the first shown section's header, as Down from pinned views
     * above the accordion does (#564); returns false when there is none.
     */
    bool focusFirstSection();

Q_SIGNALS:
    /** Up on the first header, with nothing above it in the accordion, such as to pinned views (#564). */
    void leftTop();
    void enabledChanged(bool enabled);
    void localFoldersVisibleChanged(bool visible);
    /** Emitted when sections are added, removed, renamed, reordered, shown, or hidden. */
    void sectionsChanged();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    class Private;
    std::unique_ptr<Private> const d;
};
}
