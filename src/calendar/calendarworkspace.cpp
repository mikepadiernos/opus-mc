/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "calendarworkspace.h"
#include "agendamodel.h"
#include "calendarsources.h"
#include "eventeditdialog.h"
#include "widgets/columnnavigator.h"

#include <Akonadi/CalendarUtils>
#include <Akonadi/ETMCalendar>
#include <Akonadi/EntityTreeModel>
#include <Akonadi/IncidenceChanger>

#include <KCalendarCore/Event>
#include <KLocalizedString>
#include <KMessageBox>
#include <KMessageWidget>
#include <KStandardGuiItem>

#include <QHBoxLayout>
#include <QHeaderView>
#include <QItemSelectionModel>
#include <QLabel>
#include <QLocale>
#include <QPointer>
#include <QPushButton>
#include <QSplitter>
#include <QStackedWidget>
#include <QTextBrowser>
#include <QTextDocumentFragment>
#include <QTimeZone>
#include <QTreeView>
#include <QVBoxLayout>

#include <functional>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
namespace
{
QString dateTimeText(const QDateTime &time, bool allDay)
{
    return allDay ? QLocale().toString(time.date(), QLocale::LongFormat)
                  : QLocale().toString(time.toTimeZone(QTimeZone::systemTimeZone()), QLocale::LongFormat);
}
}

