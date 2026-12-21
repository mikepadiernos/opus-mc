/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../features/featureregistry.h"
#include "../widgets/featureworkspacestack.h"

#include <KActionCollection>
#include <KConfigGroup>
#include <QAction>
#include <QLabel>
#include <QPointer>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::Literals::StringLiterals;
using KMail::FeatureRegistry;
using Feature = KMail::FeatureRegistry::Feature;
using State = KMail::FeatureRegistry::State;

class FeatureRegistryTest : public QObject
{
    Q_OBJECT
private:
    QTemporaryDir mDir;
    int mConfigCount = 0;

    KSharedConfig::Ptr freshConfig()
    {
        return KSharedConfig::openConfig(mDir.filePath(u"features%1rc"_s.arg(++mConfigCount)), KConfig::SimpleConfig);
    }

    static QList<Feature> builtWithContacts()
    {
        return {Feature::Mail, Feature::Contacts};
    }

private Q_SLOTS:
    void initTestCase()
    {
        QVERIFY(mDir.isValid());
    }

    void mailIsTheBaseline()
    {
        FeatureRegistry registry(freshConfig(), {});
        QVERIFY(registry.isBuilt(Feature::Mail));
        QVERIFY(registry.isEnabled(Feature::Mail));
        QVERIFY(registry.isActive(Feature::Mail));
        QVERIFY(registry.unavailableReason(Feature::Mail).isEmpty());

        QSignalSpy changed(&registry, &FeatureRegistry::stateChanged);
        registry.setEnabled(Feature::Mail, false);
        registry.setBackendAvailable(Feature::Mail, false);
        QVERIFY(registry.isActive(Feature::Mail));
        QCOMPARE(changed.count(), 0);
        QVERIFY(FeatureRegistry::compiledFeatures().contains(Feature::Mail));
    }

    void everyAreaIsOnByDefault()
    {
        for (const Feature feature : FeatureRegistry::allFeatures()) {
            QVERIFY2(FeatureRegistry::defaultEnabled(feature), qPrintable(FeatureRegistry::configKey(feature)));
        }
        const QList<Feature> built{Feature::Mail, Feature::Contacts, Feature::News};
        FeatureRegistry registry(freshConfig(), built);
        QCOMPARE(registry.state(Feature::Contacts), State::Available);
        QCOMPARE(registry.state(Feature::News), State::Available);
        // Areas that are not built stay unavailable until a build includes them.
        QCOMPARE(registry.state(Feature::Calendar), State::NotBuilt);
    }

    void areasTurnOnAsSoonAsTheyAreAvailable()
    {
        auto config = freshConfig();
        {
            FeatureRegistry registry(config, {Feature::Mail});
            QCOMPARE(registry.state(Feature::News), State::NotBuilt);
        }
        // A later build includes News: it starts on without any choice made.
        FeatureRegistry registry(config, {Feature::Mail, Feature::News});
        registry.setBackendAvailable(Feature::News, false);
        QCOMPARE(registry.state(Feature::News), State::BackendUnavailable);
        QSignalSpy changed(&registry, &FeatureRegistry::stateChanged);
        // Its service appears: it becomes available at once.
        registry.setBackendAvailable(Feature::News, true);
        QCOMPARE(registry.state(Feature::News), State::Available);
        QCOMPARE(changed.count(), 1);
    }

    void compiledOutFeaturesCannotBeTurnedOn()
    {
        auto config = freshConfig();
        FeatureRegistry registry(config, {Feature::Mail});
        QSignalSpy changed(&registry, &FeatureRegistry::stateChanged);
        registry.setEnabled(Feature::News, false);
        registry.setEnabled(Feature::News, true);
        QVERIFY(registry.isEnabled(Feature::News));
        QCOMPARE(registry.state(Feature::News), State::NotBuilt);
        QVERIFY(!registry.isActive(Feature::News));
        QVERIFY(!registry.unavailableReason(Feature::News).isEmpty());
        QCOMPARE(changed.count(), 0);

        // A choice to keep it off is kept for a build that includes the feature.
        registry.setEnabled(Feature::News, false);
        QCOMPARE(config->group(QLatin1StringView(FeatureRegistry::configGroupName)).readEntry(FeatureRegistry::configKey(Feature::News), true), false);
        QCOMPARE(FeatureRegistry(config, {Feature::Mail, Feature::News}).state(Feature::News), State::Disabled);
    }

