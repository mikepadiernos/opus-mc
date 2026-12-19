# Plasma Opus Mail Client branding

This document records the fork's current product identity. It does not override
assets or identifiers that remain from upstream KMail.

> [!NOTE]
>
> Rebranding is in progress. The application icon is fork-specific; no fork logo
> or wordmark exists yet, and other inherited KMail icons remain in use.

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

The mark is an open envelope carrying the Plasma Opus golden spiral of nested
circles, the same spiral that `opus-fm` places on its folder. The envelope back,
letter, and front pocket follow the layers of the `opus-fm` folder: a darkened
back, a white sheet, and a front panel with a soft highlight along its edge.

The envelope is always Breeze blue (`#3daee9`), whatever the desktop accent; the
letter and spiral are white. The icon name matches the desktop ID, so the Breeze
`kmail` icon cannot shadow it.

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
side by side. The small sizes simplify the spiral to rings that stay legible on
the pixel grid. The symbolic icon mirrors the `opus-fm` symbolic folder: a solid
closed envelope whose flap is separated from the pocket by a gap, with the ring
cut out of the pocket. It uses `ColorScheme-Text`, so it follows light and dark
palettes.

Other icons, including agent, tray, and splash-page icons, are inherited from
upstream KMail and remain subject to their original licensing and artwork
requirements.

The standalone inherited logo is stored at [`assets/logo.png`](assets/logo.png).
This documentation asset is not a replacement for the application's installed
icons, which remain in their existing source locations.

## Usage

Use the canonical name for project documentation and the short name for
repository, package, or technical identifiers only when a compatibility
requirement does not keep an upstream identifier.

Inherited application identifiers are migration work, not the desired public
identity. Opus MC must own its executable, desktop and service namespaces,
package, settings, and profile while retaining upstream authorship and license
records. The current private-payload launcher is transitional; native identity
and lifecycle work is tracked in
[#47](https://github.com/mikepadiernos/opus-mc/issues/47).

## Rights

The application icons are original work licensed under GPL-2.0-or-later and
carry SPDX headers. The fork otherwise inherits upstream licensing and asset
rights. Review the [`LICENSES/`](../LICENSES/) directory and source SPDX records
before redistributing or modifying artwork.
