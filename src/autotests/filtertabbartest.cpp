/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../widgets/filtertabbar.h"
#include "../accounts/accountcolors.h"
#include "../widgets/statusfilteractions.h"

#include <Akonadi/MessageStatus>
#include <KConfig>
#include <KConfigGroup>
#include <MessageList/QuickSearchLine>

#include <QAction>
#include <QApplication>
#include <QImage>
#include <QLineEdit>
#include <QMenu>
#include <QMouseEvent>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::Literals::StringLiterals;
using KMail::AccountColors;
using KMail::FilterTabBar;
using KMail::StatusFilterActions;
using MessageList::Core::QuickSearchLine;

class FilterTabBarTest : public QObject
{
    Q_OBJECT

    static QAction *menuAction(QMenu &menu, const QString &text)
    {
        const QList<QAction *> actions = menu.actions();
        for (QAction *action : actions) {
            if (action->text() == text) {
                return action;
            }
        }
        return nullptr;
    }

    static QColor paletteColor(const QString &name)
    {
        const QList<AccountColors::NamedColor> choices = AccountColors::palette();
        for (const AccountColors::NamedColor &choice : choices) {
            if (choice.name == name) {
                return choice.color;
            }
        }
        return {};
    }

    static bool near(const QColor &first, const QColor &second)
    {
        return qAbs(first.red() - second.red()) <= 2 && qAbs(first.green() - second.green()) <= 2 && qAbs(first.blue() - second.blue()) <= 2;
    }

private Q_SLOTS:
    void offByDefaultWithTheDefaultTabs()
    {
        StatusFilterActions filters(nullptr);
        FilterTabBar tabs(&filters);
        QVERIFY(!tabs.isOn());
        QVERIFY(tabs.isHidden());
        QCOMPARE(tabs.count(), 4);
        QCOMPARE(tabs.tabText(0), u"All"_s);
        QCOMPARE(tabs.currentIndex(), 0);
        QCOMPARE(tabs.placement(), FilterTabBar::Placement::Below);
        QCOMPARE(FilterTabBar::defaultTabs().constFirst().statuses, QStringList());
    }

    void tabsSetTheFiltersAndFollowThem()
    {
        QuickSearchLine row;
        row.show();
        StatusFilterActions filters(nullptr);
        filters.setSearchRow(&row);
        FilterTabBar tabs(&filters);
        tabs.setOn(true);

        tabs.setCurrentIndex(1);
        QCOMPARE(filters.checkedNames(), QStringList{u"messagelist_status_unread"_s});
        QCOMPARE(row.status().size(), 1);
        tabs.setCurrentIndex(3);
        QCOMPARE(filters.checkedNames(), QStringList{u"messagelist_status_has_attachment"_s});
        QCOMPARE(row.status().size(), 1);
        tabs.setCurrentIndex(0);
        QVERIFY(filters.checkedNames().isEmpty());
        QVERIFY(row.status().isEmpty());

        // Filters set another way choose their tab, or leave the current one.
        row.setFilterMessageStatus({Akonadi::MessageStatus::statusImportant()});
        QCOMPARE(tabs.currentIndex(), 2);
        filters.setCheckedNames({u"messagelist_status_important"_s, u"messagelist_status_unread"_s});
        QCOMPARE(tabs.currentIndex(), 2);
        QCOMPARE(filters.checkedNames().size(), 2);
        row.resetFilter();
        QCOMPARE(tabs.currentIndex(), 0);

        // Hiding the tabs keeps the active filter.
        tabs.setCurrentIndex(1);
        QSignalSpy changed(&tabs, &FilterTabBar::settingsChanged);
        QMenu menu;
        tabs.fillMenu(&menu);
        // Showing and hiding is only in the View menu and Settings.
        QVERIFY(!menuAction(menu, u"Hide Filter Tabs"_s));
        tabs.setOn(false);
        QVERIFY(!tabs.isOn());

        // Settings changes the placement and labels as the menu does, reported so they are saved.
        tabs.changeAppearance(FilterTabBar::defaultPlacement, FilterTabBar::defaultShowLabels);
        QCOMPARE(changed.count(), 0);
        tabs.changeAppearance(FilterTabBar::Placement::Above, false);
        QCOMPARE(changed.count(), 1);
        QCOMPARE(tabs.placement(), FilterTabBar::Placement::Above);
        QVERIFY(!tabs.showLabels());
        QCOMPARE(filters.checkedNames(), QStringList{u"messagelist_status_unread"_s});
    }

