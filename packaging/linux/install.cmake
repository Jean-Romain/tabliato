# Linux layout: a regular distribution package, linked to the distribution's Qt 6 (6.2 or newer).
#
#   /usr/bin/tabliato
#   /usr/share/applications/tabliato.desktop
#   /usr/share/icons/hicolor/scalable/apps/tabliato.svg
#   /usr/share/mime/packages/tabliato.xml          (.dtb files)
#   /usr/share/doc/tabliato/copyright
#
# Poppler is linked statically when built by bin/linux/build-poppler.sh (Ubuntu 22.04 has no poppler-qt6):
# the package then ships no library at all. Installer: CPack DEB (bin/linux/build-deb.sh).

include(GNUInstallDirs)

install(TARGETS tabliato RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES "${CMAKE_CURRENT_LIST_DIR}/tabliato.desktop" DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES "${PROJECT_SOURCE_DIR}/ressources/icons/tabliato.svg" DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
install(FILES "${CMAKE_CURRENT_LIST_DIR}/tabliato.xml" DESTINATION ${CMAKE_INSTALL_DATADIR}/mime/packages)
install(FILES "${CMAKE_CURRENT_LIST_DIR}/copyright" DESTINATION ${CMAKE_INSTALL_DOCDIR})

# ── .deb ─────────────────────────────────────────────────────────────────────────
set(CPACK_GENERATOR "DEB")
set(CPACK_PACKAGING_INSTALL_PREFIX "/usr")
set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)                 # tabliato_<version>_amd64.deb
set(CPACK_DEBIAN_PACKAGE_SECTION "sound")
set(CPACK_DEBIAN_PACKAGE_PRIORITY "optional")
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)                  # libqt6*, libpoppler deps... from the binary (dpkg-shlibdeps)
# What the binary does not link but needs at run time:
#   lilypond, timidity, freepats        engraving and audio rendering (external programs)
#   qt6-qpa-plugins                     the X11/Wayland platform plugins
#   libqt6svg6                          the SVG icon engine (every icon of the interface is an SVG)
#   gstreamer1.0-plugins-base/good      Qt Multimedia's backend: ogg/vorbis decoding and the audio sinks
set(CPACK_DEBIAN_PACKAGE_DEPENDS
    "lilypond, timidity, timidity-interfaces-extra, freepats, qt6-qpa-plugins, libqt6svg6, gstreamer1.0-plugins-base, gstreamer1.0-plugins-good")
set(CPACK_DEBIAN_PACKAGE_RECOMMENDS "qt6-gtk-platformtheme")
