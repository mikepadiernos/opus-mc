/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QTextBrowser>

namespace KMail
{
/**
 * Shows a note's Markdown formatted (#314). Images load only from files under
 * the note's folder; nothing is fetched from the network. A link opens in the
 * default browser only when it is clicked. Links between notes such as
 * [[Plan]] show as links that ask for the note (#329).
 */
class NotePreview : public QTextBrowser
{
    Q_OBJECT
public:
    explicit NotePreview(QWidget *parent = nullptr);
    ~NotePreview() override;

    /** Shows @p markdown, resolving relative image paths against @p folder. */
    void setNote(const QString &markdown, const QString &folder);

    [[nodiscard]] QVariant loadResource(int type, const QUrl &name) override;

Q_SIGNALS:
    /** A link to another note, such as [[Plan#Goals]], was clicked. */
    void noteLinkActivated(const QString &target, const QString &heading);
    /** A link to a file inside the notes folder, such as an attachment, was clicked; @p path is absolute. */
    void fileLinkActivated(const QString &path);

private:
    /** Returns the absolute path of @p name when it is a file inside the notes folder, else an empty string. */
    [[nodiscard]] QString fileInFolder(const QUrl &name) const;

    QString mFolder;
};
} // namespace KMail