CalendarWorkspace::CalendarWorkspace(QWidget *parent)
    : QWidget(parent)
    , mCalendar(new Akonadi::ETMCalendar(QStringList{KCalendarCore::Event::eventMimeType()}))
    , mCalendarView(new QTreeView(this))
    , mAgendaView(new QTreeView(this))
    , mAgendaStack(new QStackedWidget(this))
    , mEmptyLabel(new QLabel(this))
    , mDetails(new QTextBrowser(this))
    , mChanger(new Akonadi::IncidenceChanger(this))
    , mNewButton(new QPushButton(QIcon::fromTheme(u"appointment-new-symbolic"_s), i18nc("@action:button", "New Event…"), this))
    , mEditButton(new QPushButton(QIcon::fromTheme(u"document-edit-symbolic"_s), i18nc("@action:button", "Edit…"), this))
    , mDeleteButton(new QPushButton(QIcon::fromTheme(u"edit-delete-symbolic"_s), i18nc("@action:button", "Delete…"), this))
    , mMessage(new KMessageWidget(this))
{
    setObjectName(u"calendarWorkspace"_s);
    mSources = new CalendarSources(mCalendar, u"HiddenCalendars"_s, KCalendarCore::Event::eventMimeType(), this);
    mCalendarView->setObjectName(u"calendarList"_s);
    mCalendarView->setAccessibleName(i18nc("@info:whatsthis", "Calendars"));
    mCalendarView->setModel(mSources->model());
    mCalendarView->header()->setVisible(false);
    connect(mCalendarView->model(), &QAbstractItemModel::rowsInserted, mCalendarView, [this]() {
        mCalendarView->expandAll();
    });

    mAgenda = new AgendaModel(mCalendar, this);
    mAgendaView->setObjectName(u"agendaView"_s);
    mAgendaView->setAccessibleName(i18nc("@info:whatsthis", "Agenda"));
    mAgendaView->setModel(mAgenda);
    mAgendaView->setUniformRowHeights(true);
    mAgendaView->setAllColumnsShowFocus(true);
    mAgendaView->header()->setSectionResizeMode(AgendaModel::WhenColumn, QHeaderView::ResizeToContents);
    mAgendaView->header()->setStretchLastSection(true);
    connect(mAgenda, &QAbstractItemModel::modelReset, this, &CalendarWorkspace::updateEmptyState);
    connect(mAgenda, &QAbstractItemModel::rowsInserted, this, &CalendarWorkspace::updateEmptyState);
    connect(mAgenda, &QAbstractItemModel::rowsRemoved, this, &CalendarWorkspace::updateEmptyState);
    connect(mAgendaView->selectionModel(), &QItemSelectionModel::currentChanged, this, &CalendarWorkspace::showOccurrence);

    mEmptyLabel->setObjectName(u"agendaEmpty"_s);
    mEmptyLabel->setWordWrap(true);
    mEmptyLabel->setAlignment(Qt::AlignCenter);
    mAgendaStack->addWidget(mAgendaView);
    mAgendaStack->addWidget(mEmptyLabel);

    mDetails->setObjectName(u"eventDetails"_s);
    mDetails->setOpenLinks(false);
    mDetails->setPlaceholderText(i18nc("@info:placeholder", "Choose an event to see its details."));

    // Changes are saved through Akonadi; errors show here rather than in dialogs of their own.
    mChanger->setShowDialogsOnError(false);
    mChanger->setDestinationPolicy(Akonadi::IncidenceChanger::DestinationPolicyNeverAsk);
    connect(mChanger,
            &Akonadi::IncidenceChanger::createFinished,
            this,
            [this](int, const Akonadi::Item &, Akonadi::IncidenceChanger::ResultCode result, const QString &error) {
                if (result != Akonadi::IncidenceChanger::ResultCodeSuccess) {
                    showError(i18nc("@info %1 is the error message", "The event could not be added: %1", error));
                }
            });
    connect(mChanger,
            &Akonadi::IncidenceChanger::modifyFinished,
            this,
            [this](int, const Akonadi::Item &, Akonadi::IncidenceChanger::ResultCode result, const QString &error) {
                if (result != Akonadi::IncidenceChanger::ResultCodeSuccess) {
                    showError(i18nc("@info %1 is the error message", "The event could not be changed: %1", error));
                }
            });
    connect(mChanger,
            &Akonadi::IncidenceChanger::deleteFinished,
            this,
            [this](int, const QList<Akonadi::Item::Id> &, Akonadi::IncidenceChanger::ResultCode result, const QString &error) {
                if (result != Akonadi::IncidenceChanger::ResultCodeSuccess) {
                    showError(i18nc("@info %1 is the error message", "The event could not be deleted: %1", error));
                }
            });
    mNewButton->setObjectName(u"eventNew"_s);
    mEditButton->setObjectName(u"eventEdit"_s);
    mDeleteButton->setObjectName(u"eventDelete"_s);
    connect(mNewButton, &QPushButton::clicked, this, &CalendarWorkspace::newEvent);
    connect(mEditButton, &QPushButton::clicked, this, &CalendarWorkspace::editEvent);
    connect(mDeleteButton, &QPushButton::clicked, this, &CalendarWorkspace::deleteEvent);
    connect(mAgendaView, &QTreeView::doubleClicked, this, [this](const QModelIndex &index) {
        if (index.data(AgendaModel::IncidenceRole).value<KCalendarCore::Incidence::Ptr>()) {
            editEvent();
        }
    });
    mEditButton->setEnabled(false);
    mDeleteButton->setEnabled(false);

    auto agendaColumn = new QWidget(this);
    auto agendaLayout = new QVBoxLayout(agendaColumn);
    agendaLayout->setContentsMargins({});
    agendaLayout->addWidget(mAgendaStack, 1);
    agendaLayout->addWidget(mNewButton);
    auto detailColumn = new QWidget(this);
    auto detailLayout = new QVBoxLayout(detailColumn);
    detailLayout->setContentsMargins({});
    detailLayout->addWidget(mDetails, 1);
    auto buttonRow = new QHBoxLayout;
    buttonRow->addWidget(mEditButton);
    buttonRow->addWidget(mDeleteButton);
    buttonRow->addStretch(1);
    detailLayout->addLayout(buttonRow);

    mMessage->setObjectName(u"calendarMessage"_s);
    mMessage->setMessageType(KMessageWidget::Error);
    mMessage->setWordWrap(true);
    mMessage->hide();

    auto splitter = new QSplitter(Qt::Horizontal, this);
    splitter->setObjectName(u"calendarSplitter"_s);
    splitter->addWidget(mCalendarView);
    splitter->addWidget(agendaColumn);
    splitter->addWidget(detailColumn);
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 3);
    splitter->setStretchFactor(2, 2);
    auto layout = new QVBoxLayout(this);
    layout->setContentsMargins({});
    layout->addWidget(mMessage);
    layout->addWidget(splitter, 1);

    // Calendars > agenda > details, for Left and Right (roadmap M00 item 7).
    auto navigator = new ColumnNavigator(this);
    navigator->setColumns({
        {mCalendarView, {}},
        {agendaColumn,
         [this]() {
             mAgendaStack->currentWidget()->setFocus(Qt::OtherFocusReason);
         }},
        {detailColumn,
         [this]() {
             mDetails->setFocus(Qt::OtherFocusReason);
         }},
    });

    // Calendars arrive as the local copy loads; until then the agenda may be empty.
    connect(mCalendar.data(), &Akonadi::ETMCalendar::collectionsAdded, this, &CalendarWorkspace::updateEmptyState);
    updateEmptyState();
}