    void choicesPersistAndDefaultsAreNotStored()
    {
        auto config = freshConfig();
        const QList<Feature> built{Feature::Mail, Feature::Contacts, Feature::News};
        {
            FeatureRegistry registry(config, built);
            QSignalSpy changed(&registry, &FeatureRegistry::stateChanged);
            registry.setEnabled(Feature::News, false);
            registry.setEnabled(Feature::Contacts, false);
            QCOMPARE(changed.count(), 2);
            QCOMPARE(changed.at(0).at(0).value<Feature>(), Feature::News);
            QCOMPARE(changed.at(0).at(1).value<State>(), State::Disabled);
            QCOMPARE(changed.at(1).at(1).value<State>(), State::Disabled);

            registry.setEnabled(Feature::News, false);
            QCOMPARE(changed.count(), 2);
        }
        {
            FeatureRegistry registry(config, built);
            QCOMPARE(registry.state(Feature::News), State::Disabled);
            QCOMPARE(registry.state(Feature::Contacts), State::Disabled);
            QVERIFY(!registry.unavailableReason(Feature::Contacts).isEmpty());
            registry.setEnabled(Feature::Contacts, true);
        }
        const KConfigGroup group = config->group(QLatin1StringView(FeatureRegistry::configGroupName));
        QVERIFY(!group.hasKey(FeatureRegistry::configKey(Feature::Contacts)));
        QVERIFY(group.hasKey(FeatureRegistry::configKey(Feature::News)));
    }

    void turningOneFeatureOffLeavesOthersAlone()
    {
        const QList<Feature> built{Feature::Mail, Feature::Calendar, Feature::News, Feature::Tasks, Feature::Notes};
        FeatureRegistry registry(freshConfig(), built);
        registry.setEnabled(Feature::News, false);
        QCOMPARE(registry.state(Feature::News), State::Disabled);
        for (const Feature other : {Feature::Calendar, Feature::Tasks, Feature::Notes}) {
            QCOMPARE(registry.state(other), State::Available);
        }
    }

    void missingBackendIsReportedSeparately()
    {
        FeatureRegistry registry(freshConfig(), builtWithContacts());
        QSignalSpy changed(&registry, &FeatureRegistry::stateChanged);
        registry.setBackendAvailable(Feature::Contacts, false);
        QCOMPARE(registry.state(Feature::Contacts), State::BackendUnavailable);
        QVERIFY(registry.isEnabled(Feature::Contacts));
        const QString reason = registry.unavailableReason(Feature::Contacts);
        QVERIFY(!reason.isEmpty());
        QVERIFY(reason != FeatureRegistry(freshConfig(), {Feature::Mail}).unavailableReason(Feature::Contacts));
        QCOMPARE(changed.count(), 1);

        // Turning the feature off takes precedence over the missing backend.
        registry.setEnabled(Feature::Contacts, false);
        QCOMPARE(registry.state(Feature::Contacts), State::Disabled);
        registry.setBackendAvailable(Feature::Contacts, true);
        QCOMPARE(registry.state(Feature::Contacts), State::Disabled);
        QCOMPARE(changed.count(), 2);
    }

    void reloadPicksUpChangesMadeElsewhere()
    {
        auto config = freshConfig();
        const QList<Feature> built{Feature::Mail, Feature::Contacts, Feature::News};
        FeatureRegistry registry(config, built);
        FeatureRegistry other(config, built);
        QSignalSpy changed(&registry, &FeatureRegistry::stateChanged);
        other.setEnabled(Feature::News, false);
        QVERIFY(registry.isActive(Feature::News));
        registry.reload();
        QVERIFY(!registry.isActive(Feature::News));
        QCOMPARE(changed.count(), 1);
        registry.reload();
        QCOMPARE(changed.count(), 1);
    }

