/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QList>
#include <QPointer>
#include <QWidget>

class QAction;
class QCheckBox;
class QLabel;
class QVBoxLayout;

namespace KMail
{
/**
 * Settings controls that show or hide window areas and folder sections.
 *
 * Each check box mirrors a checkable View menu action, such as Show Status
 * Bar, Accordion Folder List, or Show Unified Mailboxes Section. The widget
 * only holds the chosen values; apply() sets the actions when the user saves,
 * so the areas change and are remembered as if chosen from the View menu.
 */
class AreaVisibilitySettingsWidget final : public QWidget
{
    Q_OBJECT
public:
    explicit AreaVisibilitySettingsWidget(QWidget *parent = nullptr);
    ~AreaVisibilitySettingsWidget() override;

    /**
     * Lists @p windowAreas, then @p accordion, then @p folderSections, each a
     * checkable action, with their current states, without emitting
     * changed(). Null actions are skipped. With @p accordion, the folder
     * section check boxes are enabled only while its check box is checked, as
     * the View menu enables the sections only in the accordion. With no
     * actions, shows the text set with setUnavailableText().
     */
    void setActions(const QList<QAction *> &windowAreas, const QList<QAction *> &folderSections, QAction *accordion = nullptr);

    /** Sets the text shown when there are no actions, such as when no window is open. */
    void setUnavailableText(const QString &text);

    /** Returns whether the check box of @p action is checked; false if it is not listed. */
    [[nodiscard]] bool isShown(const QAction *action) const;

    /**
     * Sets every listed action that still exists and is enabled to its check
     * box, in the listed order, and returns whether any action changed. The
     * accordion is set before the folder sections, so turning it on enables
     * their actions first.
     */
    bool apply();

    /** Checks every enabled check box; emits changed() if any was unchecked. */
    void restoreDefaults();

Q_SIGNALS:
    /** Emitted when the user changes a value. */
    void changed();

private:
    enum class Kind {
        Area,
        Accordion,
        Section,
    };
    struct Entry {
        QPointer<QAction> action;
        QCheckBox *checkBox = nullptr;
        Kind kind = Kind::Area;
    };
    void addEntries(const QList<QAction *> &actions, QVBoxLayout *layout, Kind kind);
    void updateSectionsEnabled();
    void clear();

    QVBoxLayout *const mAreas;
    QLabel *const mSectionsTitle;
    QVBoxLayout *const mSections;
    QLabel *const mUnavailable;
    QList<Entry> mEntries;
};
} // namespace KMail
