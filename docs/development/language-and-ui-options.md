# Language and UI rewrite assessment

This is an options review, not an implementation plan. It evaluates where
another language or UI toolkit could help without assuming that a rewrite is
itself an improvement.

## Project baseline

KMail is an established C++/Qt Widgets application built around KDE PIM and
Akonadi. The top-level CMake project declares Qt DBus, Network, Test, Widgets,
and WebEngineWidgets, and the application links its own code with KDE and PIM
libraries. Its application startup, menus, composer, reader, jobs, plugins,
D-Bus contracts, and Akonadi models therefore already share Qt object ownership
and KDE service boundaries.

The small `src/search/` implementation is also Qt/Akonadi orchestration: QObject
jobs, `KJob`, Akonadi collections, indexing APIs, timers, and D-Bus. It is not a
standalone search engine that can be replaced without recreating those
contracts. The repository has QtTest coverage, including Akonadi-isolated tests.
The documented performance tool currently measures C++ build times; the roadmap
separately calls for application runtime baselines.

## Candidate assessment

### Qt Quick / QML, potentially Kirigami

Potential scope: a new, isolated workspace overview or configurable home
surface. **Worth a bounded prototype.** It could help with new, highly adaptable
layouts, but the current application is Widgets/KXmlGui-oriented and no Qt Quick
dependency is declared. Keep existing mail views, menus, dialogs, composer, and
reader in Widgets unless a tested prototype proves a concrete benefit.

### Rust

Potential scope: a future project-owned pure query-normalization/scoring
function or parser with a stable value-only boundary, if profiling or
input-safety requirements justify it. **Conditional; no current module warrants
a rewrite from the evidence reviewed.** Keep QObject, KJob, Akonadi, KMime, and
KDE service work in C++. The current indexing code is framework orchestration,
not a language-neutral algorithm.

### Go

Potential scope: standalone developer tooling, fixture servers, or an
independently justified external service. **Not a core-application rewrite
candidate.** A separate process can be useful for tools, but would add
deployment and IPC work and would not integrate directly with Qt/KDE ownership
or Akonadi. Do not create a service that duplicates mail storage or
synchronization.

### Zig

Potential scope: a narrowly scoped standalone utility or experiment where
low-level control is itself needed. **No production target identified.** The
current code relies on C++ Qt/KDE APIs, while a Zig addition would introduce a
second build/runtime toolchain and interop layer without an evidenced hotspot or
product requirement.

### Other UI/toolkit stacks

No scope is identified for the desktop client. **Do not replace Qt/KDE.** A
second toolkit would fragment accessibility, theming, actions, dialogs,
packaging, and desktop integration. Consider another library only for a
separately scoped capability with a clear KDE integration contract.

## Recommended path

The [standalone suite target](architecture.md#standalone-suite-target) governs
this assessment: reuse of Qt/KDE libraries is compatible with independence from
KMail, Kontact, and KOrganizer applications. Preserving useful backend contracts
does not mean keeping their application IDs, host activation, plugins, or
profile ownership. A language rewrite is not a prerequisite for the native
identity/lifecycle migration.

1. **Keep the existing client in C++/Qt Widgets.** Preserve KDE PIM, Akonadi,
   KMime, KXmlGui, and compatible backend/user-data contracts; deliberately
   migrate application-specific plugin and D-Bus coupling. First address
   maintainability with small behavior-preserving C++ extractions and focused
   tests, not a broad translation of upstream code.
2. **Prototype Qt Quick only for new UI.** If the planned workspace surface
   needs a more adaptable layout than Widgets can provide, build one isolated
   QML view with Qt Quick Controls and, if its desktop behavior fits, Kirigami
   components, backed by existing C++ models and actions. Check Plasma theming,
   keyboard-only operation, accessibility, localization, scaling, startup cost,
   and packaging before expanding the experiment. Keep a Widgets fallback until
   the prototype is accepted.
3. **Require evidence before adding Rust.** Identify a pure function or
   self-contained new component; measure the optimized C++ baseline; and prove
   that the component can exchange bounded plain values without transferring
   Qt/KDE object ownership. Compare correctness, runtime, memory, build,
   packaging, and maintenance costs. Do not replace Qt/KDE or MIME/Akonadi
   libraries to obtain language-level memory-safety claims.
4. **Use Go or Zig for tools only when they solve a separate problem.** A
   fixture server, benchmark helper, or standalone developer command can be
   evaluated independently. It should not become a required runtime dependency
   of the mail client without a documented product need.

## Decision gates

Before approving a rewrite or a second UI stack, record the affected workflow,
the measured problem, the current implementation and its tests, the proposed
boundary, and the expected benefit. Prototype against representative data and
the supported Plasma environment. Reject the change if it weakens persistence,
error recovery, accessibility, privacy, KDE integration, or the ability to build
and package the application with the documented toolchain.

This review identifies options, not implementation commitments. Reassess
candidates only when the roadmap has an accepted workflow and measurements show
that the existing C++/Qt approach is a material limitation.
