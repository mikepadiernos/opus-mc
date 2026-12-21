/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../configuredialog/settingspagelist.h"
#include "../configuredialog/sidebarsettingswidget.h"

#include <KConfigGroup>
#include <KPageWidget>
#include <KPageWidgetItem>
#include <KSharedConfig>
#include <QAccessible>
#include <QApplication>
#include <QComboBox>
#include <QDir>
#include <QFile>
#include <QHelpEvent>
#include <QIcon>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListView>
#include <QMenu>
#include <QPushButton>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTest>
#include <QToolTip>

#include <memory>

using namespace Qt::Literals::StringLiterals;
using KMail::SettingsPageList;

namespace
{
const QString longPageName = u"A settings page with a long translated name"_s;

/** A Settings-like page widget: List face, KMail page icons, simple pages. */
class PageWindow : public KPageWidget
{
public:
    PageWindow()
    {
        setFaceType(KPageView::List);
        const QList<std::pair<QString, QString>> pages = {
            {u"Accounts"_s, u"network-workgroup"_s},
            {u"Appearance"_s, u"preferences-desktop-theme"_s},
            {u"Composer"_s, u"accessories-text-editor"_s},
            {longPageName, u"preferences-other"_s},
        };
        for (const auto &[name, icon] : pages) {
            auto page = new QWidget;
            auto edit = new QLineEdit(page);
            edit->setObjectName(name);
            if (name == longPageName) {
                new QLabel(u"Needle"_s, page);
            }
            KPageWidgetItem *item = addPage(page, name);
            item->setIcon(QIcon::fromTheme(icon));
            items << item;
        }
        inheritedDelegate = itemDelegate();
        inheritedIconSize = findChild<QListView *>(QString(), Qt::FindDirectChildrenOnly)->iconSize();
        list = std::make_unique<SettingsPageList>(this);
        resize(800, 600);
    }

    [[nodiscard]] QListView *view() const
    {
        return qobject_cast<QListView *>(list->view());
    }

    [[nodiscard]] QLineEdit *searchField() const
    {
        return findChild<QWidget *>(u"KPageView::Search"_s)->findChild<QLineEdit *>();
    }

    [[nodiscard]] QRect rowRect(int row) const
    {
        return view()->visualRect(view()->model()->index(row, 0));
    }

    QList<KPageWidgetItem *> items;
    QAbstractItemDelegate *inheritedDelegate = nullptr;
    QSize inheritedIconSize;
    std::unique_ptr<SettingsPageList> list;
};

KConfigGroup savedGroup()
{
    return KSharedConfig::openConfig()->group(u"Settings Page List"_s);
}

/** Reads the icon of every KMail settings page from its plugin metadata. */
QStringList settingsPageIcons()
{
    QStringList icons;
    const QDir sourceDir(QStringLiteral(KMAIL_SOURCE_DIR));
    const QStringList files = sourceDir.entryList({u"kmail_config_*.json"_s}, QDir::Files);
    for (const QString &fileName : files) {
        QFile file(sourceDir.filePath(fileName));
        if (file.open(QIODevice::ReadOnly)) {
            const QJsonObject plugin = QJsonDocument::fromJson(file.readAll()).object().value("KPlugin"_L1).toObject();
            icons << plugin.value("Icon"_L1).toString();
        }
    }
    return icons;
}
} // namespace

class SettingsPageListTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QIcon::setThemeName(u"breeze"_s);
    }

    void init()
    {
        KConfigGroup group = savedGroup();
        group.deleteGroup();
        group.syncNow();
    }

    void mapsPageIconsToSymbolicNames()
    {
        QCOMPARE(SettingsPageList::symbolicIconName(u"network-workgroup"_s), u"network-workgroup-symbolic"_s);
        QCOMPARE(SettingsPageList::symbolicIconName(u"accessories-text-editor"_s), u"document-edit-symbolic"_s);
        QCOMPARE(SettingsPageList::symbolicIconName(u"preferences-desktop-theme"_s), u"preferences-desktop-theme-global-symbolic"_s);
        QCOMPARE(SettingsPageList::symbolicIconName(u"akonadi-symbolic"_s), u"akonadi-symbolic"_s);
    }

    void everyKMailSettingsPageHasASymbolicIcon()
    {
        const QStringList icons = settingsPageIcons();
        QVERIFY2(icons.size() >= 6, KMAIL_SOURCE_DIR);
        for (const QString &icon : icons) {
            const QString symbolic = SettingsPageList::symbolicIconName(icon);
            QVERIFY2(symbolic.endsWith(u"-symbolic"_s), qPrintable(icon));
            QVERIFY2(!QIcon::fromTheme(symbolic).isNull(), qPrintable(icon + u" -> "_s + symbolic + u" does not resolve in Breeze"_s));
        }
    }

    void startsWithSmallIconsAndLabels()
    {
        PageWindow window;
        QVERIFY(window.view());
        QCOMPARE(window.list->iconSize(), 16);
        QVERIFY(window.list->showLabels());
        QCOMPARE(window.view()->iconSize(), QSize(16, 16));
        QVERIFY(window.itemDelegate() != nullptr);
    }

    void iconOnlyListKeepsNamesTooltipsAndSearchRoom()
    {
        PageWindow window;
        // Labels are on by default, so ask for the icon-only layout this test covers.
        window.list->setPresentation(SettingsPageList::defaultIconSize, false);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QListView *view = window.view();

        QAccessibleInterface *accessible = QAccessible::queryAccessibleInterface(view);
        QVERIFY(accessible);
        QStringList names;
        for (int i = 0; i < accessible->childCount(); ++i) {
            names << accessible->child(i)->text(QAccessible::Name);
        }
        for (KPageWidgetItem *item : std::as_const(window.items)) {
            QVERIFY2(names.contains(item->name()), qPrintable(item->name()));
        }

        const QRect row = window.rowRect(2);
        QHelpEvent help(QEvent::ToolTip, row.center(), view->viewport()->mapToGlobal(row.center()));
        QApplication::sendEvent(view->viewport(), &help);
        QTRY_COMPARE(QToolTip::text(), u"Composer"_s);
        QToolTip::hideText();

        QVERIFY(view->width() >= 14 * view->fontMetrics().averageCharWidth());
        QVERIFY(view->width() < view->fontMetrics().horizontalAdvance(longPageName));
    }

    void labelsWidenTheListForLongNames()
    {
        PageWindow window;
        window.list->setPresentation(22, true);
        QListView *view = window.view();
        QCOMPARE(view->iconSize(), QSize(22, 22));
        QVERIFY(view->width() > view->fontMetrics().horizontalAdvance(longPageName) + 22);
        QVERIFY(view->sizeHintForRow(0) >= 22);
    }

    void presentationChangesKeepPageSearchAndEdits()
    {
        PageWindow window;
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        auto draft = window.items.at(3)->widget()->findChild<QLineEdit *>();
        draft->setText(u"unsaved"_s);

        window.searchField()->setText(u"Needle"_s);
        QTRY_VERIFY(window.view()->isRowHidden(0));
        QCOMPARE(window.currentPage(), window.items.at(3));

        window.list->setPresentation(32, true);
        window.list->restoreDefaults();

        QCOMPARE(window.currentPage(), window.items.at(3));
        QCOMPARE(window.searchField()->text(), u"Needle"_s);
        QVERIFY(window.view()->isRowHidden(0));
        QVERIFY(!window.view()->isRowHidden(3));
        QCOMPARE(draft->text(), u"unsaved"_s);
    }

    void presentationSurvivesARestartAndDefaultsAreNotStored()
    {
        {
            PageWindow window;
            QSignalSpy changed(window.list.get(), &SettingsPageList::presentationChanged);
            window.list->setPresentation(22, true);
            QCOMPARE(changed.count(), 1);
        }
        QCOMPARE(savedGroup().readEntry("IconSize", 0), 22);
        {
            PageWindow restarted;
            QCOMPARE(restarted.list->iconSize(), 22);
            QVERIFY(restarted.list->showLabels());
            QCOMPARE(restarted.view()->iconSize(), QSize(22, 22));
            restarted.list->restoreDefaults();
        }
        QVERIFY(!savedGroup().hasKey("IconSize"));
        QVERIFY(!savedGroup().hasKey("ShowLabels"));
    }

    void rightClickOpensTheMenuWithoutSwitchingPages()
    {
        PageWindow window;
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QCOMPARE(window.currentPage(), window.items.at(0));

        QTest::mouseClick(window.view()->viewport(), Qt::RightButton, {}, window.rowRect(2).center());
        QCOMPARE(window.currentPage(), window.items.at(0));
        QTRY_VERIFY(qobject_cast<QMenu *>(QApplication::activePopupWidget()));
        QApplication::activePopupWidget()->close();
    }

    void contextMenuChangesThePresentation()
    {
        PageWindow window;
        std::unique_ptr<QMenu> menu(window.list->createContextMenu(&window));
        QAction *restore = menu->findChild<QAction *>(u"settingsRestoreDefault"_s);
        QVERIFY(restore);
        QVERIFY(!restore->isEnabled());

        const QList<QAction *> actions = menu->actions();
        auto size22 = std::find_if(actions.cbegin(), actions.cend(), [](QAction *action) {
            return action->data().toInt() == 22;
        });
        QVERIFY(size22 != actions.cend());
        (*size22)->trigger();
        QCOMPARE(window.list->iconSize(), 22);

        menu->findChild<QAction *>(u"settingsShowLabels"_s)->trigger();
        QVERIFY(!window.list->showLabels());

        menu.reset(window.list->createContextMenu(&window));
        restore = menu->findChild<QAction *>(u"settingsRestoreDefault"_s);
        QVERIFY(restore->isEnabled());
        QVERIFY(!menu->findChild<QAction *>(u"settingsShowLabels"_s)->isChecked());
        restore->trigger();
        QCOMPARE(window.list->iconSize(), SettingsPageList::defaultIconSize);
        QVERIFY(window.list->showLabels());
    }

    void classicRestoresTheInheritedListAndIsReversible()
    {
        {
            PageWindow window;
            QVERIFY(window.itemDelegate() != window.inheritedDelegate);
            window.list->setPresentation(22, true);
            window.list->setClassic(true);
            QVERIFY(window.list->isClassic());
            QCOMPARE(window.itemDelegate(), window.inheritedDelegate);
            QCOMPARE(window.view()->iconSize(), window.inheritedIconSize);

            std::unique_ptr<QMenu> menu(window.list->createContextMenu(&window));
            QVERIFY(menu->findChild<QAction *>(u"settingsClassic"_s)->isChecked());
            QVERIFY(!menu->findChild<QAction *>(u"settingsShowLabels"_s)->isEnabled());
        }
        {
            PageWindow restarted;
            QVERIFY(restarted.list->isClassic());
            QCOMPARE(restarted.itemDelegate(), restarted.inheritedDelegate);

            std::unique_ptr<QMenu> menu(restarted.list->createContextMenu(&restarted));
            menu->findChild<QAction *>(u"settingsClassic"_s)->trigger();
            QVERIFY(!restarted.list->isClassic());
            QVERIFY(restarted.itemDelegate() != restarted.inheritedDelegate);
            // The Opus MC choices made before switching to Classic come back.
            QCOMPARE(restarted.list->iconSize(), 22);
            QVERIFY(restarted.list->showLabels());

            restarted.list->setClassic(true);
            restarted.list->restoreDefaults();
            QVERIFY(!restarted.list->isClassic());
            QCOMPARE(restarted.list->iconSize(), SettingsPageList::defaultIconSize);
        }
        QVERIFY(!savedGroup().hasKey("Classic"));
    }

    void plainFaceIsLeftAlone()
    {
        KPageWidget single;
        single.setFaceType(KPageView::Plain);
        single.addPage(new QWidget, u"Only"_s);
        SettingsPageList list(&single);
        QVERIFY(!list.view());
        list.setPresentation(22, true);
        QCOMPARE(SettingsPageList::savedIconSize(), 22);
    }

    void layoutControlsUseTheSettingsDefaults()
    {
        KMail::SidebarSettingsWidget widget(SettingsPageList::iconSizes(), SettingsPageList::defaultIconSize, SettingsPageList::defaultShowLabels);
        QCOMPARE(widget.iconSize(), SettingsPageList::defaultIconSize);
        auto sizes = widget.findChild<QComboBox *>();
        QCOMPARE(sizes->count(), SettingsPageList::iconSizes().size());
        widget.setValues(32, true);
        widget.findChild<QPushButton *>()->click();
        QCOMPARE(widget.iconSize(), SettingsPageList::defaultIconSize);
        QCOMPARE(widget.showLabels(), SettingsPageList::defaultShowLabels);
    }
};

QTEST_MAIN(SettingsPageListTest)
#include "settingspagelisttest.moc"
