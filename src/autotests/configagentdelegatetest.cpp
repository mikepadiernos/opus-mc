/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../configuredialog/configagentdelegate.h"

#include <Akonadi/AgentInstanceModel>

#include <KLocalizedString>

#include <QMouseEvent>
#include <QProxyStyle>
#include <QSignalSpy>
#include <QStandardItemModel>
#include <QStyleOptionViewItem>
#include <QTest>
#include <QWidget>

using namespace Qt::Literals::StringLiterals;

namespace
{
class ButtonIconSizeStyle : public QProxyStyle
{
public:
    explicit ButtonIconSizeStyle(int size)
        : mSize(size)
    {
    }

    int pixelMetric(PixelMetric metric, const QStyleOption *option, const QWidget *widget) const override
    {
        if (metric == PM_ButtonIconSize) {
            return mSize;
        }
        return QProxyStyle::pixelMetric(metric, option, widget);
    }

private:
    const int mSize;
};

bool release(ConfigAgentDelegate &delegate, QStandardItemModel &model, const QStyleOptionViewItem &option, int x)
{
    QMouseEvent event(QEvent::MouseButtonRelease, QPointF(x, 4), QPointF(x, 4), Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
    return delegate.editorEvent(&event, &model, option, model.index(0, 0));
}
} // namespace

class ConfigAgentDelegateTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void buttonFollowsTheStyleIconSize_data()
    {
        QTest::addColumn<int>("iconSize");
        QTest::newRow("small") << 16;
        QTest::newRow("default") << 22;
        QTest::newRow("scaled") << 48;
    }

    void buttonFollowsTheStyleIconSize()
    {
        QFETCH(int, iconSize);

        ButtonIconSizeStyle style(iconSize);
        QWidget view;
        view.setStyle(&style);

        QStandardItemModel model;
        auto item = new QStandardItem(u"Mail"_s);
        item->setData(u"akonadi_imap_resource_0"_s, Akonadi::AgentInstanceModel::InstanceIdentifierRole);
        model.appendRow(item);

        QStyleOptionViewItem option;
        option.initFrom(&view);
        option.widget = &view;
        option.rect = QRect(0, 0, 600, 60);

        ConfigAgentDelegate delegate;
        QSignalSpy clicked(&delegate, &ConfigAgentDelegate::optionsClicked);

        const int buttonWidth = iconSize + option.fontMetrics.boundingRect(i18n("Retrieval Options")).width() + 40;
        const int buttonLeft = option.rect.width() - buttonWidth;

        QVERIFY(!release(delegate, model, option, buttonLeft - 1));
        QCOMPARE(clicked.count(), 0);

        QVERIFY(release(delegate, model, option, buttonLeft + 1));
        QCOMPARE(clicked.count(), 1);
        QCOMPARE(clicked.at(0).at(0).toString(), u"akonadi_imap_resource_0"_s);
        // The menu opens at the button's bottom left corner.
        QCOMPARE(clicked.at(0).at(1).toPoint().x(), buttonLeft);
    }
};

QTEST_MAIN(ConfigAgentDelegateTest)

#include "configagentdelegatetest.moc"
