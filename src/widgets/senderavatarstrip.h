/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "senderavatar.h"

#include <QImage>
#include <QList>
#include <QModelIndex>
#include <QPointer>
#include <QRect>
#include <QWidget>

#include <functional>

class QAbstractItemView;

namespace KMail
{
/** Pictures of senders, such as from the address book. Without a provider, every sender gets initials. */
class SenderPhotoProvider : public QObject
{
    Q_OBJECT
public:
    using QObject::QObject;
    ~SenderPhotoProvider() override;

    /** Returns the photo for @p address, or a null image; may start looking it up and emit changed() later. */
    [[nodiscard]] virtual QImage photo(const QString &address) = 0;
    /** Returns whether @p address belongs to a company rather than a person, as far as is known. */
    [[nodiscard]] virtual bool isOrganization(const QString &address) = 0;

Q_SIGNALS:
    /** Photos or what is known about senders changed; pictures are drawn again. */
    void changed();
};

/**
 * The column of sender pictures at the very left of the message list (#425).
 *
 * messagelib's hit test lays out a row's items from both edges of its column,
 * so its content cannot be moved right to make room. The strip stands beside
 * the list instead, and draws a picture level with each message row: the
 * sender's photo, or initials on a color of their own. Group headers get
 * none. Clicking a picture selects its message; hovering names the sender.
 * In outgoing folders the first recipient is shown.
 */
class SenderAvatarStrip : public QWidget
{
    Q_OBJECT
public:
    struct Sender {
        QString name;
        QString address;
    };
    /** Returns the sender of a row, or the first recipient when @p outgoing; nothing for rows that are not messages. */
    using SenderFunction = std::function<Sender(const QModelIndex &index, bool outgoing)>;

    /**
     * Puts a strip beside @p view, or returns the one it has. The view moves
     * into a row with the strip, in the place it had in its parent's layout.
     */
    static SenderAvatarStrip *install(QAbstractItemView *view, SenderFunction sender, SenderPhotoProvider *photos = nullptr);
    /** Returns the strip beside @p view, or nullptr. */
    [[nodiscard]] static SenderAvatarStrip *of(const QAbstractItemView *view);

    [[nodiscard]] SenderAvatar::Shape shape() const;
    void setShape(SenderAvatar::Shape shape);

    /** Sets how the strip knows whether the list shows outgoing mail, such as Sent or Drafts. */
    void setOutgoing(std::function<bool()> outgoing);

    /** One picture: where it is drawn in the strip, and what it shows. */
    struct Avatar {
        QModelIndex index;
        QRect rect;
        Sender sender;
        QString initials;
        bool hasPhoto = false;
    };
    /** Returns the pictures for the rows shown now, top to bottom. */
    [[nodiscard]] QList<Avatar> avatars() const;

    [[nodiscard]] QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    bool event(QEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    SenderAvatarStrip(QAbstractItemView *view, SenderFunction sender, SenderPhotoProvider *photos, QWidget *parent);
    [[nodiscard]] int avatarSize() const;
    [[nodiscard]] QModelIndex indexAt(int y) const;
    [[nodiscard]] int toViewportY(int y) const;
    [[nodiscard]] int fromViewportY(int y) const;

    QPointer<QAbstractItemView> mView;
    SenderFunction mSender;
    QPointer<SenderPhotoProvider> mPhotos;
    std::function<bool()> mOutgoing;
    SenderAvatar::Shape mShape = SenderAvatar::Shape::Circle;
};
} // namespace KMail
