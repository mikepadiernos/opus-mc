/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "newssubscribedialog.h"

#include "feedparser.h"

#include <KLocalizedString>
#include <KMessageWidget>

#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPointer>
#include <QPushButton>
#include <QVBoxLayout>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
FeedProbeResult probeFeed(const QUrl &requested, const OpusMC::Feeds::FetchResult &result)
{
    FeedProbeResult probe;
    if (result.outcome != OpusMC::Feeds::FetchResult::Outcome::Changed) {
        probe.error = result.error.isEmpty() ? i18nc("@info", "The address could not be downloaded.")
                                             : i18nc("@info %1 is the error message", "The address could not be downloaded: %1", result.error);
        probe.authenticationRequired = result.authenticationRequired;
        return probe;
    }
    const QUrl base = result.finalAddress.isValid() ? result.finalAddress : requested;
    if (const auto feed = OpusMC::Feeds::parseFeed(result.body, base)) {
        probe.kind = FeedProbeResult::Kind::Feed;
        probe.address = base;
        probe.title = feed->title.trimmed();
        return probe;
    }
    probe.candidates = OpusMC::Feeds::discoverFeeds(result.body, base);
    if (probe.candidates.isEmpty()) {
        probe.error = i18nc("@info", "This page is not a feed and does not link to one. Enter the address of an RSS or Atom feed.");
        return probe;
    }
    probe.kind = FeedProbeResult::Kind::Page;
    return probe;
}