CalendarWorkspace::~CalendarWorkspace() = default;

void CalendarWorkspace::focusPrimaryColumn()
{
    mCalendarView->setFocus(Qt::ShortcutFocusReason);
}

QString CalendarWorkspace::detailsHtml(const QModelIndex &occurrence, const QString &calendarName)
{
    const auto incidence = occurrence.data(AgendaModel::IncidenceRole).value<KCalendarCore::Incidence::Ptr>();
    if (!incidence) {
        return {};
    }
    const bool allDay = occurrence.data(AgendaModel::AllDayRole).toBool();
    const QDateTime start = occurrence.data(AgendaModel::StartRole).toDateTime();
    const QDateTime end = occurrence.data(AgendaModel::EndRole).toDateTime();
    QString html = u"<h3>"_s + (incidence->summary().isEmpty() ? i18nc("@item an event without a title", "(No title)") : incidence->summary()).toHtmlEscaped()
        + u"</h3>"_s;
    QString when = dateTimeText(start, allDay);
    if (end.isValid() && end > start && (!allDay || end.date() != start.date())) {
        when = i18nc("@item event start and end", "%1 – %2", when, dateTimeText(end, allDay));
    }
    const auto row = [](const QString &label, const QString &value) {
        return u"<p><b>"_s + label.toHtmlEscaped() + u"</b> "_s + value.toHtmlEscaped() + u"</p>"_s;
    };
    html += row(i18nc("@label event time", "When:"), when);
    if (incidence->recurs()) {
        html += row(i18nc("@label", "Repeats:"), i18nc("@info", "Yes; this is one occurrence"));
    }
    if (!incidence->location().isEmpty()) {
        const QString location = incidence->locationIsRich() ? QTextDocumentFragment::fromHtml(incidence->location()).toPlainText() : incidence->location();
        html += row(i18nc("@label", "Where:"), location);
    }
    if (!calendarName.isEmpty()) {
        html += row(i18nc("@label", "Calendar:"), calendarName);
    }
    if (!incidence->description().isEmpty()) {
        // Shown as plain text: nothing in an event loads or runs.
        const QString description =
            incidence->descriptionIsRich() ? QTextDocumentFragment::fromHtml(incidence->description()).toPlainText() : incidence->description();
        html += u"<p style=\"white-space: pre-wrap\">"_s + description.toHtmlEscaped() + u"</p>"_s;
    }
    return html;
}

void CalendarWorkspace::showOccurrence(const QModelIndex &index)
{
    const auto incidence = index.data(AgendaModel::IncidenceRole).value<KCalendarCore::Incidence::Ptr>();
    mEditButton->setEnabled(incidence != nullptr);
    mDeleteButton->setEnabled(incidence != nullptr);
    if (!incidence) {
        mDetails->clear();
        return;
    }
    const Akonadi::Item item = mCalendar->item(incidence);
    const Akonadi::Collection collection = mCalendar->collection(item.parentCollection().id());
    mDetails->setHtml(detailsHtml(index, collection.isValid() ? collection.displayName() : QString()));
}

