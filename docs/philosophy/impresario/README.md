# Plasma Impresario design references

These files are reference material imported from
[plasma-impresario](https://github.com/mikepadiernos/plasma-impresario). They
describe that project's scope, inspirations, interface design, and compatibility
baseline. They are not opus-mc's design. The proposed opus-mc design is in
[Mail workspace design](../design.md), and the opus-mc product scope is in
[Product scope](../scope.md).

## Provenance

- Source: `docs/philosophy/` in plasma-impresario
- Pinned commit: `7c69d639` (plasma-impresario `main` at import time)
- Copied: 2026-12-19
- Links to plasma-impresario files point at the pinned commit, not a moving
  branch. Relative links between these four files are unchanged.
- Wording is unchanged. Links to plasma-impresario files were rewritten to the
  pinned commit, and Prettier reflowed lines and reformatted tables,
  blockquotes, and rules.

## Files

| File                                 | Contents                                                                                                                                                                                          |
| ------------------------------------ | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| [scope.md](scope.md)                 | Impresario's objective, current baseline, target experience, scope boundaries, product principles, reference model, and configuration model.                                                      |
| [inspirations.md](inspirations.md)   | Applications and patterns Impresario studied, including Trojitá, Plasma Opus, Kontact, Aqua Mail, Vivaldi Mail, Thunderbird, eM Client, The Bat!, ePim, and E-Mail, and how they map to features. |
| [designs.md](designs.md)             | Interface design. "Current interface" describes Impresario's implemented Qt UI. "Proposed Plasma Impresario shell" and later sections describe proposed designs.                                  |
| [compatibility.md](compatibility.md) | CMake and dependency baseline, observed environments, known limitations, and the commands used to reproduce the component checks.                                                                 |

## Caveats

- Statements about implementation status, the status badges such as `Exists` and
  `Planned`, and the "Current interface" section describe plasma-impresario.
  They have not been checked against opus-mc and do not describe opus-mc.
- Impresario's status labels and feature names are its own. Use them as
  reference points, not as opus-mc commitments.
- `inspirations.md` has a stray `.07` after the M13 link in the eM Client row.
  It is in the source file too, so it was kept as written.
- Lint rules for these files come from the root `.markdownlint-cli2.jsonc`,
  which matches Impresario's relaxed profile for tables, code blocks, headings,
  and the HTML allowlist.
