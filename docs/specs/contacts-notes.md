# Contacts and Notes specifications

These specifications answer the planning issues of M03 Contacts and M05 Notes.
Each section says what the source on `develop` does today, the behavior
required from here on, and the checks that show it. Nothing here has been run
in a live Plasma session yet.

- **Offscreen** checks are the Qt tests that CI runs with
  `QT_QPA_PLATFORM=offscreen` (`.github/workflows/ci.yml`). They cover logic,
  not a real Akonadi store.
- **Live** checks need a Plasma session with a disposable profile and real
  address books or note sources, as tracked in
  [#207](https://github.com/mikepadiernos/opus-mc/issues/207).
- Some behavior comes from KDE libraries outside this repository. It is named
  as inherited, and was read in the upstream `pimcommon` and `akonadi-contacts`
  sources on their main branches. The installed versions may differ, so each
  such point has a live check.

## Verify address-book and recipient-completion boundaries

Tracking: [#8](https://github.com/mikepadiernos/opus-mc/issues/8).

**What exists now.** Recipient completion is inherited from KMail and does not
depend on the Contacts workspace.

- `KMComposerWin` (`src/editor/kmcomposerwin.cpp`) builds the recipient lines
  with `MessageComposer::RecipientsEditor` and the From line with
  `MessageComposer::ComposerLineEdit`, both given the recent-address settings.
  Both carry the comment `TODO add ldapactivities`, so LDAP servers limited to
  a Plasma Activity are not applied in the composer.
- The completion list comes from the inherited `PimCommon::AddresseeLineEdit`.
  From the third character typed, it offers:
  - contacts by name or email address, and contact groups by name, from every
    address book in Akonadi, with each address book's results under its
    display name;
  - **Contacts found in your data**: addresses from indexed mail, through
    Akonadi Search, without those on the exclusion list in
    `kpimbalooblacklist`;
  - recent addresses, while **Use recent addresses for autocompletion** is on
    (`src/configuredialog/configurecomposerpage.cpp`), up to the chosen
    maximum, 200 by default; 0 keeps none;
  - LDAP servers set up on the **LDAP server** tab of the account settings
    (`LdapCompetionTab` in `src/configuredialog/configureaccountpage.cpp`),
    asked only while the computer is online.
- **Configure Completion…** (`slotConfigureAddressCompletion`) sets the order
  of the sources and edits the recent addresses and the exclusion list.
- The composer's **Select Recipients…** and **Save Distribution List…**
  (`select_recipients`, `save_distribution_list`) come from the same editor.
  The second writes a contact group to an address book.
- The launcher `packaging/opus-mc` points `XDG_CONFIG_HOME`, `XDG_DATA_HOME`,
  `XDG_CACHE_HOME`, and `XDG_STATE_HOME` into the profile, and names the
  Akonadi instance `opus-mc-` with a hash of the profile path.
  `OpusMC::verifyRuntimeIsolation()` (`src/runtimeisolation.cpp`) refuses
  agents missing from `packaging/runtime/agents.json`. The address-book
  resources allowed there are the local contacts, vCard file, vCard folder,
  DAV groupware (CardDAV, including Nextcloud), and Google resources, with the
  indexing agent. So the address books, recent addresses, exclusion list, and
  LDAP settings that completion uses belong to the profile, not to the
  desktop's KAddressBook. This is read from the launcher; it has not been
  seen in a live session.
- The composer does not consult `KMail::FeatureRegistry`. Turning Contacts off,
  or building without `OPUS_MC_WITH_CONTACTS_WORKSPACE`, leaves completion and
  **Address Book** in place, as `docs/development/feature-services.md`
  requires.
- **Address Book** in the main window (`slotRunAddressBook` in
  `src/kmlaunchexternalcomponent.cpp`) and in the composer
  (`KMComposerWin::slotAddressBook`) starts the separate `kaddressbook`. It is
  disabled, without saying why, when that program is not installed. Whether
  the program reaches the profile's Akonadi instance has not been checked.
- `KMail::AddressBookPhotos` (`src/widgets/addressbookphotos.cpp`, from #425)
  looks up sender pictures by exact address in Akonadi and uses only photos
  stored in the contact.
- No offscreen test covers completion. `kmcomposerwintest` builds a composer
  to test signing, encryption, identities, and key trust shown on recipients.

**Specification.**

- Sources: completion uses only the four sources above, all kept in the
  profile. Any new source gets its own setting, off by default when it uses
  the network.
- Source names: every suggestion shows where it comes from. Address-book
  results name the address book and, where two share a name, the account,
  such as "Nextcloud › Contacts". The inherited list names only the address
  book, so the account part is a change to make.
- Account boundary: completion covers the whole profile. The account or
  identity a message is sent from hides no address book. Limiting suggestions
  per identity is not planned.
- Network: only configured LDAP servers are asked while typing, and only while
  online. Address-book suggestions come from the local Akonadi copy; a CardDAV
  or Google address book is not asked live.
- LDAP and Activities: once the `ldapactivities` comments are resolved, the
  composer asks only the servers of the current Activity. Until then, as the
  comments suggest, it may ask every configured server.
- Unavailable sources: when Akonadi, an address book, the mail index, or an
  LDAP server cannot answer, the composer still opens, typed addresses are
  kept as typed, and sending works. Completion shows what the other sources
  give and raises no dialog. Sending never waits for a lookup.
- Writes: completion never changes an address book. The composer writes to an
  address book only through **Save Distribution List…**, which names the
  address book it saves to. Recent addresses stay on this computer and can be
  cleared in **Configure Completion…**.
- Contacts off: turning the Contacts feature off, or a build without it,
  changes neither completion nor **Address Book**.
- **Address Book**: when `kaddressbook` is missing, the action stays disabled
  and its tooltip says the separate address book is not installed. When it
  runs, it must show the profile's address books.

**Acceptance.**

- Offscreen: none exists for completion. Add one that builds the composer's
  recipient lines with no address book available and checks that typed
  addresses are kept.
- Live, in a profile with Local Address Book and a CardDAV address book:
  - Type three letters of a contact from each and confirm both appear, each
    under its address book.
  - Type an address seen only in received mail and confirm it appears under
    **Contacts found in your data**; exclude it and confirm it no longer does.
  - Send to a new address and confirm it is offered as a recent address; set
    the maximum to 0 and confirm none are kept.
  - Confirm no address book from the desktop's own KAddressBook appears.
  - With the network off, confirm CardDAV contacts still complete, no LDAP
    query is made, and a message can be written and queued.
  - Turn **Contacts** off in **Settings → Misc → Features** and confirm
    completion and **Address Book** still work (also listed under "Finish
    feature flags" in `docs/TODO.md`).
  - Start **Address Book** and confirm it lists this profile's address books.
  - Choose **Save Distribution List…** and confirm it names the address book.

## Define contextual contact-panel actions

Tracking: [#16](https://github.com/mikepadiernos/opus-mc/issues/16).

**What exists now.** The people on a message can be written to, and the
inherited address-link menu offers contact actions; the Contacts panel itself
is not built.

- **Write To** (#534): Space in the preview opens
  `KMail::MessageContactsSelector` (`src/widgets/messagecontactsselector.cpp`)
  with `KMail::MessageContacts::participants()`
  (`src/widgets/messagecontacts.cpp`): each From, Reply-To, To, and Cc address
  once, ignoring case, with every role it has. A link or button focused in the
  message keeps its Space. Enter writes to the focused person, Ctrl+Space
  marks several, and Escape, Left, or the chosen Left letter goes back. The
  composer opens through `ComposeNewMessageJob` with the shown folder's
  settings, so its identity applies. Nothing is sent, and no address book is
  read or written. `messagecontactstest` covers it:
  `listsEachAddressOnceWithItsRoles`, `writesRecipients`,
  `selectorMarksAndWrites`, and `selectorFollowsChosenLetters`.
- Right-clicking an address in a message (`KMMainWidget::showMessagePopup`,
  and the same in `src/kmreadermainwin.cpp`) first looks it up with
  `Akonadi::ContactSearchJob`: exact match, at most one result, in the local
  copy. The menu offers **New Message To…**, **Reply To…**, and **Forward
  To…**; then **Edit contact…** or **Show Contact** when a contact matched, or
  **Add to Address Book** and **Add to Existing Contact** when none did; then
  **Show HTML Format** and the copy action. With at most one result, the
  branch that offers **Open in Address Book** is never reached in either
  window. `KMail::ContactMenuActions` (`src/contacts/contactmenuactions.cpp`)
  makes the choice, covered by `contactmenuactionstest`.
- **Edit contact…** is offered only when the contact's address book allows
  changing contacts (#604): `KMReaderWin::setContactItem` reads its rights
  with `Akonadi::CollectionFetchJob`. Otherwise, and until the rights are
  read, the same item is **Show Contact**, which opens KDE's read-only
  contact viewer. A message's own window waits for the rights before showing
  the menu; in the main window the item changes when they arrive.
- The other inherited items write to address books. **Add to Address
  Book** uses `Akonadi::AddEmailAddressJob`, which asks for an address book
  only when more than one takes contacts. The **Show HTML Format** choices are
  saved in the contact through `Akonadi::AddEmailDisplayJob`. **Open in
  Address Book** uses `Akonadi::OpenEmailAddressJob`, which upstream opens the
  contact editor and, when no contact matches, first creates one.
- The Contacts workspace offers **Write Email…**, **Copy Email Address**, and
  **Copy Phone Number** (#345) through `KMail::ContactHandoffs`, covered by
  `contacthandoffstest`. **Copy Email Address** copies the name with the
  address, such as `Ada Lovelace <ada@home.example>`.
- Sender pictures use `KMail::AddressBookPhotos`: exact local lookups, four at
  a time, photos stored in the contact only.
- Not built: the **Contacts** panel in a side column; address-book names,
  photos, and organizations in it; **Open in Contacts**; and the
  `--addressbook` option (roadmap M03 items 3 and 5).

**Specification.** The panel follows the
[contextual panels](../philosophy/design.md#contextual-panels-proposed) design
and is hidden by default.

- Rows: one per address from `MessageContacts::participants()`, in header
  order, with the name the message gives, the address, and its roles. A
  Reply-To equal to From is one row with both roles.
- Address-book details: while the Contacts feature is on, each row looks up
  its address in the local Akonadi copy by exact match.
  - One match adds the contact's name, stored photo, and organization, and
    names its address book and account.
  - Several matches say how many and in which address books; none is chosen
    for the user.
  - No match says the person is not in the address books.
- Lookups: local only. Never LDAP, never a photo given as a link, and never a
  download of headers or bodies. At most four run at once, as in
  `AddressBookPhotos`. The message shows at once and rows fill in as lookups
  return. When the address books cannot be read, the panel says so and keeps
  the header data.
- Actions for a row, and for marked rows where they apply:
  - **Write To**: always. Opens a composer as **Write To** does now; marked
    rows give one composer for all of them.
  - **Copy Address**: always. Copies the same text as the Contacts workspace,
    the name with the address.
  - **Open in Contacts**: only while the Contacts feature is on and the
    address matched. Shows the Contacts workspace with the contact's address
    book and the contact chosen. With several matches it asks which. It never
    creates or changes a contact.
  - **Add to Contacts…**: only when nothing matched and some address book
    takes new contacts. Opens the contact editor with the name and address
    filled in and the target address book shown, Local Address Book first. It
    saves only when the user confirms.
  - **Edit Contact…**: only for a single match whose address book allows
    changes. Otherwise the row says the address book is read-only.
- The inherited address-link menu follows the same rules: **Edit contact…**
  only where the address book allows changes; **Open in Address Book** never
  creates a contact; and **Show HTML Format** says that the choice is saved in
  the contact, and in which address book.
- Keyboard: Space in the preview still opens **Write To**. Tab reaches the
  panel; Up and Down move between rows, Ctrl+Space marks, Enter writes, and
  the Menu key opens a row's actions. Escape returns focus to the preview.
- Screen readers: a row's accessible name gives the name, address, roles, and,
  when matched, the address book. Photos are decorative. Marks and their count
  are announced as `MessageContactsSelector` does now.
- Mail first: nothing in the panel blocks reading, replying, or sending, and
  hiding the panel stops its lookups.

**Acceptance.**

- Offscreen, existing: `messagecontactstest` (people, roles, writing, marking,
  and the letters) and `contacthandoffstest` (the copied address and phone
  number).
- Offscreen, to add: which actions a row offers for each combination of
  feature state, number of matches, and address-book rights; and the rows'
  accessible names.
- Live:
  - Open a message from someone in two address books and someone in none, and
    confirm the counts, address books, and actions shown.
  - Turn Contacts off and confirm only **Write To** and **Copy Address**
    remain, with header data only.
  - Choose **Open in Contacts** and confirm the workspace shows that contact;
    choose **Add to Contacts…**, cancel, and confirm no contact was made.
  - Right-click an address whose contact is in a read-only address book and
    confirm **Edit contact…** is not offered.
  - With one contact whose photo is stored and one whose photo is a link,
    confirm only the stored one shows and no network request is made.
  - Read the panel with a screen reader and confirm rows read as specified.

## Specify duplicate handling, privacy, and contact-write permissions

Tracking: [#22](https://github.com/mikepadiernos/opus-mc/issues/22).

**What exists now.** Every write in the Contacts workspace goes through
Akonadi, so it is saved on this computer at once and sent when the account is
online. `KMail::ContactsWorkspace` (`src/contacts/contactsworkspace.cpp`)
checks the address book's rights first.

- **New Contact…**, **New Group…**, and **Import vCard…** use the chosen
  address book when it allows adding. Otherwise they use Local Address Book
  (#373), or else the first address book that allows adding. Import reports
  how many contacts came in, into which address book, and how many could not
  (#347, `vcardtransfertest`).
- **Edit…** needs the right to change. **Delete…** needs the right to delete
  and asks first (#312).
- **Copy To** lists the other address books that take the entry's type and
  allow adding. **Move To** also needs the right to delete from the source
  (`contactdestinationstest`: `listsTheOtherWritableAddressBooks` and
  `movingNeedsTheRightToRemove`).
- A failed write shows its error in a message bar above the columns.
- **Find Duplicates…** (#518) uses `KMail::ContactDuplicates`, covered by
  `contactduplicatestest`, and `KMail::DuplicatesDialog`:
  - It looks only in the chosen address book, never across address books.
  - It matches the same email address, ignoring case and spaces; the same
    phone number by its last nine digits, when it has at least seven; or the
    same name, ignoring case, punctuation, and word order
    (`findsBySharedDetails`).
  - Matches join into sets through shared contacts
    (`joinsSetsThroughAThirdContact`).
  - The most complete contact is kept by default (`choosesTheMostComplete`),
    shown in bold, and **Keep This One** keeps another.
  - Every set is ticked at first, including those matched by name only.
  - Where the address book does not allow changing and deleting, it reports
    how many sets it found and merges none.
  - After the user confirms, it saves a vCard 3.0 file of every contact
    involved as `contact-merges/merge-<date>-<time>.vcf` in the app's data
    folder, inside the profile. If that fails, nothing is merged.
  - It adds the others' email addresses, phone numbers, postal addresses,
    links, categories, and notes to the kept contact and fills its empty
    fields (`mergesDetails`), points groups at the kept contact
    (`redirectsGroups`), saves the kept contact, and then deletes the others.
- Group updates start before the kept contact is saved. If that save fails,
  the other contacts stay, but groups may already list the kept contact in
  their place.
- Favorites are kept as Akonadi item ids in the `[Contacts]` group of the
  profile's settings (#569, `contactfavoritestest`).
- Inherited writes outside the workspace: **New AddressBook Contact…**
  (`CreateNewContactJob`), the address-link items described under
  [contextual actions](#define-contextual-contact-panel-actions), and the
  composer's **Save Distribution List…**.
- Not built: the explicit import of existing KAddressBook sources (M03
  item 9), the one part left open in the issue's comments.

**Specification: duplicates.**

- Scope stays one address book. Copies in different address books, such as a
  work and a personal one, are often deliberate, and **Copy To** makes them on
  purpose.
- Sets that share an email address or phone number are ticked at first. Sets
  matched by name only are listed but not ticked.
- The kept contact is marked with text, such as "Kept", not by bold alone.
- Order of a merge: save the vCard copy; save the kept contact; then update
  groups; then delete the others. Nothing is deleted or regrouped unless the
  kept contact was saved.
- The result names how many sets were merged, which failed and why, and the
  copy's file. A failed set keeps all its contacts.
- Undo: importing the copy brings back every contact as it was, beside the
  merged one, which can then be deleted. The result message says this.

**Specification: write permissions.**

- An action that writes is enabled only where the address book allows that
  write. A disabled one says why in its tooltip, such as "This address book
  does not allow changes".
- The target is named before or as the write happens. The contact and group
  editors show the target address book. When the chosen address book does not
  allow adding, **Import vCard…** asks before importing into another one
  instead of switching quietly.
- Nothing writes without an explicit action. Lookups, completion, panels,
  photos, and favorites never change an address book, and no action that
  opens a contact creates one.
- **Move To** keeps the contact in its source until it has been added to the
  target; an error names both address books.
- Offline changes wait on this computer and are counted in the status bar.
  Server refusals and conflicts appear in **Accounts** as for other changes.

**Specification: privacy.**

- Contact data leaves this computer only through the sync of the account that
  owns the address book, or a file the user exports.
- Merge copies hold full contact details in plain vCard files in the
  profile's data folder. They are never deleted automatically, and the result
  message gives their path. Whether to offer a way to list and delete them is
  a product decision.
- Favorites keep only item ids, in the profile's settings.
- Import from KAddressBook, when built: started explicitly, lists the sources
  found, copies their contacts into an address book of this profile the user
  chooses, never changes or removes the originals, reports counts, and skips
  contacts it already imported. Online address books, such as CardDAV, are
  added as accounts instead of copied.

**Acceptance.**

- Offscreen, existing: `contactduplicatestest` (`findsBySharedDetails`,
  `joinsSetsThroughAThirdContact`, `choosesTheMostComplete`,
  `mergesDetails`, `redirectsGroups`), `contactdestinationstest`,
  `vcardtransfertest` (`readsSeveralContacts`, `writesWhatItReads`), and
  `contactfavoritestest`.
- Offscreen, to add: name-only sets start unticked; the kept contact's text
  label; and the order of merge steps, in an Akonadi test environment like the
  one `markdownnotesresourcetest` uses.
- Live, from "Verify the in-window address book" in `docs/TODO.md`: add, edit,
  delete, move, and copy contacts between Local Address Book and a CardDAV
  address book, also offline; confirm a read-only address book offers only
  **Copy To**.
- Live, duplicates: two contacts with the same email address and a third with
  the same phone number written another way, one in a group. Confirm one set,
  the merged details, the group listing the kept contact, the others gone here
  and on the server, and that importing the copy brings them back.
- Live, failure: make the kept contact's save fail, for example by making the
  address book read-only on the server, and confirm no contact is deleted and
  no group changes.

## Plan address-book browsing, search, and contact actions

Tracking: [#25](https://github.com/mikepadiernos/opus-mc/issues/25).

**What exists now.** The baseline is the in-window address book, run offscreen
only.

- **Contacts** shows `KMail::ContactsWorkspace` in place of Mail (#127) through
  `KMail::FeatureWorkspaceStack`; `featureworkspacestacktest` covers switching
  and the blocking of mail shortcuts.
- Address books: an accordion with accounts as sections (#556) and Local
  Address Book first (#373, #456). Above them, **All Contacts** and
  **Favorites** with counts (#569).
- Contacts: a list with name and email columns, sorted by name, and a search
  line. The viewer uses KDE's read-only `Akonadi::ContactViewer` and
  `Akonadi::ContactGroupViewer`.
- Search uses the inherited `Akonadi::ContactsFilterProxyModel` on the current
  list. Upstream it matches names, nickname, email addresses, postal address
  parts, phone numbers as written, birthday, categories, title, role,
  organization, department, note, web address, and custom fields; groups match
  by name and their members' names and addresses. Accents and case are ignored
  in names, email addresses, title, organization, department, and note. Phone
  numbers are compared as written, so "5550100" does not find "555 0100".
- Keyboard: `KMail::ColumnNavigator` moves between columns with Left and
  Right; Space in the address books starts a contact, and Enter on a contact
  moves to the viewer (#540). A path bar names the columns (#562). Accessible
  names: "Address books", "Contact views", and "Contacts".
- Actions: those listed under the write permissions of #22 above, plus
  **Write Email…**, the copy actions, and favorites.
- Not built: the address book shown on rows in **All Contacts**,
  **Favorites**, and search results; the address book and its rights in the
  viewer; messages for an empty or unavailable address book; presentation
  settings (M03 item 7); related messages and events (M03 item 8); contact
  actions toward events and notes; `--addressbook`; and KAddressBook import.

**Specification: browsing and details.**

- Keep the three columns: address books with pinned views, contacts, and the
  viewer.
- Source on every row: where a list mixes address books, as in **All
  Contacts**, **Favorites**, and their search results, each row names its
  address book, and its account when names repeat.
- Viewer header: names the address book and account, and says "Read-only"
  when the address book does not allow changes.
- Explicit target: with a pinned view chosen, **New Contact…** goes to Local
  Address Book and the editor says so.
- Details show only fields the address book stores. Sorting and visible
  columns offer only such fields (M03 item 7).
- The viewer shows photos stored in the contact only and loads nothing from
  the network.

**Specification: search.**

- Search covers the fields above in the current list: the chosen address book
  or pinned view.
- Phone numbers also match by digits alone, ignoring spaces, dashes, and
  brackets.
- An empty result says that no contact matches, and clearing the search
  returns to the contact chosen before.

**Specification: contact actions.**

- Built: **Write Email…**, **Copy Email Address**, **Copy Phone Number**,
  **Add to Favorites**, **Edit…**, **Delete…**, **Move To**, and
  **Copy To**.
  For a group, **Write Email…** writes to its members and says so when none
  has an address.
- Planned, each opening an editor or search and saving nothing by itself:
  - **Show Related Messages**: searches local mail for the contact's
    addresses (M03 item 8).
  - **New Event With…**: a new event with the contact as attendee, under M02.
  - **New Note About…**: a note that links to the contact by its vCard UID,
    as in "Connected records across the suite" in the
    [design](../philosophy/design.md).
- `--addressbook` opens the Contacts workspace while the feature is on, and the
  separate address book otherwise.
- Moves, vCard import and export, and failed writes follow
  [#22](#specify-duplicate-handling-privacy-and-contact-write-permissions).

**Specification: keyboard, screen readers, and unavailable services.**

- Every button and menu action can be reached from the keyboard. The Menu key
  opens the current contact's menu at its row. Escape in the search line
  clears it and returns to the list.
- A row reads its name, first address, and address book. A favorite is read
  as "Favorite", not only shown as a star. A disabled action's tooltip and
  accessible description say why.
- When Akonadi cannot be reached, the workspace says the address books are not
  available; Mail is unaffected. An offline account's address books stay
  readable and editable and are marked offline. With no address book at all,
  Local Address Book is created on first use, as now.

**Dependencies.** The M00 accordion and feature registry (built), M02 events,
M05 and M08 connected records, and the DAV resource for CardDAV and Nextcloud.

**Implementation slices to file before claiming support.**

- Source on rows, the viewer header, and why an action is disabled.
- Phone-number search by digits, and the empty and unavailable states.
- The Contacts panel from
  [#16](https://github.com/mikepadiernos/opus-mc/issues/16).
- Related messages (M03 item 8) and the event and note actions.
- `--addressbook`.
- KAddressBook import (M03 item 9).
- Presentation settings (M03 item 7).
- The live run of "Verify the in-window address book" in `docs/TODO.md`.

**Acceptance.**

- Offscreen, existing: `featureworkspacestacktest`, `contactfavoritestest`
  (`listsAndStarsFavorites`), `contacthandoffstest`, `contactdestinationstest`,
  `vcardtransfertest`, and `contactduplicatestest`.
- Offscreen, to add: a model test that rows in **All Contacts** name their
  address book; and a phone search test with numbers written several ways.
- Live:
  - The checks under "Verify the in-window address book" in `docs/TODO.md`.
  - In **All Contacts**, confirm two contacts with the same name in different
    address books are told apart by their address book.
  - Choose a contact in a read-only address book and confirm the viewer says
    so and **Edit…** explains why it is disabled.
  - Search "5550100" for a contact stored as "555 0100".
  - Stop the account's network and confirm the address book stays readable;
    confirm Mail and composing still work.
  - Go through the workspace with a screen reader and the keyboard only.

## Specify note organization, search, tags, and cross-links

Tracking: [#30](https://github.com/mikepadiernos/opus-mc/issues/30).

**What exists now.** Most of the organization is built. Linking to mail,
events, tasks, and contacts is not.

- Stores: `akonadi_opusmc_markdown_notes_resource` (`agents/markdownnotes/`,
  from #305) serves a folder of `.md` files, with subfolders as folders and a
  conflict copy when a note changed in two places (`notefilestest`,
  `markdownnotesresourcetest`). The Nextcloud Notes resource
  (`agents/nextcloudnotes/`, from #455) shows categories as folders. It reads
  Nextcloud's favorite flag and leaves it unchanged, but the app does not show
  it (`nextcloudnotesclient.cpp`; `nextcloudnotesresourcetest`).
- `KMail::NotesWorkspace` (`src/notes/notesworkspace.cpp`, from #307) shows
  every note source in one accordion, with sources as sections (#556) and
  Local Notes first (#373, #456).
- Search: `NoteListModel::setSearchText` lists notes whose title or text
  contains the search, ignoring case, within the chosen folder, pinned view,
  or tag. It reads the text already loaded; it uses no index.
- Tags (#327, #361): `KMail::NoteTags` reads inline `#tags`, nested tags, and
  `tags:` in front matter, ignoring code, headings, and numbers. The **Tags**
  list counts notes across every source, and **Rename Tag…** lists the notes
  that will change by title before rewriting them (`notetagstest`).
- Filter (#521): `KMail::NoteFilter` takes tags with **Match All** or **Match
  Any**, **Open Checklist Items**, **Links to Notes**, and **Changed**. It
  combines with the search and the chosen tag, is kept in the `[Notes]` group
  of the profile's settings, and the button shows how many parts are on
  (`notefiltertest`; `filtersWithTheFilter` in `notelistmodeltest`).
- Pinned views (#568, #580): **All Notes**, **Favorites**, **Recent** (the
  past week), and **Journal**. Favorites are kept as item ids in `[Notes]`
  (`pinnedViewsListFavoritesAndRecentNotes` and
  `journalListsDailyNotesByDay` in `notelistmodeltest`; `notejournaltest`).
  **Today** opens or starts the day's note (#353).
- Sources (#613): with notes from more than one source, **All Notes**,
  **Favorites**, **Recent**, **Journal**, and a chosen tag show each note's
  source by its account name, dimmed after the title and in the tooltip; a
  folder's list does not (`namesSourcesOnlyWhenThereAreSeveral` in
  `notelistmodeltest`).
- Links (#329 and this issue): `KMail::NoteLinks` reads `[[Note]]`,
  `[[Note|label]]`, `[[Note#Heading]]`, and `![[embeds]]`, outside code. A link
  matches a note by its path or title, with or without `.md`, in any folder,
  ignoring case. **Linked from** lists notes that link to the open one, and
  **Links to** lists its own links, with notes not created yet in italics and
  a tooltip; choosing one offers to create it. Embedded notes show one level
  deep (`notelinkstest`, `notepreviewtest`).
- Privacy: the preview loads images only from the notes folder, opens
  attachments only inside it, and opens web links only when clicked
  (`loadsOnlyFilesInTheNotesFolder` and
  `attachmentLinksOpenOnlyFilesInTheNotesFolder` in `notepreviewtest`).
- Keyboard and screen readers: accessible names "Note folders", "Note views",
  "Tags", "Notes", "Note text in Markdown", "Formatted note", "Notes that link
  to this note", and "Notes this note links to". The Menu key on the note list
  opens the favorites menu for the current note. Favorites are read as
  "favorite" and links to notes not created yet as "not created yet" (#613;
  `favoritesSayItInText` in `notelistmodeltest`).
- Gaps seen in the source:
  - Links, backlinks, embeds, and **Rename Tag…** span every source. A link
    opens the first note that matches in any source.
- Not built: saved filters as pinned views; renaming a note, and updating links
  when one is renamed; the graph; links to messages, events, tasks, and
  contacts; and **Make Task**.

**Specification: organization.**

- Folders are the categories, nested as deep as the source allows; Nextcloud
  categories are folders. There is no separate category field.
- Favorites stay in the profile's settings and never change Nextcloud's
  favorite flag. Whether to show and sync that flag is a product decision.
- Pinned views, in order: **All Notes**, **Favorites**, **Recent**,
  **Journal**, then saved filters.

**Specification: search and filters.**

- Search finds the text as typed, ignoring case, in titles and text, within
  the current scope, combined with **Filter** and the chosen tag.
- Where the scope spans sources, each listed note names its source.
- **Save Filter…** keeps a name, the filter, the search text, and an optional
  folder or tag. It appears as a pinned view after **Journal**, with a count,
  and its menu offers **Rename…** and **Delete…**. Deleting a saved filter
  never changes a note.
- Saved filters live in the profile's settings, not in the notes folder.
  Whether to share them with opus-fm through the folder is a product decision.

**Specification: tags.**

- Tags stay in the notes' text, as now.
- **Rename Tag…** lists each note with its source and folder before changing
  anything. A Nextcloud note changed this way is sent like any other edit.

**Specification: links between notes.**

- Syntax stays as now.
- A link resolves to a note in the same folder first, then the same source,
  then another source. When several notes match at the same step, **Links
  to** lists each, and opening the link asks which.
- A link that resolves in another source names that source in **Links to**,
  in **Linked from**, and above an embedded note.
- A note created from a link goes into the linking note's folder.
- Renaming a note, once it exists, offers to update the links to it. The
  notes that would change are listed first, with their source, as **Rename
  Tag…** does; nothing changes without confirmation.
- The graph is optional and reads the same links. M05 does not need it.

**Specification: links to the suite.** These follow "Connected records across
the suite" in the [design](../philosophy/design.md).

- Links are standard Markdown links stored in the note. A message is named by
  its Message-ID with `mid:`, a contact by its vCard UID, and an event or task
  by its iCalendar UID. The link form for UIDs is decided under M08. Akonadi
  item ids are never stored in a note.
- Adding a link copies no content from the linked record; quoting is a
  separate, explicit choice.
- Opening a link switches to the feature that owns the record when that
  feature is on. When the record is missing or the feature is off, the note
  says so and keeps the link. Opening a link never fetches remote content.
- A link from a note never changes the linked record, and deleting a note
  removes nothing elsewhere.

**Specification: privacy.**

- The preview keeps its current limits: images and attachments only from the
  notes folder, web links only when clicked.
- Embedded notes are shown in the preview only; their text is never saved
  into the embedding note.
- Tags and links travel with the files; favorites, filters, and saved filters
  stay in the profile.

**Specification: keyboard and screen readers.**

- Each column, the **Tags** list, **Linked from**, and **Links to** can be
  reached with the keyboard, and Enter opens the chosen note.
- The Menu key opens the menu of the current note and the current tag.
- A favorite reads as "Favorite" and a note not created yet reads as "not
  created yet", in addition to the star and the italics.
- The **Filter** button's text gives how many parts are on, and its tooltip
  how many notes match, as now. The save state below the editor is readable by
  screen readers.

**Acceptance.**

- Offscreen, existing:
  - `notelistmodeltest`: `listsNotesNewestFirstByTitle`, `filtersByTag`,
    `filtersWithTheFilter`, `pinnedViewsListFavoritesAndRecentNotes`, and
    `journalListsDailyNotesByDay`.
  - `notefiltertest`: `matchesAllOrAnyTags`, `findsOpenChecklistItems`,
    `findsLinks`, `filtersByWhenChanged`, and `combinesFilters`.
  - `notetagstest`: `extract`, `matchesNestedTags`, `countsNotesPerTag`,
    `renamed`, and `renamingNeedsTwoTags`.
  - `notelinkstest`: `extractsLinks`, `embedsNotesInPlace`,
    `findsHeadingsAndSections`, and `matchesNotesByFileNameOrTitle`.
  - `notepreviewtest`, `notejournaltest`, `noteattachmentstest`, and the
    resource tests under `agents/`.
- Offscreen, to add: link resolution by folder, then source; saving and
  reading saved filters; and updating links on rename, once built.
- Live:
  - Make notes called Plan in Local Notes and in a Nextcloud account, link to
    Plan from each, and confirm each link opens the note in its own source and
    the other is named with its source.
  - In **All Notes**, search a word found in both sources and confirm each
    note names its source.
  - Rename a tag used in both sources and confirm the list names the sources
    and both files change.
  - Save a filter, restart, and confirm the pinned view and its count return.
  - Embed a note that holds a remote image and confirm nothing is loaded.
  - Go through Notes with a screen reader and the keyboard only, including the
    **Filter** menu, a tag's menu, **Linked from**, and **Links to**.
