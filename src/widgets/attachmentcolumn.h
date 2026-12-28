/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QByteArray>
#include <QList>
#include <QString>
#include <QWidget>

#include <memory>

class QLabel;
class QListWidget;
class QPlainTextEdit;
class QPushButton;
class QScrollArea;
class QStackedWidget;
class QTemporaryDir;

namespace KMail
{
/**
 * A message's attachments as a column (docs/development/layout.md, "Message
 * attachments and preview"): the list, and a preview of the chosen one to its
 * right. Choosing an attachment only previews it: images are drawn from their
 * data, text is shown as text, and nothing is run or opened. Open and Save
 * As are separate buttons; files that could run as programs are only saved.
 */
class AttachmentColumn : public QWidget
{
    Q_OBJECT
public:
    struct Attachment {
        QString name;
        QString mimeType;
        QByteArray data;
    };

    enum class Kind {
        Image,
        Text,
        Other,
    };

    explicit AttachmentColumn(QWidget *parent = nullptr);
    ~AttachmentColumn() override;

    /** Lists @p attachments of the message with item id @p message, choosing the first. */
    void setAttachments(qint64 message, const QString &title, const QList<Attachment> &attachments);
    /** Says why the message's attachments cannot be listed, such as while it is still loading or offline. */
    void setUnavailable(qint64 message, const QString &reason);
    /** Empties the column, for when another message is chosen. */
    void clear();

    [[nodiscard]] qint64 message() const;
    [[nodiscard]] int count() const;
    /** Gives the list focus. */
    void focusList();

    /** What preview @p mimeType gets. */
    [[nodiscard]] static Kind kindOf(const QString &mimeType);
    /** Whether @p name of type @p mimeType may be opened in another application, rather than only saved. */
    [[nodiscard]] static bool mayOpen(const QString &name, const QString &mimeType);
    /** Images are previewed up to this many bytes, and text up to this many characters. */
    static constexpr qsizetype imageLimit = 32 * 1024 * 1024;
    static constexpr qsizetype textLimit = 256 * 1024;

Q_SIGNALS:
    /** The column's Close button was pressed. */
    void closeRequested();

private:
    void showAttachment(int row);
    void openCurrent();
    void saveCurrent();

    QLabel *const mTitle;
    QListWidget *const mList;
    QStackedWidget *const mPreview;
    QScrollArea *const mImageArea;
    QLabel *const mImage;
    QPlainTextEdit *const mText;
    QLabel *const mInfo;
    QPushButton *const mOpenButton;
    QPushButton *const mSaveButton;
    QList<Attachment> mAttachments;
    qint64 mMessage = -1;
    std::unique_ptr<QTemporaryDir> mOpened;
};
} // namespace KMail
