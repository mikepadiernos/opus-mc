/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "feedfetcher.h"

#include <QDialog>

#include <functional>

class KMessageWidget;
class QCheckBox;
class QComboBox;
class QDialogButtonBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;

namespace KMail
{
/** What a download of an address the user typed turned out to be. */
struct FeedProbeResult {
    enum class Kind {
        /** An RSS or Atom feed. */
        Feed,
        /** A web page that advertises one or more feeds. */
        Page,
        /** Neither, or the download failed; see error. */
        Failed,
    };
    Kind kind = Kind::Failed;
    /** For a feed, its address after redirects. */
    QUrl address;
    /** For a feed, its own title; may be empty. */
    QString title;
    /** For a page, the feeds it advertises, in page order. */
    QList<QUrl> candidates;
    QString error;
    /** The download failed because the server wants a user name and password, or refused them. */
    bool authenticationRequired = false;
};

/** Classifies the download @p result of @p requested. */
[[nodiscard]] FeedProbeResult probeFeed(const QUrl &requested, const OpusMC::Feeds::FetchResult &result);

/**
 * Subscribes to a feed, as in Nextcloud News.
 *
 * The user enters a feed or web page address and chooses Find. A feed shows
 * its title; a page lists the feeds it advertises to choose from, and one with
 * a single feed opens it directly. The name starts as the feed's title and can
 * be changed, and the feed goes into one of the offered locations: a source's
 * top level or one of its folders. Subscribe is enabled once a
 * feed has been found and has a name.
 */
class NewsSubscribeDialog final : public QDialog
{
    Q_OBJECT
public:
    /** Downloads an address, with credentials when they are not empty, and calls the callback once with the result. */
    using Download =
        std::function<void(const QUrl &address, const OpusMC::Feeds::Credentials &credentials, std::function<void(const OpusMC::Feeds::FetchResult &)> done)>;

    /**
     * @param locations names of the places the feed may go, such as
     *        "Local Feeds" and "Local Feeds › Tech"; the first is chosen first.
     * @param download how addresses are downloaded; a FeedFetcher when empty.
     */
    explicit NewsSubscribeDialog(const QStringList &locations, const Download &download = {}, QWidget *parent = nullptr);
    ~NewsSubscribeDialog() override;

    /** Fills in the address field, for example from the clipboard. */
    void setAddress(const QString &address);

    /** Downloads the address in the field and shows what it is. */
    void find();

    /** Returns the chosen feed's address; empty until a feed is found. */
    [[nodiscard]] QUrl feedAddress() const;
    [[nodiscard]] QString feedName() const;
    /** Returns the position of the chosen location in the list given to the constructor. */
    [[nodiscard]] int location() const;

    /** Returns the user name and password to use, or empty credentials when the feed needs none. */
    [[nodiscard]] OpusMC::Feeds::Credentials credentials() const;

private:
    void probe(const QUrl &address);
    void showResult(const QUrl &requested, const FeedProbeResult &result);
    void resetFound();
    void updateSubscribeButton();

    Download mDownload;
    OpusMC::Feeds::FeedFetcher *mFetcher = nullptr;
    QLineEdit *const mAddress;
    QPushButton *const mFindButton;
    KMessageWidget *const mMessage;
    QLabel *const mCandidatesLabel;
    QListWidget *const mCandidates;
    QLineEdit *const mName;
    QComboBox *const mFolder;
    QCheckBox *const mNeedsPassword;
    QLineEdit *const mUser;
    QLineEdit *const mPassword;
    QDialogButtonBox *const mButtons;
    QUrl mFound;
    /** Increases with each download, so a late answer to an earlier one is ignored. */
    int mRequest = 0;
};
} // namespace KMail
