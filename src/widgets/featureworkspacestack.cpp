/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "featureworkspacestack.h"

#include <KActionCollection>
#include <QAction>
#include <QCoreApplication>
#include <QEvent>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
FeatureWorkspaceStack::FeatureWorkspaceStack(QWidget *parent)
    : QStackedWidget(parent)
{
}

FeatureWorkspaceStack::~FeatureWorkspaceStack()
{
    if (mBlocking) {
        QCoreApplication::instance()->removeEventFilter(this);
    }
}

void FeatureWorkspaceStack::setWorkspace(Feature feature, QWidget *workspace)
{
    const bool first = count() == 0;
    addWidget(workspace);
    mWorkspaces.insert(feature, workspace);
    if (first) {
        mCurrentFeature = feature;
        setCurrentWidget(workspace);
    }
}

void FeatureWorkspaceStack::setWorkspaceFactory(Feature feature, const WorkspaceFactory &factory)
{
    mFactories.insert(feature, factory);
}

bool FeatureWorkspaceStack::hasWorkspace(Feature feature) const
{
    return workspace(feature) || mFactories.contains(feature);
}

QWidget *FeatureWorkspaceStack::workspace(Feature feature) const
{
    return mWorkspaces.value(feature).data();
}

QWidget *FeatureWorkspaceStack::showFeature(Feature feature)
{
    QWidget *target = workspace(feature);
    if (!target) {
        const auto factory = mFactories.constFind(feature);
        if (factory == mFactories.constEnd()) {
            return nullptr;
        }
        target = (*factory)(this);
        if (!target) {
            return nullptr;
        }
        setWorkspace(feature, target);
    }
    mCurrentFeature = feature;
    setCurrentWidget(target);
    updateShortcutBlocking();
    return target;
}

FeatureWorkspaceStack::Feature FeatureWorkspaceStack::currentFeature() const
{
    return mCurrentFeature;
}

void FeatureWorkspaceStack::setMailActions(KActionCollection *collection, const QStringList &keptActionNames)
{
    mMailActions = collection;
    mKeptActionNames = keptActionNames;
    updateShortcutBlocking();
}

bool FeatureWorkspaceStack::mailShortcutsBlocked() const
{
    return mBlocking;
}

void FeatureWorkspaceStack::updateShortcutBlocking()
{
    const bool block = mMailActions && mCurrentFeature != Feature::Mail;
    if (block == mBlocking) {
        return;
    }
    mBlocking = block;
    // Shortcut events go to the QAction itself, so an application filter also
    // covers actions the main widget creates or recreates while Mail is hidden.
    if (mBlocking) {
        QCoreApplication::instance()->installEventFilter(this);
    } else {
        QCoreApplication::instance()->removeEventFilter(this);
    }
}

bool FeatureWorkspaceStack::isBlockedAction(const QObject *object) const
{
    const auto action = qobject_cast<const QAction *>(object);
    if (!mBlocking || !action || !mMailActions) {
        return false;
    }
    const QString name = action->objectName();
    if (name.startsWith("opus_"_L1) || mKeptActionNames.contains(name)) {
        return false;
    }
    return mMailActions->actions().contains(const_cast<QAction *>(action));
}

bool FeatureWorkspaceStack::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::Shortcut && isBlockedAction(watched)) {
        return true;
    }
    return QStackedWidget::eventFilter(watched, event);
}
} // namespace KMail

#include "moc_featureworkspacestack.cpp"
