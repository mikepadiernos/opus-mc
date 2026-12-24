/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../configuredialog/searchfilterssettingswidget.h"
#include "../widgets/statusfilteractions.h"

#include <QAction>
#include <QCheckBox>
#include <QComboBox>
#include <QLabel>
#include <QSignalSpy>
#include <QTest>

using namespace Qt::Literals::StringLiterals;
using KMail::FilterTabBar;
using KMail::MessageListToolBar;
using KMail::MessageListToolBarLayout;
using KMail::SearchFiltersSettingsWidget;
using KMail::StatusFilterActions;

namespace
{
/** The View > Search and Filters toggles and the bars they control, wired as KMMainWidget does. */
struct Window {
    StatusFilterActions filters{nullptr};
    MessageListToolBar searchToolBar{MessageListToolBarLayout(MessageListToolBarLayout::Kind::Search), {}};
    MessageListToolBar statusToolBar{MessageListToolBarLayout(MessageListToolBarLayout::Kind::StatusFilters), {}};
    FilterTabBar tabs{&filters};
    QAction classic{u"Classic Search Row"_s};
    QAction showSearch{u"Show Search Toolbar"_s};
    QAction showStatus{u"Show Status Filters Toolbar"_s};
    QAction showTabs{u"Show Filter Tabs"_s};

    Window()
    {
        for (QAction *action : {&classic, &showSearch, &showStatus, &showTabs}) {
            action->setCheckable(true);
        }
        showSearch.setChecked(searchToolBar.toolBarLayout().visible());
        showStatus.setChecked(statusToolBar.toolBarLayout().visible());
        const auto follow = [](QAction *action, MessageListToolBar *toolBar) {
            QObject::connect(action, &QAction::toggled, toolBar, [toolBar](bool shown) {
                MessageListToolBarLayout layout = toolBar->toolBarLayout();
                layout.setVisible(shown);
                toolBar->changeLayout(layout);
            });
        };
        follow(&showSearch, &searchToolBar);
        follow(&showStatus, &statusToolBar);
        QObject::connect(&showTabs, &QAction::toggled, &tabs, [this](bool on) {
            tabs.setOn(on);
            showStatus.setEnabled(!on);
        });
    }

    SearchFiltersSettingsWidget::Targets targets()
    {
        return {&classic, &showSearch, &showStatus, &showTabs, &searchToolBar, &statusToolBar, &tabs};
    }
};

QCheckBox *checkBox(const QWidget &widget, const QString &text, int index = 0)
{
    int seen = 0;
    const QList<QCheckBox *> boxes = widget.findChildren<QCheckBox *>();
    for (QCheckBox *box : boxes) {
        if (box->text() == text && seen++ == index) {
            return box;
        }
    }
    return nullptr;
}

QComboBox *comboBox(const QWidget &widget, const QString &accessibleName)
{
    const QList<QComboBox *> boxes = widget.findChildren<QComboBox *>();
    for (QComboBox *box : boxes) {
        if (box->accessibleName() == accessibleName) {
            return box;
        }
    }
    return nullptr;
}
} // namespace

class SearchFiltersSettingsWidgetTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void explainsWithoutAMainWindow()
    {
        SearchFiltersSettingsWidget widget;
        QVERIFY(widget.findChild<QLabel *>()->isVisibleTo(&widget));
        QVERIFY(!widget.apply());
    }

    void showsTheCurrentStateWithTheMenusWording()
    {
        Window window;
        window.showSearch.setText(u"&Show Search Toolbar"_s);
        MessageListToolBarLayout layout = window.searchToolBar.toolBarLayout();
        layout.setPlacement(MessageListToolBarLayout::Placement::Below);
        layout.setIconSize(22);
        window.searchToolBar.applyLayout(layout);
        window.tabs.setPlacement(FilterTabBar::Placement::Above);

        SearchFiltersSettingsWidget widget;
        QSignalSpy changed(&widget, &SearchFiltersSettingsWidget::changed);
        widget.setTargets(window.targets());
        QCOMPARE(changed.count(), 0);
        QVERIFY(!widget.findChild<QLabel *>()->isVisibleTo(&widget));

        // The check boxes take the View menu's wording, without the accelerator.
        QCheckBox *search = checkBox(widget, u"Show Search Toolbar"_s);
        QVERIFY(search);
        QVERIFY(search->isChecked());
        QVERIFY(!checkBox(widget, u"Show Status Filters Toolbar"_s)->isChecked());
        QCOMPARE(comboBox(widget, u"Search toolbar position"_s)->currentIndex(), 1);
        QCOMPARE(comboBox(widget, u"Search toolbar icon size"_s)->currentData().toInt(), 22);
        QCOMPARE(comboBox(widget, u"Filter tabs position"_s)->currentIndex(), 0);
    }

    void appliesAsTheMenusDo()
    {
        Window window;
        QSignalSpy searchSaved(&window.searchToolBar, &MessageListToolBar::layoutChanged);
        QSignalSpy tabsSaved(&window.tabs, &FilterTabBar::settingsChanged);
        SearchFiltersSettingsWidget widget;
        widget.setTargets(window.targets());
        QSignalSpy changed(&widget, &SearchFiltersSettingsWidget::changed);

        checkBox(widget, u"Show Search Toolbar"_s)->setChecked(false);
        checkBox(widget, u"Show Status Filters Toolbar"_s)->setChecked(true);
        comboBox(widget, u"Status filters toolbar icon size"_s)->setCurrentIndex(1);
        checkBox(widget, u"Show labels"_s, 2)->setChecked(false);
        QVERIFY(changed.count() >= 3);
        // Nothing changes before Apply.
        QVERIFY(window.showSearch.isChecked());

        QVERIFY(widget.apply());
        QVERIFY(!window.showSearch.isChecked());
        QVERIFY(!window.searchToolBar.toolBarLayout().visible());
        QVERIFY(window.showStatus.isChecked());
        QCOMPARE(window.statusToolBar.toolBarLayout().iconSize(), MessageListToolBarLayout::iconSizes().at(1));
        QVERIFY(searchSaved.count() >= 1);
        QVERIFY(!window.tabs.showLabels());
        QCOMPARE(tabsSaved.count(), 1);
        // Applying again changes nothing.
        QVERIFY(!widget.apply());
    }

    void followsTheMenusRules()
    {
        Window window;
        SearchFiltersSettingsWidget widget;
        widget.setTargets(window.targets());
        QCheckBox *status = checkBox(widget, u"Show Status Filters Toolbar"_s);
        QCheckBox *tabs = checkBox(widget, u"Show Filter Tabs"_s);
        QVERIFY(status->isEnabled());

        // The tabs replace the Status Filters toolbar while on; turning both in one go applies the tabs first.
        tabs->setChecked(true);
        QVERIFY(!status->isEnabled());
        tabs->setChecked(false);
        QVERIFY(status->isEnabled());

        // The Classic row replaces the toolbars and tabs, but Show Search Toolbar still shows and hides it.
        checkBox(widget, u"Classic Search Row"_s)->setChecked(true);
        QVERIFY(!status->isEnabled());
        QVERIFY(!tabs->isEnabled());
        QVERIFY(checkBox(widget, u"Show Search Toolbar"_s)->isEnabled());
        QVERIFY(!comboBox(widget, u"Search toolbar position"_s)->isEnabled());
    }

    void restoresDefaultsWithoutApplying()
    {
        Window window;
        window.classic.setChecked(true);
        window.showTabs.setChecked(true);
        SearchFiltersSettingsWidget widget;
        widget.setTargets(window.targets());
        QSignalSpy changed(&widget, &SearchFiltersSettingsWidget::changed);

        widget.restoreDefaults();
        QCOMPARE(changed.count(), 1);
        QVERIFY(!checkBox(widget, u"Classic Search Row"_s)->isChecked());
        QVERIFY(!checkBox(widget, u"Show Filter Tabs"_s)->isChecked());
        QVERIFY(checkBox(widget, u"Show Search Toolbar"_s)->isChecked());
        QCOMPARE(comboBox(widget, u"Filter tabs position"_s)->currentIndex(), 1);
        QVERIFY(window.classic.isChecked());
        widget.restoreDefaults();
        QCOMPARE(changed.count(), 1);
    }
};

QTEST_MAIN(SearchFiltersSettingsWidgetTest)
#include "searchfilterssettingswidgettest.moc"