NewsSubscribeDialog::NewsSubscribeDialog(const QStringList &locations, const Download &download, QWidget *parent)
    : QDialog(parent)
    , mDownload(download)
    , mAddress(new QLineEdit(this))
    , mFindButton(new QPushButton(i18nc("@action:button look for a feed at the address", "Find"), this))
    , mMessage(new KMessageWidget(this))
    , mCandidatesLabel(new QLabel(i18nc("@label", "This page offers several feeds. Choose one:"), this))
    , mCandidates(new QListWidget(this))
    , mName(new QLineEdit(this))
    , mFolder(new QComboBox(this))
    , mNeedsPassword(new QCheckBox(i18nc("@option:check", "This feed needs a user name and password"), this))
    , mUser(new QLineEdit(this))
    , mPassword(new QLineEdit(this))
    , mButtons(new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this))
{
    setWindowTitle(i18nc("@title:window", "Subscribe to a Feed"));
    if (!mDownload) {
        mFetcher = new OpusMC::Feeds::FeedFetcher(this);
        mDownload = [this](const QUrl &address, const OpusMC::Feeds::Credentials &credentials, std::function<void(const OpusMC::Feeds::FetchResult &)> done) {
            mFetcher->fetch(address, {}, {}, credentials, std::move(done));
        };
    }

    auto layout = new QVBoxLayout(this);

    auto addressRow = new QHBoxLayout;
    mAddress->setObjectName(u"feedAddress"_s);
    mAddress->setPlaceholderText(i18nc("@info:placeholder", "Feed or web page address"));
    mAddress->setClearButtonEnabled(true);
    mFindButton->setAutoDefault(false);
    addressRow->addWidget(mAddress, 1);
    addressRow->addWidget(mFindButton);
    auto addressLabel = new QLabel(i18nc("@label:textbox", "&Address:"), this);
    addressLabel->setBuddy(mAddress);
    layout->addWidget(addressLabel);
    layout->addLayout(addressRow);

    mMessage->setWordWrap(true);
    mMessage->setCloseButtonVisible(false);
    mMessage->hide();
    layout->addWidget(mMessage);

    mCandidatesLabel->setBuddy(mCandidates);
    mCandidatesLabel->hide();
    mCandidates->hide();
    layout->addWidget(mCandidatesLabel);
    layout->addWidget(mCandidates);

    auto form = new QFormLayout;
    mName->setObjectName(u"feedName"_s);
    mName->setEnabled(false);
    form->addRow(i18nc("@label:textbox", "&Name:"), mName);
    for (const QString &name : locations) {
        mFolder->addItem(QIcon::fromTheme(u"folder-symbolic"_s), name);
    }
    form->addRow(i18nc("@label:listbox where the feed is added", "&Location:"), mFolder);
    layout->addLayout(form);

    // Optional credentials; the password is only kept in the system keychain.
    mNeedsPassword->setObjectName(u"feedNeedsPassword"_s);
    layout->addWidget(mNeedsPassword);
    auto credentialsForm = new QFormLayout;
    mUser->setObjectName(u"feedUser"_s);
    mPassword->setObjectName(u"feedPassword"_s);
    mPassword->setEchoMode(QLineEdit::Password);
    mPassword->setToolTip(i18nc("@info:tooltip", "Kept in the system keychain, and only sent over a secure connection"));
    credentialsForm->addRow(i18nc("@label:textbox", "&User name:"), mUser);
    credentialsForm->addRow(i18nc("@label:textbox", "&Password:"), mPassword);
    auto credentialsBox = new QWidget(this);
    credentialsBox->setLayout(credentialsForm);
    credentialsBox->setVisible(false);
    layout->addWidget(credentialsBox);
    connect(mNeedsPassword, &QCheckBox::toggled, credentialsBox, &QWidget::setVisible);
    layout->addStretch(1);

    mButtons->button(QDialogButtonBox::Ok)->setText(i18nc("@action:button", "Subscribe"));
    layout->addWidget(mButtons);

    connect(mFindButton, &QPushButton::clicked, this, &NewsSubscribeDialog::find);
    connect(mAddress, &QLineEdit::returnPressed, this, &NewsSubscribeDialog::find);
    connect(mAddress, &QLineEdit::textChanged, this, [this]() {
        // A download still running answers an address no longer shown.
        ++mRequest;
        mFindButton->setEnabled(true);
        mCandidates->clear();
        mCandidates->hide();
        mCandidatesLabel->hide();
        mMessage->hide();
        resetFound();
    });
    connect(mCandidates, &QListWidget::currentItemChanged, this, [this](QListWidgetItem *current) {
        resetFound();
        if (current) {
            probe(current->data(Qt::UserRole).toUrl());
        }
    });
    connect(mName, &QLineEdit::textChanged, this, &NewsSubscribeDialog::updateSubscribeButton);
    connect(mButtons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(mButtons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    updateSubscribeButton();
    resize(sizeHint().expandedTo(QSize(480, 0)));
}

NewsSubscribeDialog::~NewsSubscribeDialog() = default;

void NewsSubscribeDialog::setAddress(const QString &address)
{
    mAddress->setText(address);
}

QUrl NewsSubscribeDialog::feedAddress() const
{
    return mFound;
}

QString NewsSubscribeDialog::feedName() const
{
    return mName->text().trimmed();
}

int NewsSubscribeDialog::location() const
{
    return mFolder->currentIndex();
}

void NewsSubscribeDialog::find()
{
    QString text = mAddress->text().trimmed();
    if (!text.isEmpty() && !text.contains("://"_L1)) {
        // Like a browser, assume a secure address when none is given.
        text.prepend(u"https://"_s);
    }
    const QUrl address(text, QUrl::TolerantMode);
    if (text.isEmpty() || !address.isValid() || address.host().isEmpty() || (address.scheme() != "http"_L1 && address.scheme() != "https"_L1)) {
        mMessage->setMessageType(KMessageWidget::Error);
        mMessage->setText(i18nc("@info", "Enter an http or https address."));
        mMessage->show();
        return;
    }
    mCandidates->clear();
    mCandidates->hide();
    mCandidatesLabel->hide();
    probe(address);
}

void NewsSubscribeDialog::probe(const QUrl &address)
{
    const int request = ++mRequest;
    resetFound();
    mMessage->setMessageType(KMessageWidget::Information);
    mMessage->setText(i18nc("@info %1 is a web address", "Looking for a feed at %1…", address.toDisplayString()));
    mMessage->show();
    mFindButton->setEnabled(false);
    const QPointer<NewsSubscribeDialog> self(this);
    mDownload(address, credentials(), [self, request, address](const OpusMC::Feeds::FetchResult &result) {
        if (!self || request != self->mRequest) {
            return;
        }
        self->mFindButton->setEnabled(true);
        self->showResult(address, probeFeed(address, result));
    });
}

void NewsSubscribeDialog::showResult(const QUrl &requested, const FeedProbeResult &result)
{
    Q_UNUSED(requested)
    const bool choosing = mCandidates->count() > 0;
    switch (result.kind) {
    case FeedProbeResult::Kind::Feed:
        mFound = result.address;
        mName->setEnabled(true);
        mName->setText(result.title.isEmpty() ? result.address.host() : result.title);
        mMessage->setMessageType(KMessageWidget::Positive);
        mMessage->setText(i18nc("@info %1 is a web address", "Found a feed at %1.", result.address.toDisplayString()));
        mMessage->show();
        break;
    case FeedProbeResult::Kind::Page:
        if (choosing) {
            // A listed feed that turns out to be another page.
            mMessage->setMessageType(KMessageWidget::Error);
            mMessage->setText(i18nc("@info", "This address is not a feed. Choose another one."));
            mMessage->show();
        } else if (result.candidates.size() == 1) {
            probe(result.candidates.constFirst());
            return;
        } else {
            mMessage->hide();
            for (const QUrl &candidate : result.candidates) {
                auto item = new QListWidgetItem(QIcon::fromTheme(u"application-rss+xml-symbolic"_s), candidate.toDisplayString(), mCandidates);
                item->setData(Qt::UserRole, candidate);
            }
            {
                const QSignalBlocker blocker(mCandidates);
                mCandidates->setCurrentRow(-1);
            }
            mCandidatesLabel->show();
            mCandidates->show();
        }
        break;
    case FeedProbeResult::Kind::Failed:
        mMessage->setMessageType(KMessageWidget::Error);
        mMessage->setText(result.error);
        mMessage->show();
        if (result.authenticationRequired) {
            // Ask for them right where they go; Find tries again with them.
            mNeedsPassword->setChecked(true);
            (mUser->text().isEmpty() ? mUser : mPassword)->setFocus(Qt::OtherFocusReason);
        }
        break;
    }
    updateSubscribeButton();
}

OpusMC::Feeds::Credentials NewsSubscribeDialog::credentials() const
{
    if (!mNeedsPassword->isChecked() || mUser->text().trimmed().isEmpty()) {
        return {};
    }
    return {mUser->text().trimmed(), mPassword->text()};
}

void NewsSubscribeDialog::resetFound()
{
    mFound.clear();
    mName->clear();
    mName->setEnabled(false);
    updateSubscribeButton();
}

void NewsSubscribeDialog::updateSubscribeButton()
{
    mButtons->button(QDialogButtonBox::Ok)->setEnabled(mFound.isValid() && !feedName().isEmpty());
}
} // namespace KMail
