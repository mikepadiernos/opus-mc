# SPDX-FileCopyrightText: none
# SPDX-License-Identifier: BSD-3-Clause
########### install files ###############

file(GLOB app_icons "*-apps-io.github.mikepadiernos.opus-mc*.svg")
file(GLOB icons_svg "*-emblems-gpg-key-trust-level-*.svg")
file(GLOB dark_svg "dark/*.svg")

ecm_install_icons(ICONS ${app_icons} ${icons_svg}
    DESTINATION ${KDE_INSTALL_ICONDIR}
    THEME hicolor
)
ecm_install_icons(ICONS ${dark_svg}
    DESTINATION ${KDE_INSTALL_ICONDIR}
    THEME breeze-dark
)
