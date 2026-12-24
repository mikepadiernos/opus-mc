/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "senderavatarstrip.h"

#include <KLocalizedString>

#include <QAbstractItemView>
#include <QApplication>
#include <QBoxLayout>
#include <QHelpEvent>
#include <QItemSelectionModel>
#include <QMouseEvent>
#include <QPainter>
#include <QToolTip>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
namespace
{
constexpr auto stripProperty = "opusmc_senderAvatarStrip";
constexpr int margin = 3;
}

SenderPhotoProvider::~SenderPhotoProvider() = default;

SenderAvatarStrip::SenderAvatarStrip(QAbstractItemView *view, SenderFunction sender, SenderPhotoProvider *photos, QWidget *parent)
    : QWidget(parent)
    , mView(view)
    , mSender(std::move(sender))
    , mPhotos(photos)
{
    setObjectName(u"senderAvatarStrip"_s);
    setFocusPolicy(Qt::NoFocus);
    setAccessibleName(i18nc("@info accessible name", "Sender pictures"));
    setAutoFillBackground(true);
    setBackgroundRole(QPalette::Base);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Preferred);
    // The list paints when its rows move, scroll, or change; the strip follows.
    view->viewport()->installEventFilter(this);
    view->installEventFilter(this);
    if (mPhotos) {
        connect(mPhotos, &SenderPhotoProvider::changed, this, qOverload<>(&QWidget::update));
    }
}

SenderAvatarStrip *SenderAvatarStrip::install(QAbstractItemView *view, SenderFunction sender, SenderPhotoProvider *photos)
{
    if (!view) {
        return nullptr;
    }
    if (auto existing = of(view)) {
        return existing;
    }
    QWidget *parent = view->parentWidget();
    auto row = new QWidget(parent);
    row->setObjectName(u"senderAvatarRow"_s);
    auto layout = new QHBoxLayout(row);
    layout->setContentsMargins({});
    layout->setSpacing(0);
    if (parent && parent->layout()) {
        // The row takes the list's place, with its stretch.
        delete parent->layout()->replaceWidget(view, row);
    } else {
        row->setGeometry(view->geometry());
    }
    auto strip = new SenderAvatarStrip(view, std::move(sender), photos, row);
    layout->addWidget(strip);
    layout->addWidget(view, 1);
    row->show();
    view->setProperty(stripProperty, QVariant::fromValue(static_cast<QObject *>(strip)));
    return strip;
}

SenderAvatarStrip *SenderAvatarStrip::of(const QAbstractItemView *view)
{
    return view ? qobject_cast<SenderAvatarStrip *>(view->property(stripProperty).value<QObject *>()) : nullptr;
}

SenderAvatar::Shape SenderAvatarStrip::shape() const
{
    return mShape;
}

void SenderAvatarStrip::setShape(SenderAvatar::Shape shape)
{
    if (mShape != shape) {
        mShape = shape;
        update();
    }
}

void SenderAvatarStrip::setOutgoing(std::function<bool()> outgoing)
{
    mOutgoing = std::move(outgoing);
    update();
}

int SenderAvatarStrip::avatarSize() const
{
    // About the height of a line of the list's text, a little larger.
    return (mView ? mView->fontMetrics().height() : fontMetrics().height()) + 4;
}

QSize SenderAvatarStrip::sizeHint() const
{
    return {avatarSize() + 2 * margin, 0};
}

QModelIndex SenderAvatarStrip::indexAt(int y) const
{
    if (!mView) {
        return {};
    }
    return mView->indexAt(QPoint(1, toViewportY(y)));
}

int SenderAvatarStrip::toViewportY(int y) const
{
    // The list's viewport is beside the strip, not inside it: map through the window both share.
    QWidget *viewport = mView->viewport();
    return viewport->mapFrom(window(), mapTo(window(), QPoint(0, y))).y();
}

int SenderAvatarStrip::fromViewportY(int y) const
{
    QWidget *viewport = mView->viewport();
    return mapFrom(window(), viewport->mapTo(window(), QPoint(0, y))).y();
}

