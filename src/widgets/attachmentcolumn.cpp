/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "attachmentcolumn.h"

#include <KLocalizedString>

#include <QBuffer>
#include <QDesktopServices>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QImageReader>
#include <QLabel>
#include <QListWidget>
#include <QLocale>
#include <QMessageBox>
#include <QMimeDatabase>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSaveFile>
#include <QScrollArea>
#include <QSplitter>
#include <QStackedWidget>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QToolButton>
#include <QUrl>
#include <QVBoxLayout>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
namespace
{
/** Types that run as programs, or start them, when opened. */
const QStringList &runnableTypes()
{
    static const QStringList types{u"application/x-executable"_s,
                                   u"application/x-sharedlib"_s,
                                   u"application/x-shellscript"_s,
                                   u"application/x-desktop"_s,
                                   u"application/x-ms-dos-executable"_s,
                                   u"application/x-msdownload"_s,
                                   u"application/x-msi"_s,
                                   u"application/x-ms-shortcut"_s,
                                   u"application/vnd.microsoft.portable-executable"_s,
                                   u"application/x-perl"_s,
                                   u"text/x-python"_s,
                                   u"application/x-java-archive"_s,
                                   u"application/javascript"_s,
                                   u"text/javascript"_s,
                                   u"application/x-bat"_s,
                                   u"application/x-appimage"_s,
                                   u"application/vnd.flatpak.ref"_s};
    return types;
}

bool runs(const QMimeType &type)
{
    if (!type.isValid()) {
        return false;
    }
    const QStringList &types = runnableTypes();
    return std::any_of(types.cbegin(), types.cend(), [&type](const QString &name) {
        return type.inherits(name);
    });
}

/** A file name without folders, so saving or opening never writes outside the chosen place. */
QString safeName(const QString &name)
{
    QString base = QFileInfo(name).fileName();
    base.remove(u'/');
    base.remove(u'\\');
    if (base.isEmpty() || base == "."_L1 || base == ".."_L1) {
        base = i18nc("@item a file name for an attachment without one", "attachment");
    }
    return base;
}
}

AttachmentColumn::AttachmentColumn(QWidget *parent)
    : QWidget(parent)
    , mTitle(new QLabel(this))
    , mList(new QListWidget(this))
    , mPreview(new QStackedWidget(this))
    , mImageArea(new QScrollArea(this))
    , mImage(new QLabel(this))
    , mText(new QPlainTextEdit(this))
    , mInfo(new QLabel(this))
    , mOpenButton(new QPushButton(QIcon::fromTheme(u"document-open-symbolic"_s), i18nc("@action:button", "Open"), this))
    , mSaveButton(new QPushButton(QIcon::fromTheme(u"document-save-as-symbolic"_s), i18nc("@action:button", "Save As…"), this))
{
    setObjectName(u"attachmentColumn"_s);
    setAccessibleName(i18nc("@info:whatsthis", "Attachments"));
    mTitle->setObjectName(u"attachmentTitle"_s);
    QFont font = mTitle->font();
    font.setBold(true);
    mTitle->setFont(font);
    mTitle->setWordWrap(true);
    auto close = new QToolButton(this);
    close->setObjectName(u"attachmentClose"_s);
    close->setIcon(QIcon::fromTheme(u"window-close-symbolic"_s));
    close->setToolTip(i18nc("@info:tooltip", "Close the attachments"));
    close->setAccessibleName(i18nc("@action:button", "Close"));
    close->setAutoRaise(true);
    connect(close, &QToolButton::clicked, this, &AttachmentColumn::closeRequested);

    mList->setObjectName(u"attachmentList"_s);
    mList->setAccessibleName(i18nc("@info:whatsthis", "Attachments"));
    mTitle->setBuddy(mList);
    connect(mList, &QListWidget::currentRowChanged, this, &AttachmentColumn::showAttachment);
    // Enter or a double-click is an explicit Open; choosing only previews.
    connect(mList, &QListWidget::itemActivated, this, &AttachmentColumn::openCurrent);

    mImage->setObjectName(u"attachmentImage"_s);
    mImage->setAlignment(Qt::AlignCenter);
    mImageArea->setWidget(mImage);
    mImageArea->setWidgetResizable(true);
    mImageArea->setFrameShape(QFrame::NoFrame);
    mText->setObjectName(u"attachmentText"_s);
    mText->setReadOnly(true);
    mText->setLineWrapMode(QPlainTextEdit::WidgetWidth);
    mInfo->setObjectName(u"attachmentInfo"_s);
    mInfo->setAlignment(Qt::AlignCenter);
    mInfo->setWordWrap(true);
    mPreview->addWidget(mImageArea);
    mPreview->addWidget(mText);
    mPreview->addWidget(mInfo);

    mOpenButton->setObjectName(u"attachmentOpen"_s);
    mSaveButton->setObjectName(u"attachmentSave"_s);
    connect(mOpenButton, &QPushButton::clicked, this, &AttachmentColumn::openCurrent);
    connect(mSaveButton, &QPushButton::clicked, this, &AttachmentColumn::saveCurrent);

    auto titleRow = new QHBoxLayout;
    titleRow->addWidget(mTitle, 1);
    titleRow->addWidget(close);
    auto previewColumn = new QWidget(this);
    auto previewLayout = new QVBoxLayout(previewColumn);
    previewLayout->setContentsMargins({});
    previewLayout->addWidget(mPreview, 1);
    auto buttons = new QHBoxLayout;
    buttons->addStretch(1);
    buttons->addWidget(mOpenButton);
    buttons->addWidget(mSaveButton);
    previewLayout->addLayout(buttons);
    auto splitter = new QSplitter(Qt::Horizontal, this);
    splitter->setChildrenCollapsible(false);
    splitter->addWidget(mList);
    splitter->addWidget(previewColumn);
    splitter->setStretchFactor(1, 2);
    auto layout = new QVBoxLayout(this);
    layout->setContentsMargins(4, 4, 4, 4);
    layout->addLayout(titleRow);
    layout->addWidget(splitter, 1);
    clear();
}

