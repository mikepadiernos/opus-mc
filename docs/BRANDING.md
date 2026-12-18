# Plasma Opus Mail Client branding

This document records the fork's current product identity. It does not override
assets or identifiers that remain from upstream KMail.

> [!NOTE]
>
> Rebranding is in progress; no fork-specific logo or icon set is documented
> yet.

## Identity

- **Canonical name:** Plasma Opus Mail Client
- **Short name:** `opus-mc`
- **Repository:** `mikepadiernos/opus-mc`
- **Upstream:** KDE KMail
- **Suite:** Plasma Opus, alongside `opus-fm`
- **Product boundary:** Standalone mail/PIM application, not a KMail, Kontact,
  or KOrganizer frontend or plugin

## Assets

No distinct `opus-mc` asset set is currently present. Existing icons and desktop
assets are inherited from upstream KMail and remain subject to their original
licensing and artwork requirements.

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
[#46](https://github.com/mikepadiernos/opus-mc/issues/46).

## Rights

The fork inherits upstream licensing and asset rights. Review the
[`LICENSES/`](../LICENSES/) directory and source SPDX records before
redistributing or modifying artwork.
