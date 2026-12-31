# Calendar and Tasks specifications

These specifications answer the M02 Calendar and M06 Tasks planning issues.
Each section records what the source does today, the behavior required, and the
checks that prove it. Everything under **What exists now** was checked in the
source or the tests it names; anything not checked says so. The
[roadmap](../ROADMAP.md) and [pending tasks](../TODO.md) track the work.

The checks under **Acceptance** are labelled by what they need:

- **Offscreen:** an existing test that runs with `QT_QPA_PLATFORM=offscreen`
  and needs no Akonadi server.
- **Radicale:** an existing test that runs KDE's resources in an isolated
  Akonadi against the Radicale server in `dev/compose.yaml`.
- **New test:** no test covers it yet; an offscreen or isolated Akonadi test
  can.
- **Plasma:** a live Plasma session with the profile's Akonadi running.
- **CalDAV:** a real CalDAV account, such as Nextcloud.

## Plan calendar workspace and agenda views

Tracking: [#7](https://github.com/mikepadiernos/opus-mc/issues/7).

**What exists now:**

- `KMail::CalendarWorkspace` (`src/calendar/calendarworkspace.cpp`) is built
  when `OPUS_MC_WITH_CALENDAR` is on and KPim6 AkonadiCalendar is found
  (`CMakeLists.txt`). The workspace stack in `src/kmmainwin.cpp` creates it on
  first use, so mail starts without it. It reads events through
  `Akonadi::ETMCalendar`, limited to the event MIME type.
- **Sources:** calendars are listed by account in the accordion (#556), can be
  hidden by calendar or account (#574), say "(read-only)" and name their
  account (#359, `KMail::SourceLabelModel`), and Local Calendar is listed first
  (#373, #456). `KMail::CalendarSources` keeps the choices in
  `[CalendarWorkspace]`. Covered by `calendarsourcestest`,
  `sourcelabelmodeltest`, and `localfirstproxymodeltest`.
- **Pinned views:** Today and Upcoming with counts (#566), and Invitations
  (#578).
- **Views:** Agenda (#299, `KMail::AgendaModel`: 60 days grouped Today,
  Tomorrow, This Week, and Later), Month (#318, `KMail::MonthModel`), Week and
  Work Week as hour grids (#337, #453), Day (#372, `KMail::DayView`), a custom
  span of 2 to 14 days or 2 to 6 weeks, and Year (`KMail::YearView`). Every
  week-based view follows the first-day-of-the-week setting (#372). Covered by
  `agendamodeltest`, `monthmodeltest`, `dayviewtest`, and `yearviewtest`.
- **Editing:** a keyboard dialog, `KMail::EventEditDialog` (#309); one
  occurrence of a series (#332, `KMail::RecurrenceEdit`); and moving,
  resizing, and adding events in the Day, Week, and Work Week grids (#523) in
  fixed quarter-hour steps (`EventTiming::stepMinutes`), with **Undo** from the
  `IncidenceChanger` history. Covered by `eventeditdialogtest`,
  `recurrenceedittest`, `dayviewtest`, and `eventtimingtest`.
- **Event features:** repeat rules (#454, `KMail::RepeatRule`), reminders
  (#334, #454), answers to invitations (#578), **Join** for online meetings
  (#357), `.ics` import and export (#511), and read-only subscriptions (#526).
- **Errors:** `IncidenceChanger` runs with its own dialogs off; a failed add,
  change, or delete shows "The event could not be …" with the error in the
  workspace's message bar.
- **Accessibility:** the views, lists, and pinned views have accessible names.
  None of the workspaces has run against real accounts in a Plasma session
  (`docs/CAVEATS.md`, Feature limits).
- **Not present:** a choice of event detail; working hours; a time increment
  other than 15 minutes; a time-zone label or picker; tasks in any calendar
  view (the calendar loads events only); an agenda panel outside the
  workspace; grid editing in Month, custom, or Year; sending invitations; and
  moving an existing event to another calendar (the dialog hides its calendar
  box when editing). Calendar does not report backend availability to
  `KMail::FeatureRegistry`; only News and Notes call `setBackendAvailable()`.

**Specification:**

- **Views:** keep Agenda, Day, Week, Work Week, Month, custom, and Year.
  Switching views keeps the chosen date and, when it is visible, the chosen
  event.
- **Event detail:** each view offers **Compact** (title), **Standard** (time
  and title), and **Full** (time, title, place, and calendar). The choice is
  kept per view in `[CalendarWorkspace]`. Overlapping events stay side by side
  in hour grids, and Month keeps "+N more" with the hidden events reachable by
  keyboard.
- **Preferences** (M02 item 9): working hours shade the hour grids and set
  where Day and Week open; the time increment is 15, 30, or 60 minutes, 15 by
  default; default reminders apply to new events only. Each setting is stored
  in KConfig and never in the calendar data.
- **Inline and dialog parity:** every grid action has a dialog and a keyboard
  path. The dialog always shows the target calendar and its account; editing
  may move an event to another writable calendar after a confirmation that
  names both.
- **Calendars:** new events go to the chosen calendar, else Local Calendar, as
  now. Local and online calendars are labelled by account.
- **Recurrence, time zones, reminders, and failures** follow
  [the event behavior specification][event-behavior].
- **Invitations:** answering stays as built. **Invite People** in the dialog
  lists the recipients and asks before saving; delivery goes through the
  calendar server's scheduling, and a calendar without it says that no one will
  be told. Whether a local calendar may send invitations through the composer
  is a product decision.
- **Import:** `.ics` import never replaces an event, as now.
- **Keyboard and screen readers:** an event's accessible name combines time,
  title, calendar, and read-only state; every view moves by keyboard; focus
  returns to the chosen event after a dialog closes.
- **Theme:** colors come from the Plasma palette and the calendar's own color;
  text keeps its contrast on the calendar color.
- **Mail independence:** the workspace stays lazily created; no calendar
  failure blocks, delays, or changes mail.
- **Delivery:** split the remaining work into scoped issues before claiming
  support: event detail levels; calendar preferences; time zones (#23);
  invitations from the dialog; the agenda panel (#17); backend availability;
  and tasks in calendar views, coordinated with M06.

**Acceptance:**

- Every view lists the right occurrences for each first day of the week, with
  recurrences, all-day, multi-day, and overlapping events. Offscreen:
  `agendamodeltest`, `monthmodeltest`, `dayviewtest`, `yearviewtest`.
- Dialog and grid edits save, keep rules and reminders they cannot show, and
  undo. Offscreen: `eventeditdialogtest`, `eventtimingtest`,
  `recurrenceedittest`, `repeatruletest`, `eventreminderstest`. Saving to a
  server needs Plasma and CalDAV, as listed in the TODO's "Verify the Calendar
  workspace".
- Detail levels, working hours, increments, moving between calendars, and
  inviting people. New test for each model and dialog; Plasma for appearance.
- Screen readers announce time, title, calendar, and read-only state. Plasma,
  with Orca.
- Calendar unavailable while mail works. New test for the backend report;
  Plasma for a stopped Akonadi.

## Verify KDE PIM calendar handoffs and capabilities

Tracking: [#11](https://github.com/mikepadiernos/opus-mc/issues/11).

**What exists now:**

- **Libraries:** KF6 CalendarCore is required. KPim6 AkonadiCalendar is
  optional; without it Calendar and Tasks are compiled out (`CMakeLists.txt`),
  and `featureregistrytest` covers compiled-out features. The Calendar
  workspace uses `ETMCalendar`, `IncidenceChanger`, and `Akonadi::History`.
- **Storage:** each profile runs its own Akonadi instance
  (`docs/integrations/nextcloud.md`, Local storage). Local Calendar is KDE's
  iCalendar resource with `local-calendar.ics` in the profile's data folder,
  made or adopted by `KMail::LocalSources`; tasks share it. Covered by
  `akonadi-sqlite-localsourcestest` (`makesTheLocalCalendarOnce`).
- **Online calendars:** CalDAV accounts, including Nextcloud, use KDE's DAV
  resource; Google accounts add calendars and tasks (#500); subscriptions use
  a read-only iCalendar resource that fetches a URL (#526,
  `calendarsubscriptiontest`).
- **Offline:** resources record changes and replay them in order.
  `davofflinescenariotest` (`changesMadeOfflineReachTheServerWhenBackOnline`)
  shows an event changed offline reaching Radicale only after reconnecting.
  The DAV resource keeps only three months of events by default
  (`limitSyncRange`); the Accounts window offers **Keep Everything Offline**
  (#252).
- **Conflicts:** the conflict guard agent (`agents/conflictguard/`, #281)
  watches event and to-do items and stores the local version as a conflict
  copy. `conflictingChangesKeepBothVersions` covers events only; the test
  calendar holds events alone.
- **Reminders:** alarms are stored in the event (`KMail::EventReminders`).
  Nothing in `src/` starts or configures KDE's reminder service. Not verified:
  whether that service reads the profile's Akonadi instance. The Plasma panel
  calendar plugin reads only the default instance
  (`docs/integrations/kde.md`), so the same gap is likely here.
- **Invitations in mail:** the reader offers a **Calendar** tab when a
  message has a `text/calendar` part (`hasCalendarPart` in
  `src/kmreaderwin.cpp`). The invitation view and its buttons come from
  `kdepim-addons` plugins loaded at runtime. Not verified: which actions they
  offer, which Akonadi instance they write to, and whether any action starts
  KOrganizer.
- **Invitations in Calendar:** **Accept**, **Maybe**, and **Decline** change
  your attendee answer and save it through `IncidenceChanger`; the CalDAV
  server tells the organizer. Calendar sends no mail. Covered by
  `invitationstest`.
- **Add to Calendar from a message:** no Opus MC code passes a message to
  Calendar; `src/kmmainwin.cpp` connects only Contacts' **Write Email…** to
  mail. The message menu adds whatever viewer plugins load
  (`viewerPluginActionList` in `src/kmmainwidget.cpp` and
  `src/kmreadermainwin.cpp`), and **Settings → Plugins** lists them
  (`src/configuredialog/configureplugins/`). The create-event plugin comes
  from `kdepim-addons`; whether it loads and where it saves is not verified
  (`docs/parity/plasma-impresario.md`).
- **Travel bookings:** the `kdepim-addons` travel plugin offers **Add to
  Calendar**. `docs/integrations/kde.md` plans to route it to Opus MC's
  calendar instead of KOrganizer; its current target is not verified.
- **Kontact:** `src/kontactplugin/` is inherited host code whose summary names
  `kontact_korganizerplugin`. It is not part of the standalone application.

**Specification:**

- **Runtime needs:** an Akonadi server for the profile, KPim6 AkonadiCalendar,
  KDE's iCalendar resource for Local Calendar, and the DAV or Google resource
  for online calendars. KMail, Kontact, and KOrganizer are never required or
  started.
- **Backend report:** Calendar reports itself unavailable, with the reason,
  when the profile's Akonadi server is not running or the iCalendar resource
  type is missing, as News and Notes do.
- **Add to Calendar:** **Add to Calendar…** on a message opens Opus MC's event
  dialog filled with the subject as title, the calendar chosen in Calendar or
  Local Calendar, and the message linked as in
  [connected records][records]. Nothing is saved until **Save**.
- **Inherited plugins:** the create-event and travel plugins stay only if they
  write to the profile's instance and start no other application. Otherwise
  they are off by default, and Opus MC's action replaces them.
- **Invitations from the reader:** answering from a message uses the same
  rules as Calendar's buttons and writes to the profile's instance. Until that
  is verified, the reader shows **Open in Calendar** instead of the plugin's
  buttons.
- **Reminder delivery:** if KDE's reminder service does not watch the
  profile's instance, Opus MC must deliver reminders itself or start the
  service for that instance. Which one is a product decision. Until then, the
  dialog and the user guide must not promise delivery.
- **External applications:** opening KOrganizer or Merkuro is an optional,
  labelled handoff and never counts as the Calendar feature.

**Acceptance:**

- Calendar and Tasks are absent, and explained, without AkonadiCalendar.
  Offscreen: `featureregistrytest` (`compiledOutFeaturesCannotBeTurnedOn`).
- Local Calendar is made once and adopted. Isolated Akonadi:
  `akonadi-sqlite-localsourcestest`.
- Offline event changes and conflicts reach the server. Radicale:
  `davofflinescenariotest`. Tasks in the same scenario: new test.
- The backend report for a stopped Akonadi or a missing resource. New test.
- Reminders appear at the set time, with the app closed, for an event in the
  profile's instance. Plasma.
- The reader's invitation actions, the create-event plugin, and the travel
  plugin write to the profile's instance and start no other application.
  Plasma and CalDAV.
- Clean environment and coexistence: run with KMail, Kontact, and KOrganizer
  absent, installed, and running, under #47. Plasma.

## Define agenda and My Day panel scope

Tracking: [#17](https://github.com/mikepadiernos/opus-mc/issues/17).

**What exists now:**

- The agenda exists only inside the Calendar workspace. `KMail::AgendaModel`
  expands occurrences from 31 days back to 60 days ahead, so an event that
  began earlier and goes on today is listed under Today. It follows the system
  time zone and rebuilds at midnight (`scheduleMidnight`). Groups carry counts
  (`occurrenceCount()`, #566). Covered by `agendamodeltest`.
- The empty agenda says either that nothing comes up in 60 days, or that no
  calendars are available yet and the local copy may still be loading
  (`updateEmptyState`). It does not tell a stopped Akonadi from a slow one.
- Tasks has pinned **Today** and **Overdue** scopes (#564,
  `TaskModel::Scope`), only inside the Tasks workspace.
- Mail has the inherited **Mark Thread as Action Item** flag
  (`src/kmmainwidget.cpp`) and follow-up reminders
  (`agents/followupreminderagent/`).
- No daily overview, agenda panel, or My Day panel exists in `src/`. The
  design proposes one as a contextual panel and a one-line footer
  (`docs/philosophy/design.md`, Contextual panels, and Panels and unavailable
  data). The Plasma Impresario My Day notes in `docs/EDGE.md` describe another
  code base.

**Specification:**

- **One panel:** **My Day** is the daily overview from the design. It sits in
  the Mail workspace's right column or, shrunk to one line, in the footer. It
  is off by default and shown from the View menu. Calendar does not show it,
  because its agenda covers the same ground.
- **Content:** three sections in this order: today's events (all-day first,
  then by start, including ones that began earlier); open tasks due today or
  overdue; and flagged or action-item mail. An empty section says so.
- **Footer form:** "Next: 14:00 Standup · 3 tasks due", or "Nothing else
  today".
- **Visibility:** the panel shows the calendars and task lists shown in
  Calendar and Tasks, using the same `[CalendarWorkspace]` choices; hidden
  ones stay hidden.
- **Account context:** each row shows its calendar's color, and its tooltip
  and accessible name name the calendar or list and its account.
- **Actions:** **Open in Calendar** opens the Day view with the event chosen;
  **Open in Tasks** chooses the task; **Join** opens a meeting link. The panel
  never edits events or tasks itself.
- **Data:** the panel reuses `AgendaModel` with one day and `TaskModel`'s
  Today scope. It adds no store and loads calendar data only when first shown.
- **Day boundary:** the day follows the system time zone and rolls over at
  midnight for every section.
- **Unavailable services:** a section whose feature is turned off is left out
  without a message. A section whose service is unavailable says so and
  offers **Retry**. The mail section works when calendar and task data are
  unavailable.
- **Keyboard:** rows are reached in time order; each accessible name combines
  time, title, and source. Hiding the panel keeps focus and selection.

**Acceptance:**

- Grouping, counts, ongoing events, and the first day of the week. Offscreen:
  `agendamodeltest`.
- The panel's sections, ordering, and hidden calendars. New test.
- Midnight rollover for events and tasks. New test; `TaskModel` has no
  midnight timer yet (see #31 below).
- With Calendar or Tasks off, or Akonadi stopped, the panel says so and mail
  keeps working. New test for the states; Plasma for a stopped Akonadi.
- **Open in Calendar**, **Open in Tasks**, and **Join** reach the right item.
  Plasma.
- Screen-reader order and names. Plasma, with Orca.

## Specify event, time-zone, reminder, and fallback behavior

Tracking: [#23](https://github.com/mikepadiernos/opus-mc/issues/23).

**What exists now:**

- **Display:** every view and the details convert times to the system time
  zone (`inSystemZone` in `src/calendar/eventeditdialog.cpp`, and
  `src/calendar/agendamodel.cpp`). Nothing shows an event's own zone.
- **Saving:** the dialog's date fields use the system zone.
  `EventEditDialog::editedEvent()` leaves times the user did not change as
  they were, and saves changed ones in the event's own zone; floating times
  stay floating, and all-day events are shown and kept as dates (#602). An
  all-day event made timed takes the system zone. The dialog cannot show the
  event's zone or choose another. Moving or resizing in the grid keeps the
  event's own zone and its time there across daylight-saving changes
  (`EventTiming::retimed`).
- **All-day events** are saved as dates, with the last day as the end
  (`allDayEventsKeepTheirLastDay`). New events start at the next whole hour
  today or 09:00 another day (`newEventsStartAtTheNextHour`).
- **Tests:** `eventeditdialogtest` and `eventtimingtest` set another system
  zone with `TZ` and use named zones: unchanged and changed times keep the
  zone, floating times stay floating, all-day events keep their dates, and
  moves cross a daylight-saving change.
- **Reminders:** events take offsets before the start; all-day events take
  09:00 on the day or days before; several are allowed; ones the dialog cannot
  show are kept. Tasks take 09:00 on the due date or days before (#343).
  Covered by `eventreminderstest` and `eventeditdialogtest`. Delivery is not
  verified (see #11 above).
- **Overlaps:** nothing warns about events that overlap in time.
- **Sync conflicts:** both versions are kept (#281), with a notification, and
  the Accounts window lists them (#255). The status bar counts changes waiting
  to sync (#320).
- **Permissions:** **New Event…** offers only calendars that can take items
  (`writableCalendars`), and the dialog refuses to save when there are none.
  Grid moves and invitation answers need change rights. **Edit…** and
  **Delete…** are disabled for events in calendars without change or delete
  rights, with a tooltip naming the calendar and account, and Enter or a
  double-click says the same (`KMail::EventRights`, `eventrightstest`).
- **Failures:** a failed save from the dialog shows the error in the message
  bar with **Edit Again**, which reopens the dialog with the values entered;
  only the last failed save is offered. Untested with a failing changer. The
  empty agenda cannot tell a stopped Akonadi from one still loading.
- **Validation:** an end before the start, or a repeat ending before the
  start, disables **Save** (`endBeforeStartIsRefused`).

**Specification:**

- **Time-zone display:** times show in the system zone. When an event's zone
  differs, the details and dialog also show its own time and zone, such as
  "09:00 (15:00 Europe/Berlin)".
- **Time-zone saving:** an edit keeps the event's zone unless the user picks
  another in the dialog; new events take the system zone. Unchanged times are
  never rewritten. Floating times stay floating.
- **All-day events** are dates and never move between days with the zone.
- **Recurrence** expands in the event's zone, so a weekly 09:00 meeting stays
  at 09:00 there across daylight-saving changes, and the views show the
  resulting local time.
- **Daylight-saving edges:** a time that does not exist moves to the next
  valid time with a note in the dialog; an ambiguous time takes the first
  occurrence.
- **System zone changes:** the views and the agenda's day boundary follow a
  new system zone without a restart.
- **Reminders** are alarms stored in the event or task, relative to the start
  or due date, and travel with it. The details list them. When delivery
  cannot be confirmed for this profile, the dialog says that reminders are
  kept but may not be shown.
- **Overlap feedback:** saving an event that overlaps a busy event in a shown
  calendar names the overlapping events in a note. The note never blocks
  saving.
- **Sync conflicts:** keep both versions, as now, and show the conflict copy
  in the Calendar list's status as well as in Accounts.
- **Permissions:** **Edit…**, **Delete…**, and grid moves are disabled for
  items in read-only calendars, with a tooltip naming the calendar and
  account. As an attendee, a change to the time or title asks first and
  explains that only your copy changes.
- **Save failures:** a failed save offers **Edit Again**, which reopens the
  dialog with the user's values. Messages say "saved on this computer" for a
  local save and never imply that the server accepted it.
- **Missing services:** a stopped Akonadi shows "The calendar service is not
  running" with **Retry**, not an empty agenda. A calendar resource that is
  offline stays readable and editable, with the pending count shown.
- **Mail independence:** none of these failures blocks mail.

**Acceptance:**

- All-day dates, new-event times, validation, and kept reminders. Offscreen:
  `eventeditdialogtest`, `eventreminderstest`.
- Grid moves keep the event's zone. Offscreen: `eventtimingtest`.
- Dialog edits keep the event's zone; floating times stay floating; recurrence
  across daylight-saving changes; shown times in two system zones. New tests
  that set `TZ` or a named `QTimeZone`.
- Overlap notes and disabled actions in read-only calendars. New test.
- **Edit Again** after a refused save. New test with a failing changer;
  CalDAV for a server refusal.
- Reminders shown with the app closed. Plasma.
- A stopped Akonadi and an offline resource. Plasma; Radicale for the offline
  part (`davofflinescenariotest`).

## Audit inherited KDE PIM task capabilities

Tracking: [#31](https://github.com/mikepadiernos/opus-mc/issues/31).

**What exists now:**

Inherited from KMail and KDE PIM:

- **Action items:** **Mark Thread as Action Item** sets the mail `$TODO`
  status (`thread_toact` in `src/kmmainwidget.cpp`). `CreateTaskJob`
  (`src/job/createtaskjob.cpp`) only changes that flag; it makes no to-do
  (`docs/development/feature-services.md`).
- **Follow-up reminders:** **Add Followup Reminder…**
  (`MessageActions::slotAddFollowupReminder` in `src/messageactions.cpp`)
  asks for a date and a to-do collection in MessageComposer's dialog, and
  `CreateFollowupReminderOnExistingMessageJob` passes both to MessageComposer's
  `FollowupReminderCreateJob`. The agent records the to-do's Akonadi item id
  (`todoId`) and marks that to-do completed when a reply arrives
  (`agents/followupreminderagent/jobs/followupreminderfinishtaskjob.cpp`).
  This is the only inherited path from mail to a to-do. The to-do is made by
  the external library and is not verified here; the agent's tests
  (`followupreminderinfotest`, `followupreminderconfigtest`) and
  `createfollowupreminderonexistingmessagejobtest` do not cover it.
- **Viewer plugins:** the create-to-do plugin from `kdepim-addons` would appear
  in the message menu if it loads. Not verified.
- **Kontact:** `src/kontactplugin/` is inherited and not used as a task host.

Built in this fork (M06):

- `KMail::TasksWorkspace` reads to-dos through `ETMCalendar` and saves with
  `IncidenceChanger`, its own dialogs off and errors in the message bar.
- **Lists:** by account in the accordion (#556), pinned All Tasks, Today,
  Overdue, and Scheduled (#564), read-only lists labelled (#359), and Local
  Calendar first, shared with events (#373).
- **Tasks:** grouped Overdue, Today, Upcoming, No Due Date, and Completed;
  complete and reopen (a repeating task moves to its next date); quick entry
  with a trailing date and priority (#351); tags and a tag filter (#343,
  #459); reminders (#343). Covered by `taskmodeltest` and
  `taskquickentrytest`.
- **Views:** a table with in-place and multi-row editing and CSV export
  (#485, #514, `tasktablemodeltest`), and a board by status, priority, or tag
  with undo (#516, `taskboardtest`).
- **Data sources:** Local Calendar, CalDAV task lists such as Nextcloud
  Tasks, and Google tasks (#500). The conflict guard watches to-dos.

Gaps and limits:

- No message-to-task action (#33).
- The edit dialog saves the due date as a date, so a task with a due time
  loses it when edited (`TaskEditDialog::editedTodo`). The dialog has no list
  chooser, start date, or repeat rule. Quick entry reads no times.
- Subtasks (`RELATED-TO`) are not shown; `TaskModel` is flat.
- `TaskModel` re-reads today only when it rebuilds; it has no midnight timer.
- Tasks do not appear in Calendar's views or agenda.
- The table does not group; the board has no columns by list; Deck is not
  supported; the design's linked-items column does not exist.
- Offline task changes and task conflicts are not tested against a server.
- Tasks do not report backend availability.
- The follow-up agent stores an Akonadi item id, which the design's link rule
  forbids for new links.
- `docs/CAVEATS.md` still says the table does not edit cells in place, which
  #514 changed.

**Specification:**

- **One store:** tasks are iCalendar to-dos in the profile's Akonadi
  collections. Opus MC adds no other task store.
- **Inherited paths:** the follow-up reminder stays. Its to-do appears in
  Tasks like any other. The action-item flag stays a mail flag and never
  becomes a to-do by itself.
- **Fixes to schedule:** keep due times when editing; roll the day over at
  midnight; show subtasks under their parent; report backend availability;
  add offline and conflict tests for to-dos.
- **Workstreams:** M06 owns the task store use, capture, lifecycle, list,
  table, and board, reminders, and message-to-task. M02 owns showing dated
  tasks in calendar views, the agenda, and My Day as read-only projections of
  the same to-dos; editing them opens Tasks.

**Acceptance:**

- Grouping, scopes, completion, tags, quick entry, table, and board.
  Offscreen: `taskmodeltest`, `taskquickentrytest`, `tasktablemodeltest`,
  `taskboardtest`.
- A follow-up reminder's to-do appears in Tasks and completes when a reply
  arrives. Plasma.
- The create-to-do plugin loads or not, and where it saves. Plasma.
- Due times survive an edit; midnight rollover; subtasks. New tests.
- Offline task changes and conflicts reach the server. New Radicale test.
- Tasks sync with Nextcloud Tasks. CalDAV, as listed in the TODO's "Verify the
  Tasks workspace".

## Specify mail-to-task handoffs and task storage/synchronization

Tracking: [#33](https://github.com/mikepadiernos/opus-mc/issues/33).

**What exists now:**

- No Opus MC action turns a message into a task. The roadmap's M06
  message-to-task item and the TODO's remaining work both list it as not done.
  The only inherited paths are the follow-up reminder and the unverified
  create-to-do plugin (see #31 above).
- **Storage:** tasks are saved through `IncidenceChanger` with
  `DestinationPolicyNeverAsk`. New tasks go to the chosen list, else Local
  Calendar, else the first list that takes tasks (`targetList`); the entry
  line names that list. Edits to read-only lists are refused
  (`tasktablemodeltest`).
- **Sync:** resources keep offline changes and replay them in order; the
  status bar counts changes waiting (#320); the conflict guard keeps both
  versions (#281); the Accounts window lists conflicts (#255).
- **Link rules:** the design names messages by `mid:` Message-ID, stores links
  in the task (`RELATED-TO`, `URL`, or `ATTACH`), never stores Akonadi item
  ids, and never changes messages (`docs/philosophy/design.md`, Connected
  records).

**Specification:**

- **Action:** **Create Task from Message…** appears in the message menu, the
  reader, and the command list when Tasks is on and available. It acts on one
  message; with several chosen it is disabled in the first version.
- **Dialog:** it opens Opus MC's task dialog with the subject as the title,
  no due date, and the list chosen in Tasks, else Local Calendar. The dialog
  shows the list and its account, and a list chooser limited to lists that
  take tasks. **Include message text**, off by default, quotes the plain text
  into the notes.
- **Consent:** nothing is saved until **Save**. **Cancel** leaves nothing
  behind. The message and its flags are never changed.
- **Source link:** the task stores an `ATTACH` with a `mid:` URI of the
  Message-ID, of type `message/rfc822`, labelled with the subject. Without a
  Message-ID the action says it cannot link and offers to create the task
  without a link.
- **Opening the source:** the task's details show **From message:** with the
  subject and **Open Message**, found by Message-ID in the profile. A missing
  message says it is not on this computer; the link is kept.
- **Duplicates:** when a task already links the same Message-ID, the dialog
  says so and offers to open it; creating another stays possible.
- **Inherited paths:** the follow-up reminder stays. If the create-to-do
  plugin loads, it is off by default once this action exists, so there is one
  way to do it.
- **Ownership:** tasks live only in Akonadi to-do collections. Settings hold
  collection ids and view choices only. Local Calendar holds tasks without an
  account; each online list names its account. Moving a task to another list
  is a confirmed copy and delete that names both lists.
- **Offline edits:** a save goes to the local copy at once and says "saved on
  this computer"; the resource sends it when online. The pending count
  includes tasks.
- **Conflicts:** both versions are kept by the conflict guard; the conflict
  copy keeps its source link.
- **Sync failure:** a change the server refuses stays local, with the reason
  and **Retry** or **Discard** in Accounts, as the
  [Nextcloud plan](../integrations/nextcloud.md#available-offline) proposes;
  it is never dropped silently.
- **Independence:** with Tasks off or unavailable, the action is hidden or
  disabled with the reason, and mail never waits on task data. Calendar data
  for the dialog loads only when it opens. Tasks works without mail; a broken
  link only says the message is missing.
- **Standalone:** the action uses Opus MC's own dialog and never KOrganizer or
  Kontact; check clean and coexisting installs under #47.

**Acceptance:**

- The dialog's defaults, list choice, consent, and quoting. New offscreen
  test.
- The `ATTACH` link survives a save and a reload, and duplicates are found.
  New offscreen test on a memory calendar.
- **Open Message** finds the message, and a missing one is reported. New
  isolated Akonadi test; Plasma for the full path.
- A task made offline from a message reaches the server with its link, and a
  conflict keeps both versions with the link. New Radicale test; CalDAV with
  Nextcloud Tasks.
- With Tasks off or Akonadi's calendar data unavailable, mail keeps working
  and the action explains why it is unavailable. Offscreen for the gating
  (`featureregistrytest` covers the registry); Plasma for the full path.
- Clean environment and coexistence. Plasma, under #47.

[event-behavior]: #specify-event-time-zone-reminder-and-fallback-behavior
[records]: ../philosophy/design.md#connected-records-across-the-suite-proposed
