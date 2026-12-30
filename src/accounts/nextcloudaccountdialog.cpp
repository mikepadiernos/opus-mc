/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "nextcloudaccountdialog.h"

#include <KLocalizedString>

#include <QDesktopServices>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QNetworkAccessManager>
#include <QPushButton>
#include <QVBoxLayout>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
namespace
{
constexpr int serviceRole = Qt::UserRole + 1;
}

NextcloudAccountDialog::NextcloudAccountDialog(QWidget *parent, QNetworkAccessManager *network)
    : QDialog(parent)
    , mNetwork(network ? network : new QNetworkAccessManager(this))
    , mOpenUrl([](const QUrl &url) {
        QDesktopServices::openUrl(url);
    })
    , mServer(new QLineEdit(this))
    , mSignIn(new QPushButton(QIcon::fromTheme(u"internet-services-symbolic"_s), i18nc("@action:button", "Sign In in Browser…"), this))
    , mStatus(new QLabel(this))
    , mServices(new QListWidget(this))
{
    setWindowTitle(i18nc("@title:window", "Add Nextcloud Account"));
    mFlow = new NextcloudSignIn::LoginFlow(mNetwork, this);
    auto layout = new QVBoxLayout(this);
    auto intro = new QLabel(i18nc("@info",
                                  "Sign in once to use your Nextcloud's calendars, tasks, contacts, and news here. Everything is kept on this "
                                  "computer as well, so it stays available offline."),
                            this);
    intro->setWordWrap(true);
    layout->addWidget(intro);

    auto form = new QFormLayout;
    mServer->setObjectName(u"nextcloudServer"_s);
    mServer->setPlaceholderText(i18nc("@info:placeholder", "cloud.example.org"));
    form->addRow(i18nc("@label:textbox", "&Server:"), mServer);
    layout->addLayout(form);
    mSignIn->setObjectName(u"nextcloudSignIn"_s);
    mSignIn->setEnabled(false);
    layout->addWidget(mSignIn, 0, Qt::AlignLeft);

    mStatus->setObjectName(u"nextcloudStatus"_s);
    mStatus->setWordWrap(true);
    mStatus->setOpenExternalLinks(true);
    mStatus->setTextInteractionFlags(Qt::TextBrowserInteraction);
    layout->addWidget(mStatus);

    mServices->setObjectName(u"nextcloudServices"_s);
    mServices->setAccessibleName(i18nc("@info:whatsthis", "Services to sync"));
    mServices->hide();
    layout->addWidget(mServices, 1);

    auto buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    mAdd = buttons->button(QDialogButtonBox::Ok);
    mAdd->setText(i18nc("@action:button", "Add Account"));
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);

    connect(mServer, &QLineEdit::textChanged, this, [this]() {
        // A new address needs a new sign-in.
        if (!mCredentials.appPassword.isEmpty()) {
            mCredentials = {};
            mServices->clear();
            mServices->hide();
            setStatus(QString());
        }
        updateButtons();
    });
    connect(mServer, &QLineEdit::returnPressed, this, [this]() {
        if (mSignIn->isEnabled()) {
            signIn();
        }
    });
    connect(mSignIn, &QPushButton::clicked, this, &NextcloudAccountDialog::signIn);
    connect(mServices, &QListWidget::itemChanged, this, &NextcloudAccountDialog::updateButtons);
    connect(mFlow, &NextcloudSignIn::LoginFlow::loginPageReady, this, [this](const QUrl &page) {
        mOpenUrl(page);
        setStatus(i18nc("@info %1 is a link to the sign-in page",
                        "Grant access in the browser window that opened. If none did, <a href=\"%1\">open the sign-in page</a>.",
                        page.toString(QUrl::FullyEncoded).toHtmlEscaped()));
    });
    connect(mFlow, &NextcloudSignIn::LoginFlow::failed, this, [this](const QString &message) {
        setStatus(message.toHtmlEscaped());
        mServer->setEnabled(true);
        updateButtons();
    });
    connect(mFlow, &NextcloudSignIn::LoginFlow::succeeded, this, [this](const NextcloudSignIn::Credentials &credentials) {
        mCredentials = credentials;
        setStatus(i18nc("@info", "Signed in. Checking what the server offers…"));
        checkServer();
    });
    updateButtons();
    resize(480, 420);
}

NextcloudAccountDialog::~NextcloudAccountDialog() = default;