    void labelsAndSettings()
    {
        StatusFilterActions filters(nullptr);
        FilterTabBar tabs(&filters);
        tabs.setShowLabels(false);
        QVERIFY(tabs.tabText(1).isEmpty());
        QCOMPARE(tabs.tabToolTip(1), u"Unread"_s);
        QCOMPARE(tabs.accessibleTabName(1), u"Unread"_s);

        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        KConfig config(dir.filePath(u"tabs.rc"_s), KConfig::SimpleConfig);
        KConfigGroup group(&config, u"FilterTabs"_s);
        tabs.setOn(true);
        tabs.setPlacement(FilterTabBar::Placement::Above);
        tabs.save(group);
        FilterTabBar loaded(&filters);
        loaded.load(group);
        QVERIFY(loaded.isOn());
        QCOMPARE(loaded.placement(), FilterTabBar::Placement::Above);
        QCOMPARE(loaded.shape(), QTabBar::RoundedNorth);
        QVERIFY(!loaded.showLabels());
        QVERIFY(loaded.tabText(0).isEmpty());
    }
    void savesTheSearchAndFiltersAsATab()
    {
        QuickSearchLine row;
        row.show();
        auto field = row.findChild<QLineEdit *>(u"quicksearch"_s);
        field->setEnabled(true);
        StatusFilterActions filters(nullptr);
        filters.setSearchRow(&row);
        FilterTabBar tabs(&filters);
        tabs.setSearchRow(&row);
        tabs.setOn(true);
        QSignalSpy changed(&tabs, &FilterTabBar::settingsChanged);

        field->setText(u"invoice"_s);
        filters.setCheckedNames({u"messagelist_status_unread"_s});
        QCOMPARE(tabs.saveCurrentAsTab(u"  Unread invoices "_s), 4);
        QCOMPARE(changed.count(), 1);
        QCOMPARE(tabs.count(), 5);
        QCOMPARE(tabs.currentIndex(), 4);
        const FilterTabBar::Tab saved = tabs.tabs().at(4);
        QCOMPARE(saved.name, u"Unread invoices"_s);
        QCOMPARE(saved.search, u"invoice"_s);
        QCOMPARE(saved.statuses, QStringList{u"messagelist_status_unread"_s});
        QCOMPARE(tabs.saveCurrentAsTab(u"   "_s), -1);

        // All clears the search and the filters; the saved tab puts both back.
        tabs.setCurrentIndex(0);
        QVERIFY(field->text().isEmpty());
        QVERIFY(filters.checkedNames().isEmpty());
        tabs.setCurrentIndex(4);
        QCOMPARE(field->text(), u"invoice"_s);
        QCOMPARE(filters.checkedNames(), QStringList{u"messagelist_status_unread"_s});
        QCOMPARE(row.status().size(), 1);
        // Typing the search of no tab leaves the tab chosen; clearing it chooses Unread.
        field->setText(u"receipt"_s);
        QCOMPARE(tabs.currentIndex(), 4);
        field->clear();
        filters.setCheckedNames({u"messagelist_status_unread"_s});
        QCOMPARE(tabs.currentIndex(), 1);
    }

