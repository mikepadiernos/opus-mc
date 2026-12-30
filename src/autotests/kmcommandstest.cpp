/*
  SPDX-FileCopyrightText: 2016 Sandro Knauß <sknauss@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "kmcommandstest.h"
#include "editor/composer.h"
#include "kmcommands.h"
#include "kmkernel.h"
#include <KIdentityManagementCore/Identity>
#include <KIdentityManagementCore/IdentityManager>

#include <Akonadi/Collection>
#include <Akonadi/Item>

#include <KMime/Message>

#include <KMainWindow>

#include <Libkleo/KeyCache>

#include <gpgme++/key.h>
#include <gpgme.h>

#include <akonadi/qtest_akonadi.h>

#include <QLabel>
#include <QPointer>
#include <QTest>

#include <chrono>
#include <cstdlib>
#include <cstring>

using namespace Qt::Literals::StringLiterals;
using namespace std::chrono_literals;

namespace
{
// Signing keys of the test identities. The composer offers signing only with
// a key it finds in the key ring, so these go into Kleo's key cache.
constexpr const char defaultSigningKey[] = "123456789";
constexpr const char secundusSigningKey[] = "234567890";
constexpr const char dreiSigningKey[] = "345678901";

GpgME::Key createSigningKey(const QByteArray &uid, const QByteArray &keyId)
{
    gpgme_key_t key = nullptr;
    gpgme_key_from_uid(&key, uid.constData());
    Q_ASSERT(key);
    Q_ASSERT(key->uids);
    key->fpr = strdup(keyId.rightJustified(40, '0').constData());
    key->can_sign = 1;
    key->has_sign = 1;
    key->secret = 1;
    key->uids->validity = GPGME_VALIDITY_FULL;
    auto subkey = static_cast<gpgme_subkey_t>(calloc(1, sizeof(*key->subkeys)));
    subkey->timestamp = 123456789;
    subkey->keyid = strdup(keyId.constData());
    subkey->can_sign = 1;
    key->subkeys = subkey;
    key->_last_subkey = subkey;
    return GpgME::Key(key, false);
}

KMail::Composer *findComposer()
{
    const auto windows = KMainWindow::memberList();
    for (KMainWindow *window : windows) {
        if (auto composer = qobject_cast<KMail::Composer *>(window)) {
            return composer;
        }
    }
    return nullptr;
}
}

Akonadi::Item createItem(const KIdentityManagementCore::Identity &ident)
{
    QByteArray data
        = "From: Konqui <konqui@kde.org>\n"
          "To: Friends <friends@kde.org>\n"
          "Date: Sun, 21 Mar 1993 23:56:48 -0800 (PST)\n"
          "Subject: Sample message\n"
          "MIME-Version: 1.0\n"
          "X-KMail-Identity: "_ba + QByteArray::number(ident.uoid()) + "\n"
                                                                    "Content-type: text/plain; charset=us-ascii\n"
                                                                    "\n"
                                                                    "\n"
                                                                    "This is explicitly typed plain US-ASCII text.\n"
                                                                    "It DOES end with a linebreak.\n"
                                                                    "\n";

    std::shared_ptr<KMime::Message> msgPtr = std::shared_ptr<KMime::Message>(new KMime::Message());
    Akonadi::Item item;
    Akonadi::Collection col(0);
    msgPtr->setContent(data);
    msgPtr->parse();
    item.setPayload<std::shared_ptr<KMime::Message>>(msgPtr);
    item.setParentCollection(col);

    return item;
}

KMCommandsTest::KMCommandsTest(QObject *parent)
    : QObject(parent)
    , mKernel(new KMKernel(parent))
{
}

KMCommandsTest::~KMCommandsTest()
{
    delete mKernel;
}

void KMCommandsTest::initTestCase()
{
    const KIdentityManagementCore::Identity &def = mKernel->identityManager()->defaultIdentity();
    KIdentityManagementCore::Identity &i1 = mKernel->identityManager()->modifyIdentityForUoid(def.uoid());
    i1.setIdentityName(u"default"_s);
    mKernel->identityManager()->newFromScratch(u"test2"_s);
    mKernel->identityManager()->newFromScratch(u"test3"_s);
    mKernel->identityManager()->commit();

    // Keep a reference, so the cache and its test keys outlive each composer.
    mKeyCache = Kleo::KeyCache::mutableInstance();
    mKeyCache->setKeys({
        createSigningKey("default <firstname.lastname@example.com>", defaultSigningKey),
        createSigningKey("second <secundus@example.com>", secundusSigningKey),
        createSigningKey("third <drei@example.com>", dreiSigningKey),
    });
}

void KMCommandsTest::resetIdentities()
{
    // Each identity overrides the global crypto defaults, so its own auto-sign
    // setting applies. Without the override the composer follows the global
    // "sign all messages" setting, which is on by default.
    KIdentityManagementCore::Identity &i1 = mKernel->identityManager()->modifyIdentityForName(u"default"_s);
    i1.setFullName(u"default"_s);
    i1.setPrimaryEmailAddress(u"firstname.lastname@example.com"_s);
    i1.setPGPSigningKey(defaultSigningKey);
    i1.setEncryptionOverride(true);
    i1.setPgpAutoSign(true);
    KIdentityManagementCore::Identity &i2 = mKernel->identityManager()->modifyIdentityForName(u"test2"_s);
    i2.setFullName(u"second"_s);
    i2.setPrimaryEmailAddress(u"secundus@example.com"_s);
    i2.setPGPSigningKey(secundusSigningKey);
    i2.setEncryptionOverride(true);
    i2.setPgpAutoSign(false);
    KIdentityManagementCore::Identity &i3 = mKernel->identityManager()->modifyIdentityForName(u"test3"_s);
    i3.setFullName(u"third"_s);
    i3.setPrimaryEmailAddress(u"drei@example.com"_s);
    i3.setPGPSigningKey(dreiSigningKey);
    i3.setEncryptionOverride(true);
    i3.setPgpAutoSign(true);
    mKernel->identityManager()->commit();
}

KMail::Composer *KMCommandsTest::waitForComposer()
{
    // Reply commands build the reply in a job and open the composer when the
    // job is done. Wait for the composer itself: KMKernel::mainWin() would
    // create a main window, which has no crypto indicators.
    KMail::Composer *composer = nullptr;
    const bool found = QTest::qWaitFor(
        [&composer]() {
            composer = findComposer();
            return composer != nullptr;
        },
        30s);
    return found ? composer : nullptr;
}

void KMCommandsTest::verifyEncryption(bool encrypt)
{
    const KMail::Composer *composer = waitForComposer();
    QVERIFY(composer);
    auto encryption = composer->findChild<QLabel *>(u"encryptionindicator"_s);
    QVERIFY(encryption);
    QCOMPARE(encryption->isVisible(), encrypt);
}

void KMCommandsTest::verifySignature(bool sign)
{
    const KMail::Composer *composer = waitForComposer();
    QVERIFY(composer);
    auto signature = composer->findChild<QLabel *>(u"signatureindicator"_s);
    QVERIFY(signature);
    QCOMPARE(signature->isVisible(), sign);
}

void KMCommandsTest::testMailtoReply()
{
    resetIdentities();
    {
        // default has auto sign set -> verifySignature = true
        const KIdentityManagementCore::Identity &ident = mKernel->identityManager()->defaultIdentity();
        Akonadi::Item item(createItem(ident));

        auto cmd(new KMMailtoReplyCommand(nullptr, QUrl(u"mailto:test@example.com"_s), item, QString()));
        cmd->start();
        verifySignature(true);
        waitForMainWindowToClose();
    }
    {
        // secundus has no auto sign set -> verifySignature = false
        const KIdentityManagementCore::Identity &ident = mKernel->identityManager()->identityForAddress(u"secundus@example.com"_s);
        Akonadi::Item item(createItem(ident));

        auto cmd(new KMMailtoReplyCommand(nullptr, QUrl(u"mailto:test@example.com"_s), item, QString()));
        cmd->start();
        verifySignature(false);
        waitForMainWindowToClose();
    }
    {
        // drei has auto sign set -> verifySignature = true
        const KIdentityManagementCore::Identity &ident = mKernel->identityManager()->identityForAddress(u"drei@example.com"_s);
        Akonadi::Item item(createItem(ident));

        auto cmd(new KMMailtoReplyCommand(nullptr, QUrl(u"mailto:test@example.com"_s), item, QString()));
        cmd->start();
        verifySignature(true);
        waitForMainWindowToClose();
    }
}

void KMCommandsTest::testReply()
{
    resetIdentities();
    {
        // default has auto sign set -> verifySignature = true
        const KIdentityManagementCore::Identity &ident = mKernel->identityManager()->defaultIdentity();
        Akonadi::Item item(createItem(ident));

        auto cmd(new KMReplyCommand(nullptr, item, MessageComposer::ReplyAll));
        cmd->start();
        verifySignature(true);
        waitForMainWindowToClose();
    }
    {
        // secundus has no auto sign set -> verifySignature = false
        const KIdentityManagementCore::Identity &ident = mKernel->identityManager()->identityForAddress(u"secundus@example.com"_s);
        Akonadi::Item item(createItem(ident));

        auto cmd(new KMReplyCommand(nullptr, item, MessageComposer::ReplyAll));
        cmd->start();
        verifySignature(false);
        waitForMainWindowToClose();
    }
    {
        // drei has auto sign set -> verifySignature = true
        const KIdentityManagementCore::Identity &ident = mKernel->identityManager()->identityForAddress(u"drei@example.com"_s);
        Akonadi::Item item(createItem(ident));

        auto cmd(new KMReplyCommand(nullptr, item, MessageComposer::ReplyAll));
        cmd->start();
        verifySignature(true);
        waitForMainWindowToClose();
    }
}

void KMCommandsTest::testReplyWithoutDefaultGPGSign()
{
    resetIdentities();
    KIdentityManagementCore::Identity &i1 = mKernel->identityManager()->modifyIdentityForName(u"default"_s);
    i1.setPgpAutoSign(false);
    mKernel->identityManager()->commit();

    {
        // default has auto sign set -> verifySignature = true
        const KIdentityManagementCore::Identity &ident = mKernel->identityManager()->defaultIdentity();
        Akonadi::Item item(createItem(ident));

        auto cmd(new KMReplyCommand(nullptr, item, MessageComposer::ReplyAll));
        cmd->start();
        verifySignature(false);
        waitForMainWindowToClose();
    }
    {
        // secundus has no auto sign set -> verifySignature = false
        const KIdentityManagementCore::Identity &ident = mKernel->identityManager()->identityForAddress(u"secundus@example.com"_s);
        Akonadi::Item item(createItem(ident));

        auto cmd(new KMReplyCommand(nullptr, item, MessageComposer::ReplyAll));
        cmd->start();
        verifySignature(false);
        waitForMainWindowToClose();
    }
    {
        // drei has auto sign set -> verifySignature = true
        const KIdentityManagementCore::Identity &ident = mKernel->identityManager()->identityForAddress(u"drei@example.com"_s);
        Akonadi::Item item(createItem(ident));

        auto cmd(new KMReplyCommand(nullptr, item, MessageComposer::ReplyAll));
        cmd->start();
        verifySignature(true);
        waitForMainWindowToClose();
    }
}

void KMCommandsTest::testSendAgain()
{
    resetIdentities();
    {
        const KIdentityManagementCore::Identity &ident = mKernel->identityManager()->defaultIdentity();
        Akonadi::Item item(createItem(ident));

        auto cmd(new KMResendMessageCommand(nullptr, item));
        cmd->start();
        QVERIFY(!cmd->retrievedMsgs().isEmpty());
        QVERIFY(waitForComposer());
        waitForMainWindowToClose();
    }
}

void KMCommandsTest::waitForMainWindowToClose()
{
    // Close every window, so the next case finds only its own composer. A
    // modified composer would ask whether to save the message, which blocks.
    const auto windows = KMainWindow::memberList();
    for (KMainWindow *window : windows) {
        if (auto composer = qobject_cast<KMail::Composer *>(window)) {
            composer->setModified(false);
        }
        QPointer<KMainWindow> guard(window);
        window->close();
        QVERIFY(QTest::qWaitFor(
            [&guard]() {
                return guard.isNull();
            },
            10s));
    }
}

int main(int argc, char *argv[])
{
    // akonaditest provides isolated XDG directories and the server socket;
    // QStandardPaths test mode or another XDG_CONFIG_HOME would hide them.
    AkonadiTest::checkTestIsIsolated();
    qputenv("LC_ALL", "C");
    QApplication app(argc, argv);
    app.setAttribute(Qt::AA_Use96Dpi, true);
    KMCommandsTest tc;
    return QTest::qExec(&tc, argc, argv);
}

#include "moc_kmcommandstest.cpp"