void NextcloudAccountDialog::setOpenUrl(std::function<void(const QUrl &)> openUrl)
{
    mOpenUrl = std::move(openUrl);
}

void NextcloudAccountDialog::setPollInterval(int milliseconds)
{
    mFlow->setPollInterval(milliseconds);
}

NextcloudSignIn::Credentials NextcloudAccountDialog::credentials() const
{
    return mCredentials;
}

void NextcloudAccountDialog::useSignIn(const NextcloudSignIn::Credentials &credentials)
{
    mFlow->cancel();
    mFixedSignIn = true;
    {
        // Typing a new address forgets the sign-in; this one is given.
        const QSignalBlocker blocker(mServer);
        mServer->setText(credentials.server.toString());
    }
    mServer->setEnabled(false);
    mSignIn->hide();
    mCredentials = credentials;
    setStatus(i18nc("@info", "Checking what the server offers…"));
    checkServer();
    updateButtons();
}

void NextcloudAccountDialog::checkServer()
{
    NextcloudSignIn::checkServer(mNetwork, mCredentials, this, [this](const QString &error, const NextcloudSignIn::ServerInfo &info) {
        if (!error.isEmpty()) {
            mCredentials = {};
            setStatus(error.toHtmlEscaped());
            mServer->setEnabled(!mFixedSignIn);
            updateButtons();
            return;
        }
        showServices(info);
    });
}

void NextcloudAccountDialog::setUnavailable(NextcloudSignIn::Service service, const QString &note)
{
    mUnavailable.insert(service, note);
}

QSet<NextcloudSignIn::Service> NextcloudAccountDialog::chosenServices() const
{
    QSet<NextcloudSignIn::Service> chosen;
    for (int row = 0; row < mServices->count(); ++row) {
        const QListWidgetItem *item = mServices->item(row);
        if ((item->flags() & Qt::ItemIsEnabled) && item->checkState() == Qt::Checked) {
            chosen.insert(static_cast<NextcloudSignIn::Service>(item->data(serviceRole).toInt()));
        }
    }
    return chosen;
}

void NextcloudAccountDialog::signIn()
{
    const QUrl server = NextcloudSignIn::normalizedServer(mServer->text());
    mCredentials = {};
    mServices->clear();
    mServices->hide();
    mServer->setEnabled(false);
    mSignIn->setEnabled(false);
    setStatus(i18nc("@info", "Starting the sign-in…"));
    mFlow->start(server);
    updateButtons();
}

void NextcloudAccountDialog::showServices(const NextcloudSignIn::ServerInfo &info)
{
    setStatus(i18nc("@info %1 is the user, %2 the server, %3 the Nextcloud version",
                    "Signed in as %1 on %2 (Nextcloud %3). Choose what to keep on this computer:",
                    mCredentials.user.toHtmlEscaped(),
                    mCredentials.server.host().toHtmlEscaped(),
                    info.version.toHtmlEscaped()));
    const QSignalBlocker blocker(mServices);
    mServices->clear();
    const QList<NextcloudSignIn::Offer> offers = NextcloudSignIn::offers(info);
    for (NextcloudSignIn::Offer offer : offers) {
        if (offer.supported && mUnavailable.contains(offer.service)) {
            offer.supported = false;
            offer.note = mUnavailable.value(offer.service);
        }
        auto item =
            new QListWidgetItem(offer.note.isEmpty() ? offer.name : i18nc("@item service and why it cannot be chosen", "%1 (%2)", offer.name, offer.note),
                                mServices);
        item->setData(serviceRole, static_cast<int>(offer.service));
        // Every service the app can sync starts selected.
        item->setFlags(offer.supported ? (Qt::ItemIsEnabled | Qt::ItemIsUserCheckable) : Qt::NoItemFlags);
        item->setCheckState(offer.supported ? Qt::Checked : Qt::Unchecked);
    }
    mServices->show();
    mServer->setEnabled(!mFixedSignIn);
    updateButtons();
}

void NextcloudAccountDialog::updateButtons()
{
    mSignIn->setEnabled(mServer->isEnabled() && NextcloudSignIn::normalizedServer(mServer->text()).isValid());
    mAdd->setEnabled(!mCredentials.appPassword.isEmpty() && !chosenServices().isEmpty());
}

void NextcloudAccountDialog::setStatus(const QString &text)
{
    mStatus->setText(text);
}
} // namespace KMail

#include "moc_nextcloudaccountdialog.cpp"
