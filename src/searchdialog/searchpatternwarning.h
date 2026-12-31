/*
   SPDX-FileCopyrightText: 2013-2026 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <KMessageWidget>
#include <QStringList>

namespace KMail
{
class SearchPatternWarning : public KMessageWidget
{
    Q_OBJECT
public:
    explicit SearchPatternWarning(QWidget *parent = nullptr);
    ~SearchPatternWarning() override;

    void showWarningPattern(const QStringList &lstError);
    /** Shows @p text as it is, without the list of search errors around it. */
    void showNotice(const QString &text);
    void hideWarningPattern();

private:
    void setError(const QStringList &lstError);
};
}
