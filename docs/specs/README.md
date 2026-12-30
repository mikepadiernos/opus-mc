# Specifications

These documents answer the planning issues: what exists now, verified in the
source, the behavior each area should have, and the checks that show it works.
They are plans, not claims that the proposed behavior is built; the
[user guide](../philosophy/user-guide.md) describes what is.

- [Native identity and ownership](native-identity.md): the dependency audit,
  profile and agent ownership with explicit import, feature lifecycle
  contracts, and the live checks for clean installs and coexistence.
- [Mail](mail.md): inherited workflows, account setup and outbox recovery,
  triage and bulk actions, and cross-account search and views.
- [Calendar and Tasks](calendar-tasks.md): the calendar workspace and agenda,
  KDE PIM handoffs, a My Day panel, events and time zones, inherited task
  capabilities, and mail-to-task handoffs.
- [Contacts and Notes](contacts-notes.md): recipient completion, contact
  actions, duplicates and write permissions, address-book browsing, and note
  organization and links.
- [Workspace and integrations](workspace-integrations.md): the shell and
  panels, saved workspaces, accessibility and restoration checks, desktop
  handoffs, file access and sharing, and Activities.
- [Quality](quality.md): performance baselines, release gates, accessibility
  and localization criteria, and code-health refinements.
- [Inherited TODO and FIXME markers](inherited-todos.md): the triage of the
  markers the KMail baseline brought.

Each section names the product decisions it leaves open. A decision is made in
its issue and then recorded here.