QList<SenderAvatarStrip::Avatar> SenderAvatarStrip::avatars() const
{
    QList<Avatar> result;
    if (!mView || !mView->model() || !mSender) {
        return result;
    }
    const bool outgoing = mOutgoing && mOutgoing();
    QWidget *viewport = mView->viewport();
    const int size = avatarSize();
    for (int y = 0; y < viewport->height();) {
        const QModelIndex index = mView->indexAt(QPoint(1, y));
        if (!index.isValid()) {
            break;
        }
        const QRect row = mView->visualRect(index);
        if (row.height() <= 0) {
            break;
        }
        const Sender sender = mSender(index, outgoing);
        if (!sender.address.isEmpty() || !sender.name.isEmpty()) {
            const int side = std::min(size, row.height() - 2);
            const int top = fromViewportY(row.top());
            Avatar avatar;
            avatar.index = index;
            avatar.rect = QRect((width() - side) / 2, top + (row.height() - side) / 2, side, side);
            avatar.sender = sender;
            const bool organization = mPhotos && !sender.address.isEmpty() && mPhotos->isOrganization(sender.address);
            avatar.initials = SenderAvatar::initials(sender.name, sender.address, organization);
            avatar.hasPhoto = mPhotos && !sender.address.isEmpty() && !mPhotos->photo(sender.address).isNull();
            result.append(avatar);
        }
        y = row.bottom() + 1;
    }
    return result;
}

void SenderAvatarStrip::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event)
    QPainter painter(this);
    const QList<Avatar> shown = avatars();
    for (const Avatar &avatar : shown) {
        const QImage photo = avatar.hasPhoto ? mPhotos->photo(avatar.sender.address) : QImage();
        const QString key = avatar.sender.address.isEmpty() ? avatar.sender.name : avatar.sender.address;
        SenderAvatar::paint(&painter, avatar.rect, mShape, photo, avatar.initials, SenderAvatar::background(key), font());
    }
}

void SenderAvatarStrip::mousePressEvent(QMouseEvent *event)
{
    const QModelIndex index = indexAt(event->position().toPoint().y());
    if (!mView || !index.isValid() || event->button() != Qt::LeftButton) {
        QWidget::mousePressEvent(event);
        return;
    }
    // As a click on the row: Ctrl adds or removes it, otherwise it becomes the selection.
    const QItemSelectionModel::SelectionFlags flags = (event->modifiers() & Qt::ControlModifier)
        ? QItemSelectionModel::Toggle | QItemSelectionModel::Rows
        : QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows;
    mView->setFocus(Qt::MouseFocusReason);
    mView->selectionModel()->setCurrentIndex(index, flags);
    event->accept();
}

void SenderAvatarStrip::wheelEvent(QWheelEvent *event)
{
    // Scrolling over the pictures scrolls the list.
    if (mView) {
        QApplication::sendEvent(mView->viewport(), event);
    }
}

bool SenderAvatarStrip::event(QEvent *event)
{
    if (event->type() == QEvent::ToolTip) {
        auto help = static_cast<QHelpEvent *>(event);
        const QList<Avatar> shown = avatars();
        for (const Avatar &avatar : shown) {
            if (avatar.rect.contains(help->pos())) {
                const QString text = avatar.sender.name.isEmpty() ? avatar.sender.address
                    : avatar.sender.address.isEmpty()             ? avatar.sender.name
                                                      : i18nc("@info:tooltip name and email address", "%1 <%2>", avatar.sender.name, avatar.sender.address);
                QToolTip::showText(help->globalPos(), text, this, avatar.rect);
                return true;
            }
        }
        QToolTip::hideText();
        event->ignore();
        return true;
    }
    return QWidget::event(event);
}

bool SenderAvatarStrip::eventFilter(QObject *watched, QEvent *event)
{
    if (!mView) {
        return false;
    }
    if (watched == mView->viewport() && event->type() == QEvent::Paint) {
        update();
    } else if (watched == mView && (event->type() == QEvent::FontChange || event->type() == QEvent::StyleChange)) {
        updateGeometry();
        update();
    }
    return false;
}
} // namespace KMail

#include "moc_senderavatarstrip.cpp"
