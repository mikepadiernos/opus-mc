/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "noteattachments.h"

#include <KLocalizedString>

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QUrl>

using namespace Qt::Literals::StringLiterals;

namespace KMail::NoteAttachments
{
bool isImage(const QString &fileName)
{
    static const QStringList images{u"png"_s, u"jpg"_s, u"jpeg"_s, u"gif"_s, u"webp"_s, u"bmp"_s, u"svg"_s};
    return images.contains(QFileInfo(fileName).suffix().toLower());
}

QString uniqueName(const QString &fileName, const QStringList &taken)
{
    if (!taken.contains(fileName, Qt::CaseInsensitive)) {
        return fileName;
    }
    const QFileInfo info(fileName);
    const QString base = info.completeBaseName();
    const QString suffix = info.suffix().isEmpty() ? QString() : u'.' + info.suffix();
    for (int number = 2;; ++number) {
        const QString candidate = base + u" ("_s + QString::number(number) + u')' + suffix;
        if (!taken.contains(candidate, Qt::CaseInsensitive)) {
            return candidate;
        }
    }
}

QString markdownFor(const QString &fileName)
{
    // Encoded, so spaces, brackets, and parentheses keep the link whole.
    const QString target = QString::fromLatin1(QUrl::toPercentEncoding(fileName, "/"));
    QString label = QFileInfo(fileName).fileName();
    label.replace(u'[', u'(').replace(u']', u')');
    return isImage(fileName) ? u"!["_s + label + u"]("_s + target + u')' : u"["_s + label + u"]("_s + target + u')';
}

QString attach(const QString &source, const QString &folder, QString *error)
{
    const QFileInfo info(source);
    if (!info.isFile() || !info.isReadable()) {
        *error = i18nc("@info %1 is a file", "%1 cannot be read.", source);
        return {};
    }
    const QDir dir(folder);
    if (!dir.exists()) {
        *error = i18nc("@info %1 is a folder", "The note's folder %1 does not exist.", folder);
        return {};
    }
    // A colon would read as a link's scheme; keep names plain.
    QString name = info.fileName();
    name.replace(u':', u'-');
    name = uniqueName(name, dir.entryList(QDir::Files | QDir::Hidden));
    if (!QFile::copy(source, dir.filePath(name))) {
        *error = i18nc("@info %1 is a file", "%1 could not be copied into the notes folder.", info.fileName());
        return {};
    }
    return name;
}
}
