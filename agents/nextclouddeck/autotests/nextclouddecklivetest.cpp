/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

/*
 * Opt-in, read-only check against a real Nextcloud Deck server. It is skipped
 * unless OPUS_MC_NEXTCLOUD_URL, OPUS_MC_NEXTCLOUD_USER, and
 * OPUS_MC_NEXTCLOUD_PASSWORD (an app password) are set, so CI never runs it.
 * It lists the boards, then the stacks and cards of one, and maps each card to
 * a to-do. Credentials, titles, and descriptions are never printed.
 */

#include "../deckmapping.h"

#include <QSet>
#include <QTest>

using namespace Qt::Literals::StringLiterals;
using namespace OpusMC::NextcloudDeck;

namespace
{
constexpr int waitMs = 120000;

template<typename Call>
bool run(Call call)
{
    bool called = false;
    call([&called]() {
        called = true;
    });
    return QTest::qWaitFor(
        [&called]() {
            return called;
        },
        waitMs);
}
} // namespace

class NextcloudDeckLiveTest : public QObject
{
    Q_OBJECT
private:
    std::unique_ptr<Client> mClient;
    QList<Board> mBoards;

private Q_SLOTS:
    void initTestCase()
    {
        const QString url = qEnvironmentVariable("OPUS_MC_NEXTCLOUD_URL");
        const QString user = qEnvironmentVariable("OPUS_MC_NEXTCLOUD_USER");
        const QString password = qEnvironmentVariable("OPUS_MC_NEXTCLOUD_PASSWORD");
        if (url.isEmpty() || user.isEmpty() || password.isEmpty()) {
            QSKIP("Set OPUS_MC_NEXTCLOUD_URL, OPUS_MC_NEXTCLOUD_USER, and OPUS_MC_NEXTCLOUD_PASSWORD to check a real server.");
        }
        mClient = std::make_unique<Client>(Account{QUrl(url), user, password});
        mClient->setTimeoutSeconds(waitMs / 1000);
    }

    void boardsList()
    {
        Error result{Error::Kind::Unreachable, 0, u"no answer"_s};
        QVERIFY(run([&](auto finished) {
            mClient->boards([&, finished](const Error &error, const QList<Board> &boards) {
                result = error;
                mBoards = boards;
                finished();
            });
        }));
        QVERIFY2(!result, qPrintable(result.message));
        QSet<qint64> ids;
        for (const Board &board : std::as_const(mBoards)) {
            QVERIFY(board.id > 0);
            QVERIFY(!ids.contains(board.id));
            ids.insert(board.id);
        }
        qInfo() << "Boards" << mBoards.size();
    }

    void cardsMapToTodos()
    {
        const auto board = std::find_if(mBoards.cbegin(), mBoards.cend(), [](const Board &each) {
            return !each.deleted && !each.archived;
        });
        if (board == mBoards.cend()) {
            QSKIP("The account has no open boards.");
        }
        Error result{Error::Kind::Unreachable, 0, u"no answer"_s};
        QList<Stack> stacks;
        QVERIFY(run([&](auto finished) {
            mClient->stacks(board->id, [&, finished](const Error &error, const QList<Stack> &value) {
                result = error;
                stacks = value;
                finished();
            });
        }));
        QVERIFY2(!result, qPrintable(result.message));
        int cards = 0;
        bool hasDone = false;
        for (const Stack &stack : std::as_const(stacks)) {
            QCOMPARE(stack.boardId, board->id);
            for (const Card &card : stack.cards) {
                QCOMPARE(card.stackId, stack.id);
                QVERIFY(card.lastModified > 0);
                const auto todo = todoFromCard(card, stack, cardUid(u"live"_s, card.id));
                QCOMPARE(todo->summary(), card.title);
                QCOMPARE(stackIdOf(todo), stack.id);
                QVERIFY(todoFromICal(toICal(todo)));
                hasDone = hasDone || card.hasDone;
                ++cards;
            }
        }
        qInfo() << "Stacks" << stacks.size() << "cards" << cards << "done field" << hasDone;
    }
};

QTEST_GUILESS_MAIN(NextcloudDeckLiveTest)
#include "nextclouddecklivetest.moc"
