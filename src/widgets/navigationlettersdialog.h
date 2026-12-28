/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QDialog>

class QDialogButtonBox;
class QLabel;
class QLineEdit;

namespace KMail
{
/**
 * Go > Navigation Letters… (#560): chooses the letters that act as Left,
 * Down, Up, and Right in every feature's columns, h, j, k, and l by default.
 * Each is one unshifted letter, digit, or punctuation key, all different; OK
 * stays disabled and the dialog says why until they are.
 */
class NavigationLettersDialog : public QDialog
{
    Q_OBJECT
public:
    explicit NavigationLettersDialog(const QString &letters, QWidget *parent = nullptr);

    /** The chosen letters for Left, Down, Up, and Right, in that order, lowercase. */
    [[nodiscard]] QString letters() const;

private:
    void setLetters(const QString &letters);
    void check();

    QLineEdit *mEdits[4] = {};
    QLabel *mProblem = nullptr;
    QDialogButtonBox *mButtons = nullptr;
};
} // namespace KMail
