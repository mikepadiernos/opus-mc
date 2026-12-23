/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../configuredialog/featuresettingswidget.h"

#include <QCheckBox>
#include <QLabel>
#include <QPushButton>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::Literals::StringLiterals;
using KMail::FeatureRegistry;
using KMail::FeatureSettingsWidget;
using Feature = KMail::FeatureRegistry::Feature;

class FeatureSettingsWidgetTest : public QObject
{
    Q_OBJECT
private:
    QTemporaryDir mDir;
    int mConfigCount = 0;

    KSharedConfig::Ptr freshConfig()
    {
        return KSharedConfig::openConfig(mDir.filePath(u"settings%1rc"_s.arg(++mConfigCount)), KConfig::SimpleConfig);
    }

    static QPushButton *restoreDefault(const FeatureSettingsWidget &widget)
    {
        return widget.findChild<QPushButton *>(u"restoreDefault"_s);
    }

private Q_SLOTS:
    void initTestCase()
    {
        QVERIFY(mDir.isValid());
    }

    void offersOnlyBuiltFeaturesOtherThanMail()
    {
        FeatureSettingsWidget widget({Feature::Mail, Feature::Contacts, Feature::News});
        QCOMPARE(widget.features(), (QList<Feature>{Feature::Contacts, Feature::News}));
        QVERIFY(!widget.checkBox(Feature::Mail));
        QVERIFY(!widget.checkBox(Feature::Calendar));
        QVERIFY(widget.checkBox(Feature::Contacts));
        QVERIFY(!widget.checkBox(Feature::Contacts)->text().isEmpty());
        QVERIFY(!widget.checkBox(Feature::Contacts)->accessibleDescription().isEmpty());
        QVERIFY(widget.findChild<QLabel *>(u"noOptionalFeatures"_s)->isHidden());
    }

    void explainsWhenNothingIsOptional()
    {
        FeatureSettingsWidget widget({Feature::Mail});
        QVERIFY(widget.features().isEmpty());
        auto label = widget.findChild<QLabel *>(u"noOptionalFeatures"_s);
        QVERIFY(label);
        QVERIFY(!label->isHidden());
        QVERIFY(!restoreDefault(widget)->isEnabled());
    }

    void loadsAndSavesThroughTheRegistry()
    {
        const QList<Feature> built{Feature::Mail, Feature::Contacts, Feature::News};
        auto config = freshConfig();
        FeatureRegistry registry(config, built);
        registry.setEnabled(Feature::News, false);

        FeatureSettingsWidget widget(built);
        QSignalSpy changed(&widget, &FeatureSettingsWidget::changed);
        widget.load(registry);
        QCOMPARE(changed.count(), 0);
        QVERIFY(widget.checkBox(Feature::Contacts)->isChecked());
        QVERIFY(!widget.checkBox(Feature::News)->isChecked());

        widget.checkBox(Feature::Contacts)->click();
        QCOMPARE(changed.count(), 1);
        QVERIFY(registry.isActive(Feature::Contacts));

        widget.save(registry);
        QVERIFY(!registry.isEnabled(Feature::Contacts));
        QVERIFY(!registry.isEnabled(Feature::News));
        QVERIFY(!FeatureRegistry(config, built).isEnabled(Feature::Contacts));
    }

    void restoreDefaultReturnsToShippedDefaults()
    {
        const QList<Feature> built{Feature::Mail, Feature::Contacts, Feature::News};
        FeatureRegistry registry(freshConfig(), built);
        FeatureSettingsWidget widget(built);
        widget.load(registry);
        // Every available area starts on.
        QVERIFY(widget.checkBox(Feature::Contacts)->isChecked());
        QVERIFY(widget.checkBox(Feature::News)->isChecked());
        QVERIFY(!restoreDefault(widget)->isEnabled());

        widget.checkBox(Feature::News)->click();
        widget.checkBox(Feature::Contacts)->click();
        QVERIFY(restoreDefault(widget)->isEnabled());

        QSignalSpy changed(&widget, &FeatureSettingsWidget::changed);
        restoreDefault(widget)->click();
        QCOMPARE(changed.count(), 1);
        QCOMPARE(widget.checkBox(Feature::Contacts)->isChecked(), FeatureRegistry::defaultEnabled(Feature::Contacts));
        QCOMPARE(widget.checkBox(Feature::News)->isChecked(), FeatureRegistry::defaultEnabled(Feature::News));
        QVERIFY(!restoreDefault(widget)->isEnabled());

        widget.restoreDefaults();
        QCOMPARE(changed.count(), 1);
    }

    void accountsButtonAsksForTheAccountsWindow()
    {
        FeatureSettingsWidget widget(FeatureRegistry::allFeatures());
        QSignalSpy requested(&widget, &FeatureSettingsWidget::accountsRequested);
        QSignalSpy changed(&widget, &FeatureSettingsWidget::changed);
        auto accounts = widget.findChild<QPushButton *>(u"accounts"_s);
        QVERIFY(accounts);
        accounts->click();
        QCOMPARE(requested.count(), 1);
        QCOMPARE(changed.count(), 0);
    }
};

QTEST_MAIN(FeatureSettingsWidgetTest)
#include "featuresettingswidgettest.moc"
