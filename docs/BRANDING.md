# Plasma Opus Mail Client branding

This document records the fork's current product identity. It does not override
assets or identifiers that remain from upstream KMail.

> [!NOTE]
>
> Rebranding is in progress. The application icon and logos are fork-specific;
> other inherited KMail icons remain in use.

## Identity

- **Canonical name:** Plasma Opus Mail Client
- **Short name:** `opus-mc`
- **Repository:** `mikepadiernos/opus-mc`
- **Upstream:** KDE KMail
- **Suite:** Plasma Opus, alongside `opus-fm`
- **Product boundary:** Standalone mail/PIM application, not a KMail, Kontact,
  or KOrganizer frontend or plugin
- **Icon name:** `io.github.mikepadiernos.opus-mc`,
  `io.github.mikepadiernos.opus-mc-symbolic`

## Mark

The mark is a flat envelope glyph: a closed flap separated from the pocket by a
thin V-shaped gap, with the Plasma Opus ring and centre dot cut out of the
pocket. It mirrors the `opus-fm` symbolic folder glyph, which uses the same
ring.

The application icon is always Breeze blue (`#3daee9`), whatever the desktop
accent, and the cut-out ring shows the background through it. The icon name
matches the desktop ID, so the Breeze `kmail` icon cannot shadow it.

## Assets

- **Application icon:** `src/icons/sc-apps-io.github.mikepadiernos.opus-mc.svg`,
  installed to `hicolor/scalable/apps`. Used at 48 px and larger and compiled in
  as the fallback window icon.
- **Small application icons:**
  `src/icons/{16,22,32}-apps-io.github.mikepadiernos.opus-mc.svg`, installed to
  `hicolor/{16x16,22x22,32x32}/apps`. Pixel-aligned artwork for small sizes.
- **Symbolic icon:**
  `src/icons/sc-apps-io.github.mikepadiernos.opus-mc-symbolic.svg`, installed to
  `hicolor/scalable/apps`. Monochrome; follows the text colour.

`src/icons/CMakeLists.txt` installs the icons into the private payload's
`hicolor` theme, which the running client searches. `install.sh` also copies
them to `<prefix>/share/icons/hicolor`, where the launcher, taskbar, and
application menu resolve the desktop entry's icon, and records them in the
install manifest so `--uninstall` removes them. The scalable icon is compiled
into the client (`src/applicationicon.qrc`) as the window icon when no icon
theme provides it. Windows builds no longer embed an executable icon; macOS
builds convert the scalable icon when `ksvg2icns` is available.

Each variant has the same height as the matching `opus-fm` icon (12 px at 16 px,
16 px at 22 px, 24 px at 32 px, and 192 px at 256 px), so the suite lines up
side by side. The 22 and 32 px icons are drawn on their own pixel grids rather
than scaled from 16 px. The symbolic icon is the same glyph using
`ColorScheme-Text`, so it follows light and dark palettes.

Other icons, including agent, tray, and splash-page icons, are inherited from
upstream KMail and remain subject to their original licensing and artwork
requirements.

## Logo

- **Light backgrounds:**
  [`assets/plasma-opus-logo.svg`](assets/plasma-opus-logo.svg)
- **Dark backgrounds:**
  [`assets/plasma-opus-logo-dark.svg`](assets/plasma-opus-logo-dark.svg)

The logos follow the `opus-fm` logo layout and proportions (768 x 160): the mark
in `#3daee9` on the left, "Plasma Opus" on the first line and "Mail Client"
below it. "Plasma" and "Mail Client" use the text colour (`#232629` on light
backgrounds, `#fcfcfc` on dark ones); "Opus" uses `#3daee9`. Both lines are
outlined, so the logos render without installed fonts. They are documentation
and release assets and are not installed.

The README shows the variant that matches the reader's GitHub theme with
Markdown image fragments (paths relative to the repository root):

```markdown
![Plasma Opus Mail Client](docs/assets/plasma-opus-logo.svg#gh-light-mode-only)
![Plasma Opus Mail Client](docs/assets/plasma-opus-logo-dark.svg#gh-dark-mode-only)
```

> [!IMPORTANT]
>
> Keep clear space of at least the envelope flap's height around the logo, and
> do not recolour, stretch, or re-typeset the wordmark.

The standalone inherited logo is stored at [`assets/logo.png`](assets/logo.png).
It is the upstream KMail icon, kept as a documentation asset; it does not
represent Opus MC.

## Usage

Use the canonical name for project documentation and the short name for
repository, package, or technical identifiers only when a compatibility
requirement does not keep an upstream identifier.

Name any presentation, layout, preset, or option that looks like KMail's
inherited interface **Classic** in the interface, never "KMail". Classic choices
stay available and reversible; Opus MC presentations that are not KMail-like get
their own names. Name KMail only where documentation explains where something
came from. See [Classic naming](philosophy/design.md#classic-naming).

Inherited application identifiers are migration work, not the desired public
identity. Opus MC must own its executable, desktop and service namespaces,
package, settings, and profile while retaining upstream authorship and license
records. The current private-payload launcher is transitional; native identity
and lifecycle work is tracked in
[#47](https://github.com/mikepadiernos/opus-mc/issues/47).

## Rights

The application icons and logos are original work licensed under
GPL-2.0-or-later and carry SPDX headers. The wordmark was set in
[Noto Sans](https://fonts.google.com/noto/specimen/Noto+Sans) (Regular, Bold,
and Light) and converted to outlines. Noto Sans is licensed under the SIL Open
Font License 1.1, which permits using the font to create artwork such as logos;
the outlined shapes contain no font software. The fork otherwise inherits
upstream licensing and asset rights. Review the [`LICENSES/`](../LICENSES/)
directory and source SPDX records before redistributing or modifying artwork.