    void editsTheTabs()
    {
        StatusFilterActions filters(nullptr);
        FilterTabBar tabs(&filters);
        tabs.setTabs(FilterTabBar::defaultTabs() + QList<FilterTabBar::Tab>{{u"Bills"_s, u"view-filter-symbolic"_s, {}, u"bill"_s, {}}});
        QSignalSpy changed(&tabs, &FilterTabBar::settingsChanged);

        // All cannot be renamed or closed.
        QVERIFY(!tabs.renameTab(0, u"Everything"_s));
        QVERIFY(!tabs.closeTab(0));
        QVERIFY(tabs.renameTab(4, u"Invoices"_s));
        QCOMPARE(tabs.tabText(4), u"Invoices"_s);
        QVERIFY(!tabs.renameTab(4, u" "_s));
        QVERIFY(tabs.closeTab(4));
        QCOMPARE(tabs.count(), 4);
        QCOMPARE(changed.count(), 2);

        // Dragging a tab before All puts All back first.
        tabs.moveTab(2, 0);
        QCOMPARE(tabs.tabText(0), u"All"_s);
        QCOMPARE(tabs.tabText(1), u"Flagged"_s);
        QCOMPARE(tabs.tabs().at(1).statuses, QStringList{u"messagelist_status_important"_s});
        tabs.moveTab(3, 1);
        QCOMPARE(tabs.tabText(1), u"With Attachments"_s);
        QCOMPARE(tabs.tabs().constFirst().name, u"All"_s);

        tabs.restoreDefaultTabs();
        QVERIFY(tabs.tabs() == FilterTabBar::defaultTabs());

        // The menu offers editing only on a tab other than All.
        QMenu onAll;
        tabs.fillMenu(&onAll, 0);
        QVERIFY(!menuAction(onAll, u"Close Tab"_s));
        QVERIFY(menuAction(onAll, u"Save Current Filter as Tab…"_s));
        QMenu onUnread;
        tabs.fillMenu(&onUnread, 1);
        QVERIFY(menuAction(onUnread, u"Close Tab"_s));
        QVERIFY(menuAction(onUnread, u"Rename Tab…"_s));
    }

    void keepsSavedTabs()
    {
        StatusFilterActions filters(nullptr);
        FilterTabBar tabs(&filters);
        const FilterTabBar::Tab bills{u"Bills"_s,
                                      u"view-filter-symbolic"_s,
                                      {u"messagelist_status_unread"_s, u"messagelist_status_important"_s},
                                      u"bill"_s,
                                      {}};
        tabs.setTabs({FilterTabBar::defaultTabs().at(2), bills});
        // All is put back first.
        QCOMPARE(tabs.tabs().size(), 3);
        QCOMPARE(tabs.tabs().constFirst().name, u"All"_s);

        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        KConfig config(dir.filePath(u"tabs.rc"_s), KConfig::SimpleConfig);
        KConfigGroup group(&config, u"FilterTabs"_s);
        tabs.save(group);
        FilterTabBar loaded(&filters);
        loaded.load(group);
        QVERIFY(loaded.tabs() == tabs.tabs());
        QCOMPARE(loaded.tabs().at(2), bills);

        // Without saved tabs, the defaults.
        KConfigGroup empty(&config, u"Empty"_s);
        FilterTabBar fresh(&filters);
        fresh.load(empty);
        QVERIFY(fresh.tabs() == FilterTabBar::defaultTabs());
    }

