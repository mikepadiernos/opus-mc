/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "notepreview.h"
#include "notelinks.h"

#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QScrollBar>
#include <QTextBlock>
#include <QTextCursor>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
NotePreview::NotePreview(QWidget *parent)
    : QTextBrowser(parent)
{
    setOpenLinks(false);
    setOpenExternalLinks(false);
    connect(this, &QTextBrowser::anchorClicked, this, [this](const QUrl &url) {
        const QString scheme = url.scheme().toLower();
        if (const NoteLinks::Link link = NoteLinks::fromUrl(url); !link.target.isEmpty()) {
            Q_EMIT noteLinkActivated(link.target, link.heading);
            return;
        }
        if (scheme == "https"_L1 || scheme == "http"_L1 || scheme == "mailto"_L1) {
            QDesktopServices::openUrl(url);
            return;
        }
        // An attachment: only files inside the notes folder.
        if (const QString path = fileInFolder(url); !path.isEmpty()) {
            Q_EMIT fileLinkActivated(path);
        }
    });
}

NotePreview::~NotePreview() = default;

void NotePreview::setEmbedText(const NoteLinks::EmbedText &embedText)
{
    mEmbedText = embedText;
}

bool NotePreview::scrollToHeading(const QString &heading)
{
    for (QTextBlock block = document()->begin(); block.isValid(); block = block.next()) {
        if (block.blockFormat().headingLevel() > 0 && block.text().trimmed().compare(heading.trimmed(), Qt::CaseInsensitive) == 0) {
            QTextCursor cursor(block);
            setTextCursor(cursor);
            // At the top, rather than anywhere it shows.
            verticalScrollBar()->setValue(verticalScrollBar()->maximum());
            ensureCursorVisible();
            return true;
        }
    }
    return false;
}

void NotePreview::setNote(const QString &markdown, const QString &folder)
{
    mFolder = folder;
    // Keep the reading position while the text changes as it is typed.
    const int position = verticalScrollBar() ? verticalScrollBar()->value() : 0;
    document()->setBaseUrl(folder.isEmpty() ? QUrl() : QUrl::fromLocalFile(folder + u'/'));
    setMarkdown(NoteLinks::toMarkdown(markdown, mEmbedText));
    if (verticalScrollBar()) {
        verticalScrollBar()->setValue(position);
    }
}

QString NotePreview::fileInFolder(const QUrl &name) const
{
    // Only files inside the notes folder; never the network or the rest of the disk.
    if (mFolder.isEmpty() || (!name.isLocalFile() && !name.isRelative())) {
        return {};
    }
    const QString path = QDir::cleanPath(name.isLocalFile() ? name.toLocalFile() : QDir(mFolder).filePath(name.path()));
    const QString root = QDir::cleanPath(mFolder);
    if (!path.startsWith(root + u'/') || !QFileInfo(path).isFile()) {
        return {};
    }
    return path;
}

QVariant NotePreview::loadResource(int type, const QUrl &name)
{
    const QString path = fileInFolder(name);
    if (path.isEmpty()) {
        return {};
    }
    Q_UNUSED(type)
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    return file.readAll();
}
} // namespace KMail

#include "moc_notepreview.cpp"
