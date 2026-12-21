/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QObject>
#include <QPointer>
#include <QSize>

class KPageView;
class QAbstractItemDelegate;
class QAbstractItemView;
class QMenu;
class QPoint;
class QWidget;

namespace KMail
{
class SettingsPageDelegate;

/**
 * Presents the Settings window's page list like the main window sidebar:
 * symbolic page icons at a chosen size, with labels beside them or not.
 *
 * It installs its own item delegate through KPageView::setItemDelegate() and
 * resizes the existing list view, so the current page, search filter, and
 * unsaved page edits are kept when the presentation changes. The choice is
 * saved in the application's configuration and offered from a context menu on
 * the list; right-clicking a page does not open it.
 *
 * The Classic choice keeps the inherited KDE page list, with its own delegate
 * and icon size, as the design's Classic naming rule requires.
 */
class SettingsPageList final : public QObject
{
    Q_OBJECT
public:
    /** Icon size used until the user chooses one, in pixels. */
    static constexpr int defaultIconSize = 16;
    /** Labels show beside the icons until the user turns them off. */
    static constexpr bool defaultShowLabels = true;
    /** The Opus MC presentation is the default; Classic is one step away. */
    static constexpr bool defaultClassic = false;

    /**
     * Applies the saved presentation to the page list of @p pageView. Call
     * after the view's face type is set; a page view without a list view, such
     * as the Plain face, is left unchanged.
     */
    explicit SettingsPageList(KPageView *pageView, QObject *parent = nullptr);
    ~SettingsPageList() override;

    /** Returns the icon sizes offered, in ascending order. */
    [[nodiscard]] static QList<int> iconSizes();

    /** Returns the saved icon size, or the default when none is saved. */
    [[nodiscard]] static int savedIconSize();

    /** Returns whether labels are saved as shown. */
    [[nodiscard]] static bool savedShowLabels();

    /**
     * Saves @p size and @p showLabels. Values equal to the defaults are
     * stored as no override.
     */
    static void save(int size, bool showLabels);

    /** Returns whether the Classic page list is saved as the choice. */
    [[nodiscard]] static bool savedClassic();

    /** Saves whether to use the Classic page list. */
    static void saveClassic(bool classic);

    /**
     * Returns the symbolic theme icon name for a settings page icon:
     * @p iconName itself when it is already symbolic, a mapped name for page
     * icons that have no symbolic variant, or @p iconName with "-symbolic".
     */
    [[nodiscard]] static QString symbolicIconName(const QString &iconName);

    /** Returns the current icon size, in pixels. */
    [[nodiscard]] int iconSize() const;

    /** Returns whether labels show beside the icons. */
    [[nodiscard]] bool showLabels() const;

    /** Returns whether the Classic page list is shown. */
    [[nodiscard]] bool isClassic() const;

    /**
     * Applies and saves the Classic page list, or the Opus MC presentation
     * with the saved icon size and labels.
     */
    void setClassic(bool classic);

    /** Returns the page list view, or nullptr when the page view has none. */
    [[nodiscard]] QAbstractItemView *view() const;

    /** Applies and saves @p size and @p showLabels. */
    void setPresentation(int size, bool showLabels);

    /** Applies and saves the default presentation, leaving Classic off. */
    void restoreDefaults();

    /**
     * Creates the list's context menu: icon sizes, Show Labels, Classic Page
     * List, and Restore Default. The caller owns the menu.
     */
    [[nodiscard]] QMenu *createContextMenu(QWidget *parent);

    /** Re-reads the saved presentation and applies it. */
    void reload();

Q_SIGNALS:
    /** Emitted after the presentation changes. */
    void presentationChanged();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void apply();
    void updateViewWidth();
    void popupContextMenu(const QPoint &globalPos);

    QPointer<KPageView> mPageView;
    QPointer<QAbstractItemView> mView;
    SettingsPageDelegate *mDelegate = nullptr;
    QPointer<QAbstractItemDelegate> mClassicDelegate;
    QSize mClassicIconSize;
    int mIconSize = defaultIconSize;
    bool mShowLabels = defaultShowLabels;
    bool mClassic = defaultClassic;
};
}
