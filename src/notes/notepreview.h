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
 * default browser only when it is clicked.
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

private:
    QString mFolder;
};
} // namespace KMail
