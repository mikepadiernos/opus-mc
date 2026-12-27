/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QDialog>
#include <QUrl>

class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;

namespace KMail
{
/**
 * Asks for a calendar to subscribe to: its web address, such as a webcal://
 * or .ics link, a name, which follows the address until it is changed, and
 * how often it is fetched again.
 */
class SubscribeDialog : public QDialog
{
    Q_OBJECT
public:
    explicit SubscribeDialog(QWidget *parent = nullptr);
    ~SubscribeDialog() override;

    /** Fills in @p address, such as a link that was copied. */
    void setAddress(const QString &address);
    [[nodiscard]] QUrl url() const;
    [[nodiscard]] QString name() const;
    /** Minutes between fetches. */
    [[nodiscard]] int minutes() const;

private:
    void update();

    QLineEdit *const mAddress;
    QLineEdit *const mName;
    QComboBox *const mPeriod;
    QLabel *const mHint;
    QPushButton *mSubscribeButton = nullptr;
    bool mNameEdited = false;
};
} // namespace KMail
