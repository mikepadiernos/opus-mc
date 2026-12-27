/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "notefilter.h"
#include "notelinks.h"
#include "notetags.h"

#include <QRegularExpression>
#include <QTimeZone>

#include <algorithm>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
int NoteFilter::activeCount() const
{
    return (tags.isEmpty() ? 0 : 1) + (openTasks ? 1 : 0) + (links ? 1 : 0) + (changed == Changed::Any ? 0 : 1);
}

bool NoteFilter::hasOpenTask(const QString &markdown)
{
    static const QRegularExpression openItem(u"^\\s*(?:[-*+]|\\d+[.)])\\s+\\[ \\](?:\\s|$)"_s);
    static const QRegularExpression fence(u"^\\s*(```|~~~)"_s);
    bool inCode = false;
    const QStringList lines = markdown.split(u'\n');
    for (const QString &line : lines) {
        if (fence.match(line).hasMatch()) {
            inCode = !inCode;
            continue;
        }
        if (!inCode && openItem.match(line).hasMatch()) {
            return true;
        }
    }
    return false;
}

bool NoteFilter::accepts(const QString &markdown, const QDateTime &modified, QDate today) const
{
    if (changed != Changed::Any) {
        const int days = changed == Changed::Today ? 0 : (changed == Changed::PastWeek ? 6 : 29);
        const QDate day = modified.toTimeZone(QTimeZone::systemTimeZone()).date();
        if (!modified.isValid() || day < today.addDays(-days) || day > today) {
            return false;
        }
    }
    if (!tags.isEmpty()) {
        const QStringList noteTags = NoteTags::extract(markdown);
        const auto has = [&noteTags](const QString &tag) {
            return NoteTags::matches(noteTags, tag);
        };
        if (matchAll ? !std::all_of(tags.cbegin(), tags.cend(), has) : !std::any_of(tags.cbegin(), tags.cend(), has)) {
            return false;
        }
    }
    if (openTasks && !hasOpenTask(markdown)) {
        return false;
    }
    if (links && NoteLinks::extract(markdown).isEmpty()) {
        return false;
    }
    return true;
}
} // namespace KMail