    void colorsTabs()
    {
        StatusFilterActions filters(nullptr);
        FilterTabBar tabs(&filters);
        QSignalSpy changed(&tabs, &FilterTabBar::settingsChanged);
        const QColor blue = paletteColor(u"Blue"_s);
        const QColor red = paletteColor(u"Red"_s);
        QVERIFY(blue.isValid() && red.isValid());
        const int plainWidth = tabs.tabRect(1).width();

        // All has no color; the others take one, reported so it is saved.
        QVERIFY(!tabs.setTabColor(0, blue));
        QVERIFY(tabs.setTabColor(1, blue));
        QVERIFY(!tabs.setTabColor(1, blue));
        QCOMPARE(changed.count(), 1);
        QCOMPARE(tabs.tabs().at(1).color, blue);
        // The color is added to the label and tooltip, never in their place, with room for the stripe.
        QCOMPARE(tabs.tabText(1), u"Unread"_s);
        QCOMPARE(tabs.tabToolTip(1), u"Unread"_s);
        QVERIFY(tabs.tabRect(1).width() > plainWidth);

        // Tab Color in the menu of a tab other than All: None and the palette, the current one checked.
        QMenu onAll;
        tabs.fillMenu(&onAll, 0);
        QVERIFY(!menuAction(onAll, u"Tab Color"_s));
        QMenu onUnread;
        tabs.fillMenu(&onUnread, 1);
        QAction *colorMenu = menuAction(onUnread, u"Tab Color"_s);
        QVERIFY(colorMenu && colorMenu->menu());
        QMenu &colors = *colorMenu->menu();
        QCOMPARE(colors.actions().constFirst()->text(), u"None"_s);
        QVERIFY(!menuAction(colors, u"None"_s)->isChecked());
        QVERIFY(menuAction(colors, u"Blue"_s)->isChecked());
        menuAction(colors, u"Red"_s)->trigger();
        QCOMPARE(tabs.tabs().at(1).color, red);
        menuAction(colors, u"None"_s)->trigger();
        QVERIFY(!tabs.tabs().at(1).color.isValid());
        QCOMPARE(tabs.tabRect(1).width(), plainWidth);

        // A dragged tab keeps its color.
        QVERIFY(tabs.setTabColor(3, blue));
        tabs.moveTab(3, 1);
        QCOMPARE(tabs.tabText(1), u"With Attachments"_s);
        QCOMPARE(tabs.tabs().at(1).color, blue);
        QCOMPARE(tabs.tabData(1).value<QColor>(), blue);
        QVERIFY(!tabs.tabs().at(3).color.isValid());

        // Kept across restarts; none stays none.
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        KConfig config(dir.filePath(u"tabs.rc"_s), KConfig::SimpleConfig);
        KConfigGroup group(&config, u"FilterTabs"_s);
        tabs.save(group);
        FilterTabBar loaded(&filters);
        loaded.load(group);
        QVERIFY(loaded.tabs() == tabs.tabs());
        QCOMPARE(loaded.tabData(1).value<QColor>(), blue);
    }

    void drawsTheColorAsAStripe()
    {
        StatusFilterActions filters(nullptr);
        FilterTabBar tabs(&filters);
        QPalette palette = tabs.palette();
        palette.setColor(QPalette::Window, Qt::white);
        palette.setColor(QPalette::WindowText, Qt::black);
        tabs.setPalette(palette);
        tabs.setHighContrastOverride(false);
        const QColor red = paletteColor(u"Red"_s);
        const QColor yellow = paletteColor(u"Yellow"_s);
        tabs.setTabColor(1, red);
        tabs.setTabColor(2, yellow);
        tabs.setOn(true);
        tabs.resize(tabs.sizeHint());
        tabs.show();
        QVERIFY(QTest::qWaitForWindowExposed(&tabs));

        QVERIFY(tabs.colorStripeRect(0).isEmpty());
        QVERIFY(tabs.colorStripeRect(3).isEmpty());
        // Red contrasts at least 3:1 with white and is drawn plain; yellow does not and is outlined in the text color.
        QVERIFY(!tabs.outlinesColor(red));
        QVERIFY(tabs.outlinesColor(yellow));
        const QRect redStripe = tabs.colorStripeRect(1);
        const QRect yellowStripe = tabs.colorStripeRect(2);
        QCOMPARE(redStripe.width(), 3);
        QCOMPARE(yellowStripe.width(), 5);
        QVERIFY(tabs.tabRect(1).contains(redStripe));
        QVERIFY(redStripe.left() < tabs.tabRect(1).center().x());
        const QImage image = tabs.grab().toImage();
        QVERIFY(near(image.pixelColor(redStripe.center()), red));
        QVERIFY(near(image.pixelColor(yellowStripe.center()), yellow));
        QVERIFY(near(image.pixelColor(yellowStripe.left(), yellowStripe.center().y()), Qt::black));

        // High contrast outlines and widens every stripe.
        tabs.setHighContrastOverride(true);
        QVERIFY(tabs.outlinesColor(red));
        QCOMPARE(tabs.colorStripeRect(1).width(), 5);

        // At the leading edge, also from right to left.
        tabs.setLayoutDirection(Qt::RightToLeft);
        QVERIFY(tabs.colorStripeRect(1).right() > tabs.tabRect(1).center().x());
    }