    void shellExplainsUnavailableFeatures()
    {
        KActionCollection collection(this);
        KMail::MainToolBarActions toolBar(&collection);
        KMail::FeatureWorkspaceStack stack;
        stack.setWorkspace(Feature::Mail, new QLabel(u"mail"_s));
        int created = 0;
        stack.setWorkspaceFactory(Feature::Contacts, [&created](QWidget *parent) {
            ++created;
            return new QLabel(u"contacts"_s, parent);
        });

        auto config = freshConfig();
        FeatureRegistry(config, {Feature::Mail}).setEnabled(Feature::News, false);
        FeatureRegistry registry(config, {Feature::Mail, Feature::Contacts, Feature::News});
        KMail::bindFeatureShell(&registry, &toolBar, &stack);
        QVERIFY(toolBar.isFeatureAvailable(Feature::Contacts));
        QCOMPARE(created, 0);

        // News is built and turned off: the button says so.
        QVERIFY(!toolBar.isFeatureAvailable(Feature::News));
        QCOMPARE(toolBar.featureAction(Feature::News)->toolTip(), registry.unavailableReason(Feature::News));

        // Turned on without a workspace, it stays unavailable rather than
        // offering an empty placeholder.
        registry.setEnabled(Feature::News, true);
        QVERIFY(!toolBar.isFeatureAvailable(Feature::News));
        QVERIFY(!toolBar.featureAction(Feature::News)->toolTip().isEmpty());

        registry.setEnabled(Feature::Contacts, false);
        QVERIFY(!toolBar.isFeatureAvailable(Feature::Contacts));
        QCOMPARE(toolBar.featureAction(Feature::Contacts)->toolTip(), registry.unavailableReason(Feature::Contacts));
        QCOMPARE(created, 0);
    }

    void turningOffTheShownFeatureReturnsToMailAndKeepsItsWorkspace()
    {
        KActionCollection collection(this);
        KMail::MainToolBarActions toolBar(&collection);
        KMail::FeatureWorkspaceStack stack;
        auto mail = new QLabel(u"mail"_s);
        stack.setWorkspace(Feature::Mail, mail);
        stack.setWorkspaceFactory(Feature::Contacts, [](QWidget *parent) {
            return new QLabel(u"contacts"_s, parent);
        });
        FeatureRegistry registry(freshConfig(), builtWithContacts());
        KMail::bindFeatureShell(&registry, &toolBar, &stack);
        connect(&toolBar, &KMail::MainToolBarActions::featureRequested, &stack, [&stack](Feature feature) {
            stack.showFeature(feature);
        });

        toolBar.featureAction(Feature::Contacts)->trigger();
        QPointer<QWidget> contacts = stack.workspace(Feature::Contacts);
        QVERIFY(contacts);
        QCOMPARE(stack.currentWidget(), contacts.data());
        // Stands in for an unsaved edit in the workspace.
        static_cast<QLabel *>(contacts.data())->setText(u"unsaved"_s);

        registry.setEnabled(Feature::Contacts, false);
        QCOMPARE(stack.currentFeature(), Feature::Mail);
        QCOMPARE(stack.currentWidget(), mail);
        QCOMPARE(toolBar.activeFeature(), Feature::Mail);
        QVERIFY(contacts);

        registry.setEnabled(Feature::Contacts, true);
        QVERIFY(toolBar.isFeatureAvailable(Feature::Contacts));
        QCOMPARE(stack.currentWidget(), mail);
        toolBar.featureAction(Feature::Contacts)->trigger();
        QCOMPARE(stack.currentWidget(), contacts.data());
        QCOMPARE(static_cast<QLabel *>(contacts.data())->text(), u"unsaved"_s);

        // A backend that disappears behaves the same way.
        registry.setBackendAvailable(Feature::Contacts, false);
        QCOMPARE(stack.currentWidget(), mail);
        QVERIFY(contacts);
    }

    void turningOffAHiddenFeatureDoesNotChangeTheView()
    {
        KActionCollection collection(this);
        KMail::MainToolBarActions toolBar(&collection);
        KMail::FeatureWorkspaceStack stack;
        auto mail = new QLabel(u"mail"_s);
        stack.setWorkspace(Feature::Mail, mail);
        stack.setWorkspaceFactory(Feature::Contacts, [](QWidget *parent) {
            return new QLabel(u"contacts"_s, parent);
        });
        FeatureRegistry registry(freshConfig(), builtWithContacts());
        KMail::bindFeatureShell(&registry, &toolBar, &stack);
        QSignalSpy requested(&toolBar, &KMail::MainToolBarActions::featureRequested);
        registry.setEnabled(Feature::Contacts, false);
        QCOMPARE(stack.currentWidget(), mail);
        QCOMPARE(requested.count(), 0);
    }
};

QTEST_MAIN(FeatureRegistryTest)
#include "featureregistrytest.moc"