AttachmentColumn::~AttachmentColumn() = default;

AttachmentColumn::Kind AttachmentColumn::kindOf(const QString &mimeType)
{
    const QMimeType type = QMimeDatabase().mimeTypeForName(mimeType);
    const QString name = type.isValid() ? type.name() : mimeType.toLower();
    if (name.startsWith("image/"_L1)) {
        return Kind::Image;
    }
    if (name.startsWith("text/"_L1) || (type.isValid() && type.inherits(u"text/plain"_s))) {
        return Kind::Text;
    }
    return Kind::Other;
}

bool AttachmentColumn::mayOpen(const QString &name, const QString &mimeType)
{
    const QMimeDatabase database;
    // Both what the message says and what the name says count, since either can be wrong.
    if (runs(database.mimeTypeForName(mimeType))) {
        return false;
    }
    const QList<QMimeType> byName = database.mimeTypesForFileName(name);
    return std::none_of(byName.cbegin(), byName.cend(), runs);
}

void AttachmentColumn::setAttachments(qint64 message, const QString &title, const QList<Attachment> &attachments)
{
    mMessage = message;
    mAttachments = attachments;
    mTitle->setText(title.isEmpty() ? i18ncp("@title", "1 attachment", "%1 attachments", attachments.size())
                                    : i18ncp("@title %2 is a message subject", "1 attachment of “%2”", "%1 attachments of “%2”", attachments.size(), title));
    const QSignalBlocker blocker(mList);
    mList->clear();
    mList->setEnabled(true);
    const QMimeDatabase database;
    for (const Attachment &attachment : attachments) {
        const QMimeType type = database.mimeTypeForName(attachment.mimeType);
        auto item = new QListWidgetItem(QIcon::fromTheme(type.isValid() ? type.iconName() : u"unknown"_s), safeName(attachment.name), mList);
        item->setToolTip(i18nc("@info:tooltip %1 is a file type, %2 a size",
                               "%1, %2",
                               type.isValid() ? type.comment() : attachment.mimeType,
                               QLocale().formattedDataSize(attachment.data.size())));
    }
    mList->setCurrentRow(attachments.isEmpty() ? -1 : 0);
    showAttachment(mList->currentRow());
}

void AttachmentColumn::setUnavailable(qint64 message, const QString &reason)
{
    clear();
    mMessage = message;
    mInfo->setText(reason);
    mPreview->setCurrentWidget(mInfo);
}

void AttachmentColumn::clear()
{
    mMessage = -1;
    mAttachments.clear();
    const QSignalBlocker blocker(mList);
    mList->clear();
    mTitle->setText(i18nc("@title", "Attachments"));
    mImage->clear();
    mText->clear();
    mInfo->clear();
    mPreview->setCurrentWidget(mInfo);
    mOpenButton->setEnabled(false);
    mSaveButton->setEnabled(false);
}

qint64 AttachmentColumn::message() const
{
    return mMessage;
}

int AttachmentColumn::count() const
{
    return static_cast<int>(mAttachments.size());
}

void AttachmentColumn::focusList()
{
    mList->setFocus(Qt::OtherFocusReason);
}

