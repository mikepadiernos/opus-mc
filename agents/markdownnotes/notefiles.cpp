/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "notefiles.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QRegularExpression>
#include <QTimeZone>

#include <algorithm>

using namespace Qt::Literals::StringLiterals;

namespace OpusMC::Notes
{
namespace
{
constexpr qsizetype maximumNameLength = 100;
const QString untitled = u"Untitled"_s;

/** The lines of @p content after any YAML front matter. */
QStringList bodyLines(const QByteArray &content)
{
    QStringList lines = QString::fromUtf8(content).split(u'\n');
    for (QString &line : lines) {
        if (line.endsWith(u'\r')) {
            line.chop(1);
        }
    }
    if (!lines.isEmpty() && lines.constFirst().trimmed() == u"---"_s) {
        for (qsizetype i = 1; i < lines.size(); ++i) {
            const QString marker = lines.at(i).trimmed();
            if (marker == u"---"_s || marker == u"..."_s) {
                return lines.mid(i + 1);
            }
        }
    }
    return lines;
}

QString safeName(const QString &name)
{
    static const QRegularExpression refused(u"[/\\\\:*?\"<>|\\x00-\\x1f]"_s);
    QString safe = name;
    safe.replace(refused, u" "_s);
    safe = safe.simplified();
    // Leading dots would hide the file; trailing dots and spaces trouble some systems.
    while (safe.startsWith(u'.')) {
        safe.remove(0, 1);
    }
    while (safe.endsWith(u'.') || safe.endsWith(u' ')) {
        safe.chop(1);
    }
    safe = safe.left(maximumNameLength).trimmed();
    return safe.isEmpty() ? untitled : safe;
}

QString unique(const QString &base, const QString &suffix, const QStringList &taken)
{
    const auto isTaken = [&taken](const QString &name) {
        return std::any_of(taken.cbegin(), taken.cend(), [&name](const QString &other) {
            return other.compare(name, Qt::CaseInsensitive) == 0;
        });
    };
    QString name = base + suffix;
    for (int number = 2; isTaken(name); ++number) {
        name = base + u' ' + QString::number(number) + suffix;
    }
    return name;
}
}

bool isNoteFile(const QString &fileName)
{
    return !fileName.startsWith(u'.') && fileName.endsWith(u".md"_s, Qt::CaseInsensitive) && fileName.size() > 3;
}

bool isNoteFolder(const QString &name)
{
    return !name.isEmpty() && !name.startsWith(u'.');
}

QString titleOf(const QByteArray &content, const QString &fileName)
{
    const QStringList lines = bodyLines(content);
    for (const QString &line : lines) {
        const QString trimmed = line.trimmed();
        if (trimmed.startsWith(u"# "_s)) {
            const QString title = trimmed.mid(2).trimmed();
            if (!title.isEmpty()) {
                return title;
            }
        }
    }
    QString name = fileName.section(u'/', -1);
    if (name.endsWith(u".md"_s, Qt::CaseInsensitive)) {
        name.chop(3);
    }
    return name;
}

QString fileNameFor(const QByteArray &content, const QStringList &taken)
{
    QString title;
    const QStringList lines = bodyLines(content);
    for (const QString &line : lines) {
        QString trimmed = line.trimmed();
        if (trimmed.isEmpty()) {
            continue;
        }
        // A heading of any level, or else the first line, names the note.
        while (trimmed.startsWith(u'#')) {
            trimmed.remove(0, 1);
        }
        title = trimmed.trimmed();
        break;
    }
    return unique(safeName(title), u".md"_s, taken);
}

QString folderNameFor(const QString &name, const QStringList &taken)
{
    return unique(safeName(name), QString(), taken);
}

QString conflictCopyName(const QString &fileName, const QStringList &taken)
{
    QString base = fileName;
    if (base.endsWith(u".md"_s, Qt::CaseInsensitive)) {
        base.chop(3);
    }
    return unique(base + u" (conflict copy)"_s, u".md"_s, taken);
}

QString revisionOf(const QFileInfo &info)
{
    if (!info.exists()) {
        return {};
    }
    return QString::number(info.lastModified(QTimeZone::UTC).toMSecsSinceEpoch()) + u':' + QString::number(info.size());
}

bool moveToTrash(const QString &path, const QString &vault)
{
    if (!QFileInfo::exists(path)) {
        return true;
    }
    if (QFile::moveToTrash(path)) {
        return true;
    }
    // No system trash, as in a headless session: keep it in the vault's hidden .trash folder.
    QDir trash(vault + u"/.trash"_s);
    if (!trash.exists() && !QDir().mkpath(trash.path())) {
        return false;
    }
    const QString name = QFileInfo(path).fileName();
    QString target = trash.filePath(name);
    for (int number = 2; QFileInfo::exists(target); ++number) {
        target = trash.filePath(QString::number(number) + u' ' + name);
    }
    return QFile::rename(path, target);
}
}