    void stepsBetweenTabs()
    {
        QuickSearchLine row;
        row.show();
        StatusFilterActions filters(nullptr);
        filters.setSearchRow(&row);
        FilterTabBar tabs(&filters);
        tabs.setSearchRow(&row);
        tabs.setOn(true);
        QSignalSpy active(&tabs, &FilterTabBar::activeTabChanged);
        QVERIFY(tabs.usesScrollButtons());

        tabs.chooseNextTab();
        QCOMPARE(tabs.currentIndex(), 1);
        QCOMPARE(filters.checkedNames(), QStringList{u"messagelist_status_unread"_s});
        tabs.choosePreviousTab();
        QCOMPARE(tabs.currentIndex(), 0);
        QVERIFY(filters.checkedNames().isEmpty());
        // Around the ends.
        tabs.choosePreviousTab();
        QCOMPARE(tabs.currentIndex(), 3);
        tabs.chooseNextTab();
        QCOMPARE(tabs.currentIndex(), 0);
        QVERIFY(active.count() >= 4);
        QCOMPARE(active.constLast().constFirst().toInt(), 0);

        // Home and End for the first and last, besides Left and Right.
        QTest::keyClick(&tabs, Qt::Key_End);
        QCOMPARE(tabs.currentIndex(), 3);
        QCOMPARE(filters.checkedNames(), QStringList{u"messagelist_status_has_attachment"_s});
        QTest::keyClick(&tabs, Qt::Key_Home);
        QCOMPARE(tabs.currentIndex(), 0);
        QTest::keyClick(&tabs, Qt::Key_Right);
        QCOMPARE(tabs.currentIndex(), 1);

        // Choosing the chosen tab applies it again.
        filters.setCheckedNames({u"messagelist_status_unread"_s, u"messagelist_status_important"_s});
        QCOMPARE(tabs.currentIndex(), 1);
        tabs.chooseTab(1);
        QCOMPARE(filters.checkedNames(), QStringList{u"messagelist_status_unread"_s});
    }

