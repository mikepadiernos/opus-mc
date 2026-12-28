/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "navigationlettersdialog.h"
#include "columnnavigator.h"

#include <KLocalizedString>

#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
NavigationLettersDialog::NavigationLettersDialog(const QString &letters, QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(i18nc("@title:window", "Navigation Letters"));
    auto layout = new QVBoxLayout(this);
    auto intro = new QLabel(i18nc("@info", "With Vim-Style Navigation Keys on, these keys act as the arrow keys in every feature's columns."), this);
    intro->setWordWrap(true);
    layout->addWidget(intro);

    auto form = new QFormLayout;
    const QString labels[] = {
        i18nc("@label:textbox the key that acts as the Left arrow", "Left:"),
        i18nc("@label:textbox the key that acts as the Down arrow", "Down:"),
        i18nc("@label:textbox the key that acts as the Up arrow", "Up:"),
        i18nc("@label:textbox the key that acts as the Right arrow", "Right:"),
    };
    static const QString names[] = {u"letterLeft"_s, u"letterDown"_s, u"letterUp"_s, u"letterRight"_s};
    for (int index = 0; index < 4; ++index) {
        auto edit = new QLineEdit(this);
        edit->setObjectName(names[index]);
        edit->setMaxLength(1);
        edit->setMaximumWidth(edit->fontMetrics().horizontalAdvance(u"MMMM"_s));
        edit->setAlignment(Qt::AlignCenter);
        connect(edit, &QLineEdit::textChanged, this, [this, index](const QString &text) {
            if (text != text.toLower()) {
                mEdits[index]->setText(text.toLower());
                return;
            }
            check();
        });
        connect(edit, &QLineEdit::textEdited, this, [this, index](const QString &text) {
            // Typing a key moves on to the next, as when choosing them one after another.
            if (!text.isEmpty() && index < 3) {
                mEdits[index + 1]->setFocus();
                mEdits[index + 1]->selectAll();
            }
        });
        form->addRow(labels[index], edit);
        mEdits[index] = edit;
    }
    layout->addLayout(form);

    mProblem = new QLabel(this);
    mProblem->setObjectName(u"lettersProblem"_s);
    mProblem->setWordWrap(true);
    layout->addWidget(mProblem);

    mButtons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel | QDialogButtonBox::RestoreDefaults, this);
    connect(mButtons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(mButtons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(mButtons->button(QDialogButtonBox::RestoreDefaults), &QPushButton::clicked, this, [this]() {
        setLetters(ColumnNavigator::defaultLetters());
    });
    layout->addWidget(mButtons);

    setLetters(ColumnNavigator::lettersProblem(letters) == ColumnNavigator::LettersProblem::None ? letters.toLower() : ColumnNavigator::defaultLetters());
    check();
}

QString NavigationLettersDialog::letters() const
{
    QString letters;
    for (const QLineEdit *edit : mEdits) {
        letters += edit->text();
    }
    return letters.toLower();
}

void NavigationLettersDialog::setLetters(const QString &letters)
{
    for (int index = 0; index < 4; ++index) {
        mEdits[index]->setText(letters.mid(index, 1));
    }
}

void NavigationLettersDialog::check()
{
    QString problem;
    switch (ColumnNavigator::lettersProblem(letters())) {
    case ColumnNavigator::LettersProblem::None:
        break;
    case ColumnNavigator::LettersProblem::Count:
        problem = i18nc("@info", "Choose a key for each direction.");
        break;
    case ColumnNavigator::LettersProblem::Unsupported:
        problem = i18nc("@info", "Use letters, digits, or punctuation typed without Shift.");
        break;
    case ColumnNavigator::LettersProblem::Repeated:
        problem = i18nc("@info", "Each direction needs a different key.");
        break;
    }
    mProblem->setText(problem);
    mProblem->setVisible(!problem.isEmpty());
    mButtons->button(QDialogButtonBox::Ok)->setEnabled(problem.isEmpty());
}
} // namespace KMail

#include "moc_navigationlettersdialog.cpp"