void AttachmentColumn::showAttachment(int row)
{
    mImage->clear();
    mText->clear();
    if (row < 0 || row >= mAttachments.size()) {
        mInfo->setText(mAttachments.isEmpty() ? QString() : i18nc("@info", "Choose an attachment to preview it."));
        mPreview->setCurrentWidget(mInfo);
        mOpenButton->setEnabled(false);
        mSaveButton->setEnabled(false);
        return;
    }
    const Attachment &attachment = mAttachments.at(row);
    const bool openable = mayOpen(attachment.name, attachment.mimeType);
    mOpenButton->setEnabled(openable);
    mOpenButton->setToolTip(openable
                                ? i18nc("@info:tooltip", "Open it in the application for this kind of file")
                                : i18nc("@info:tooltip", "This kind of file can run as a program, so it is only saved. Open it yourself if you trust it."));
    mSaveButton->setEnabled(true);
    switch (kindOf(attachment.mimeType)) {
    case Kind::Image:
        if (attachment.data.size() <= imageLimit) {
            QBuffer buffer;
            buffer.setData(attachment.data);
            buffer.open(QIODevice::ReadOnly);
            QImageReader reader(&buffer);
            reader.setAllocationLimit(int(imageLimit / (1024 * 1024)));
            reader.setAutoTransform(true);
            const QImage image = reader.read();
            if (!image.isNull()) {
                const int width = std::max(64, mImageArea->viewport()->width() - 8);
                mImage->setPixmap(QPixmap::fromImage(image.width() > width ? image.scaledToWidth(width, Qt::SmoothTransformation) : image));
                mImage->setAccessibleName(safeName(attachment.name));
                mPreview->setCurrentWidget(mImageArea);
                return;
            }
        }
        break;
    case Kind::Text: {
        // Shown as text only: HTML and other markup are not rendered.
        QString text = QString::fromUtf8(attachment.data.left(textLimit * 4));
        const bool cut = text.size() > textLimit;
        text.truncate(textLimit);
        if (cut) {
            text += u"\n\n"_s + i18nc("@info", "(The rest is not shown. Save the file to see all of it.)");
        }
        mText->setPlainText(text);
        mPreview->setCurrentWidget(mText);
        return;
    }
    case Kind::Other:
        break;
    }
    const QMimeType type = QMimeDatabase().mimeTypeForName(attachment.mimeType);
    mInfo->setText(i18nc("@info %1 is a file name, %2 a file type, %3 a size",
                         "%1\n%2, %3\n\nThere is no preview for this kind of file.",
                         safeName(attachment.name),
                         type.isValid() ? type.comment() : attachment.mimeType,
                         QLocale().formattedDataSize(attachment.data.size())));
    mPreview->setCurrentWidget(mInfo);
}

void AttachmentColumn::openCurrent()
{
    const int row = mList->currentRow();
    if (row < 0 || row >= mAttachments.size()) {
        return;
    }
    const Attachment &attachment = mAttachments.at(row);
    if (!mayOpen(attachment.name, attachment.mimeType)) {
        return;
    }
    if (!mOpened) {
        mOpened = std::make_unique<QTemporaryDir>();
    }
    // A folder of its own for each opened file, so names never clash.
    const QString folder = mOpened->path() + u'/' + QString::number(mMessage) + u'-' + QString::number(row);
    QDir().mkpath(folder);
    const QString path = folder + u'/' + safeName(attachment.name);
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(attachment.data) < 0 || !file.commit()) {
        QMessageBox::warning(this,
                             i18nc("@title:window", "Open Attachment"),
                             i18nc("@info %1 is the error", "The attachment could not be opened: %1", file.errorString()));
        return;
    }
    QFile::setPermissions(path, QFileDevice::ReadOwner);
    QDesktopServices::openUrl(QUrl::fromLocalFile(path));
}

void AttachmentColumn::saveCurrent()
{
    const int row = mList->currentRow();
    if (row < 0 || row >= mAttachments.size()) {
        return;
    }
    const Attachment &attachment = mAttachments.at(row);
    const QString folder = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
    const QString path = QFileDialog::getSaveFileName(this, i18nc("@title:window", "Save Attachment"), folder + u'/' + safeName(attachment.name));
    if (path.isEmpty()) {
        return;
    }
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(attachment.data) < 0 || !file.commit()) {
        QMessageBox::warning(this,
                             i18nc("@title:window", "Save Attachment"),
                             i18nc("@info %1 is the error", "The attachment could not be saved: %1", file.errorString()));
    }
}
} // namespace KMail

#include "moc_attachmentcolumn.cpp"