    void tellsTheUsersChoiceApart()
    {
        QuickSearchLine row;
        row.show();
        StatusFilterActions filters(nullptr);
        filters.setSearchRow(&row);
        FilterTabBar tabs(&filters);
        tabs.setSearchRow(&row);
        tabs.setOn(true);
        QSignalSpy applied(&tabs, &FilterTabBar::tabApplied);

        // The user's choice, even of the tab already chosen, as All with nothing to change.
        tabs.chooseTab(0);
        QCOMPARE(applied.count(), 1);
        QCOMPARE(applied.constLast().constFirst().toInt(), 0);
        tabs.chooseNextTab();
        QCOMPARE(applied.count(), 2);
        QCOMPARE(applied.constLast().constFirst().toInt(), 1);

        // A click on the chosen tab is the user's choice too, and a click on another tab is applied once.
        tabs.show();
        QVERIFY(QTest::qWaitForWindowExposed(&tabs));
        QTest::mouseClick(&tabs, Qt::LeftButton, {}, tabs.tabRect(1).center());
        QCOMPARE(tabs.currentIndex(), 1);
        QCOMPARE(applied.count(), 3);
        QTest::mouseClick(&tabs, Qt::LeftButton, {}, tabs.tabRect(0).center());
        QCOMPARE(tabs.currentIndex(), 0);
        QCOMPARE(applied.count(), 4);
        QCOMPARE(applied.constLast().constFirst().toInt(), 0);
        // A right click on the chosen tab, as for its menu, applies nothing, so a search typed under All stays for
        // Save Current Filter as Tab.
        auto field = row.findChild<QLineEdit *>(u"quicksearch"_s);
        QVERIFY(field);
        field->setText(u"invoice"_s);
        filters.setCheckedNames({u"messagelist_status_unread"_s});
        QTest::mousePress(&tabs, Qt::RightButton, {}, tabs.tabRect(0).center());
        QTest::mouseRelease(&tabs, Qt::RightButton, {}, tabs.tabRect(0).center());
        QCOMPARE(applied.count(), 4);
        QCOMPARE(field->text(), u"invoice"_s);
        QCOMPARE(filters.checkedNames(), QStringList{u"messagelist_status_unread"_s});
        // Dragging the chosen tab to move it is no click on it: its search stays.
        QTest::mouseClick(&tabs, Qt::LeftButton, {}, tabs.tabRect(1).center());
        QCOMPARE(tabs.currentIndex(), 1);
        const int beforeDrag = applied.count();
        field->setText(u"invoice"_s);
        const QPoint from = tabs.tabRect(1).center();
        const QPoint to = tabs.tabRect(3).center();
        QTest::mousePress(&tabs, Qt::LeftButton, {}, from);
        QMouseEvent move(QEvent::MouseMove, QPointF(to), tabs.mapToGlobal(QPointF(to)), Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(&tabs, &move);
        QTest::mouseRelease(&tabs, Qt::LeftButton, {}, to);
        // The move is done once the event loop runs again.
        QCoreApplication::processEvents();
        QCOMPARE(applied.count(), beforeDrag);
        QCOMPARE(field->text(), u"invoice"_s);
        // The moved tab is still the chosen one, and choosing it again applies it.
        QCOMPARE(tabs.tabToolTip(tabs.currentIndex()), tabs.tabs().at(tabs.currentIndex()).name);
        field->clear();
        filters.setCheckedNames({});

        // Dragging the chosen tab before All moves All back first; the chosen tab last reported is the one chosen, with
        // the tabs in their final order.
        QSignalSpy active(&tabs, &FilterTabBar::activeTabChanged);
        tabs.restoreTab(1);
        QCoreApplication::processEvents();
        const QString chosenName = tabs.tabs().at(tabs.currentIndex()).name;
        active.clear();
        tabs.moveTab(tabs.currentIndex(), 0);
        QCoreApplication::processEvents();
        QCOMPARE(tabs.tabToolTip(0), tabs.tabs().constFirst().name);
        QCOMPARE(tabs.tabs().constFirst().name, u"All"_s);
        QCOMPARE(tabs.tabs().at(tabs.currentIndex()).name, chosenName);
        QVERIFY(!active.isEmpty());
        QCOMPARE(tabs.tabs().at(active.constLast().constFirst().toInt()).name, chosenName);
        QCOMPARE(applied.count(), beforeDrag);

        // Following the filters, and a folder's remembered tab, are not.
        filters.setCheckedNames({});
        QCOMPARE(tabs.currentIndex(), 0);
        tabs.restoreTab(1);
        QCOMPARE(tabs.currentIndex(), 1);
        QCOMPARE(applied.count(), beforeDrag);
    }

    void saysWhenATabCannotFilter()
    {
        QuickSearchLine row;
        row.show();
        auto field = row.findChild<QLineEdit *>(u"quicksearch"_s);
        StatusFilterActions filters(nullptr);
        filters.setSearchRow(&row);
        FilterTabBar tabs(&filters);
        tabs.setSearchRow(&row);
        tabs.setTabs(FilterTabBar::defaultTabs() + QList<FilterTabBar::Tab>{{u"Bills"_s, u"view-filter-symbolic"_s, {}, u"bill"_s, {}}});
        QCOMPARE(tabs.indexOfTab(u"Bills"_s), 4);
        QCOMPARE(tabs.indexOfTab(u"Missing"_s), -1);

        // A search needs the search field.
        field->setEnabled(false);
        QVERIFY(!tabs.unavailableReason(4).isEmpty());
        QVERIFY(tabs.unavailableReason(1).isEmpty());
        field->setEnabled(true);
        QVERIFY(tabs.unavailableReason(4).isEmpty());

        // Status filters need their buttons; All needs nothing.
        filters.setSearchRow(nullptr);
        QVERIFY(!tabs.unavailableReason(1).isEmpty());
        QVERIFY(tabs.unavailableReason(0).isEmpty());
        QVERIFY(tabs.unavailableReason(9).isEmpty());
    }
};

QTEST_MAIN(FilterTabBarTest)

#include "filtertabbartest.moc"