void CalendarWorkspace::updateEmptyState()
{
    if (mAgenda->rowCount() > 0) {
        mAgendaStack->setCurrentWidget(mAgendaView);
        mAgendaView->expandAll();
        return;
    }
    const bool anyCalendar = mCalendarView->model()->rowCount() > 0;
    mEmptyLabel->setText(anyCalendar ? i18nc("@info", "Nothing comes up in the next %1 days in the calendars shown.", AgendaModel::defaultDays)
                                     : i18nc("@info",
                                             "No calendars are available yet. Add a calendar account in Application > Accounts…, or wait for "
                                             "the local copy to load."));
    mAgendaStack->setCurrentWidget(mEmptyLabel);
}
Akonadi::Collection::List CalendarWorkspace::writableCalendars() const
{
    Akonadi::Collection::List calendars;
    const QAbstractItemModel *model = mCalendarView->model();
    const std::function<void(const QModelIndex &)> visit = [&](const QModelIndex &parent) {
        for (int row = 0; row < model->rowCount(parent); ++row) {
            const QModelIndex index = model->index(row, 0, parent);
            const auto collection = index.data(Akonadi::EntityTreeModel::CollectionRole).value<Akonadi::Collection>();
            if (collection.isValid() && collection.contentMimeTypes().contains(KCalendarCore::Event::eventMimeType())
                && (collection.rights() & Akonadi::Collection::CanCreateItem)) {
                calendars.append(collection);
            }
            visit(index);
        }
    };
    visit({});
    return calendars;
}

KCalendarCore::Incidence::Ptr CalendarWorkspace::currentIncidence() const
{
    return mAgendaView->currentIndex().data(AgendaModel::IncidenceRole).value<KCalendarCore::Incidence::Ptr>();
}

void CalendarWorkspace::newEvent()
{
    // On the chosen occurrence's day, else today; in the chosen calendar when it takes events.
    QDate day = QDate::currentDate();
    const QDateTime chosen = mAgendaView->currentIndex().data(AgendaModel::StartRole).toDateTime();
    if (chosen.isValid() && chosen.toTimeZone(QTimeZone::systemTimeZone()).date() > day) {
        day = chosen.toTimeZone(QTimeZone::systemTimeZone()).date();
    }
    const auto preferred = mCalendarView->currentIndex().data(Akonadi::EntityTreeModel::CollectionRole).value<Akonadi::Collection>();
    QPointer<EventEditDialog> dialog =
        new EventEditDialog(EventEditDialog::newEvent(day, QDateTime::currentDateTime()), true, writableCalendars(), preferred.id(), this);
    if (dialog->exec() == QDialog::Accepted && dialog) {
        const Akonadi::Collection calendar = dialog->chosenCalendar();
        if (calendar.isValid()) {
            mChanger->createIncidence(dialog->editedEvent(), calendar, this);
        }
    }
    delete dialog;
}

void CalendarWorkspace::editEvent()
{
    const auto event = currentIncidence().dynamicCast<KCalendarCore::Event>();
    if (!event) {
        return;
    }
    Akonadi::Item item = mCalendar->item(event);
    if (!item.isValid()) {
        return;
    }
    QPointer<EventEditDialog> dialog = new EventEditDialog(event, false, {}, -1, this);
    if (dialog->exec() == QDialog::Accepted && dialog) {
        item.setPayload<KCalendarCore::Incidence::Ptr>(dialog->editedEvent());
        mChanger->modifyIncidence(item, event, this);
    }
    delete dialog;
}

void CalendarWorkspace::deleteEvent()
{
    const KCalendarCore::Incidence::Ptr incidence = currentIncidence();
    if (!incidence) {
        return;
    }
    const Akonadi::Item item = mCalendar->item(incidence);
    if (!item.isValid()) {
        return;
    }
    const QString title = incidence->summary().isEmpty() ? i18nc("@item an event without a title", "(No title)") : incidence->summary();
    const QString question = incidence->recurs() ? i18nc("@info %1 is an event title", "Delete “%1”? It repeats, and every time it happens is deleted.", title)
                                                 : i18nc("@info %1 is an event title", "Delete “%1”?", title);
    if (KMessageBox::warningContinueCancel(this, question, i18nc("@title:window", "Delete Event"), KStandardGuiItem::del()) != KMessageBox::Continue) {
        return;
    }
    mChanger->deleteIncidence(item, this);
}

void CalendarWorkspace::showError(const QString &message)
{
    mMessage->setText(message);
    mMessage->animatedShow();
}
} // namespace KMail

#include "moc_calendarworkspace.cpp"
