# Installation layout and installers, one file per platform (included from here):
#   linux/install.cmake     /usr/bin/tabliato + .deb (CPack DEB),                 bin/linux/build-deb.sh
#   windows/install.cmake   Program Files\tabliato + Inno Setup .exe (MSYS2),     bin/windows/build-installer.ps1
#
# Configuring only declares the rules: nothing is installed or packaged by a normal build.

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    include(linux/install.cmake)
elseif(WIN32 AND MINGW)
    include(windows/install.cmake)
else()
    return()
endif()

# ── Package metadata (all platforms) ─────────────────────────────────────────────
set(CPACK_PACKAGE_NAME "tabliato")
set(CPACK_PACKAGE_VENDOR "tabliato")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Tablatures de qualité pour accordéon diatonique")
set(CPACK_PACKAGE_DESCRIPTION "Tabliato est un logiciel permettant de créer rapidement
et facilement des tablatures pour accordéon diatonique
de grande qualité graphique. Tabliato gère les formats de
tablature CADB et Corgeron.")
set(CPACK_PACKAGE_HOMEPAGE_URL "https://jean-romain.github.io/tabliato/")
set(CPACK_PACKAGE_CONTACT "Jean-Romain Roussel <jromain.roussel@gmail.com>")
set(CPACK_STRIP_FILES ON)

include(CPack)
