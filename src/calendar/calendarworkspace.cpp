/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "calendarworkspace.h"
#include "agendamodel.h"
#include "widgets/columnnavigator.h"

#include <Akonadi/CalendarUtils>
#include <Akonadi/ETMCalendar>
#include <Akonadi/EntityMimeTypeFilterModel>
#include <Akonadi/EntityTreeModel>

#include <KCalendarCore/Event>
#include <KCheckableProxyModel>
#include <KConfigGroup>
#include <KLocalizedString>
#include <KSharedConfig>

#include <QHeaderView>
#include <QItemSelectionModel>
#include <QLabel>
#include <QLocale>
#include <QSplitter>
#include <QStackedWidget>
#include <QTextBrowser>
#include <QTextDocumentFragment>
#include <QTimeZone>
#include <QTreeView>
#include <QVBoxLayout>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
namespace
{
constexpr auto configGroupName = "CalendarWorkspace"_L1;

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
{
    setObjectName(u"calendarWorkspace"_s);
    const KConfigGroup group = KSharedConfig::openConfig()->group(configGroupName);
    const QList<qint64> hidden = group.readEntry("HiddenCalendars", QList<qint64>());
    mHidden = QSet<Akonadi::Collection::Id>(hidden.cbegin(), hidden.cend());

    // Only checked calendars feed the agenda; every calendar starts checked.
    mCalendar->setCollectionFilteringEnabled(true);
    KCheckableProxyModel *checkable = mCalendar->checkableProxyModel();
    auto calendars = new Akonadi::EntityMimeTypeFilterModel(this);
    calendars->setSourceModel(checkable);
    calendars->addMimeTypeInclusionFilter(Akonadi::Collection::mimeType());
    calendars->setHeaderGroup(Akonadi::EntityTreeModel::CollectionTreeHeaders);
    mCalendarView->setObjectName(u"calendarList"_s);
    mCalendarView->setAccessibleName(i18nc("@info:whatsthis", "Calendars"));
    mCalendarView->setModel(calendars);
    mCalendarView->header()->setVisible(false);
    connect(checkable, &QAbstractItemModel::rowsInserted, this, &CalendarWorkspace::checkNewCalendars);
    connect(checkable->selectionModel(), &QItemSelectionModel::selectionChanged, this, &CalendarWorkspace::saveHiddenCalendars);
    connect(mCalendarView->model(), &QAbstractItemModel::rowsInserted, mCalendarView, [this]() {
        mCalendarView->expandAll();
    });
    if (checkable->rowCount() > 0) {
        checkNewCalendars({}, 0, checkable->rowCount() - 1);
    }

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

    auto splitter = new QSplitter(Qt::Horizontal, this);
    splitter->setObjectName(u"calendarSplitter"_s);
    splitter->addWidget(mCalendarView);
    splitter->addWidget(mAgendaStack);
    splitter->addWidget(mDetails);
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 3);
    splitter->setStretchFactor(2, 2);
    auto layout = new QVBoxLayout(this);
    layout->setContentsMargins({});
    layout->addWidget(splitter);

    // Calendars > agenda > details, for Left and Right (roadmap M00 item 7).
    auto navigator = new ColumnNavigator(this);
    navigator->setColumns({
        {mCalendarView, {}},
        {mAgendaStack,
         [this]() {
             mAgendaStack->currentWidget()->setFocus(Qt::OtherFocusReason);
         }},
        {mDetails, {}},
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

void CalendarWorkspace::checkNewCalendars(const QModelIndex &parent, int first, int last)
{
    KCheckableProxyModel *checkable = mCalendar->checkableProxyModel();
    QItemSelection shown;
    for (int row = first; row <= last; ++row) {
        const QModelIndex index = checkable->index(row, 0, parent);
        const auto collection = index.data(Akonadi::EntityTreeModel::CollectionRole).value<Akonadi::Collection>();
        if (collection.isValid() && !mHidden.contains(collection.id())) {
            shown.select(index, index);
        }
        if (checkable->rowCount(index) > 0) {
            checkNewCalendars(index, 0, checkable->rowCount(index) - 1);
        }
    }
    if (!shown.isEmpty()) {
        mApplyingChecks = true;
        checkable->selectionModel()->select(shown, QItemSelectionModel::Select);
        mApplyingChecks = false;
    }
}

void CalendarWorkspace::saveHiddenCalendars()
{
    if (mApplyingChecks) {
        return;
    }
    // Hidden means listed but unchecked; calendars not loaded yet keep their saved state.
    KCheckableProxyModel *checkable = mCalendar->checkableProxyModel();
    const QItemSelectionModel *selection = checkable->selectionModel();
    const std::function<void(const QModelIndex &)> visit = [&](const QModelIndex &parent) {
        for (int row = 0; row < checkable->rowCount(parent); ++row) {
            const QModelIndex index = checkable->index(row, 0, parent);
            const auto collection = index.data(Akonadi::EntityTreeModel::CollectionRole).value<Akonadi::Collection>();
            if (collection.isValid() && collection.contentMimeTypes().contains(KCalendarCore::Event::eventMimeType())) {
                if (selection->isSelected(index)) {
                    mHidden.remove(collection.id());
                } else {
                    mHidden.insert(collection.id());
                }
            }
            visit(index);
        }
    };
    visit({});
    KConfigGroup group = KSharedConfig::openConfig()->group(configGroupName);
    group.writeEntry("HiddenCalendars", QList<qint64>(mHidden.cbegin(), mHidden.cend()));
    group.sync();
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
} // namespace KMail

#include "moc_calendarworkspace.cpp"
