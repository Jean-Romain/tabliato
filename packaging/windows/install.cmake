# Windows layout (MSYS2 UCRT64 build): one folder, by default C:\Program Files\tabliato. Windows loads a program's
# DLLs from the program's own folder first, so the bundled libraries are private to Tabliato.
#
#   tabliato.exe, qt.conf
#   Qt6*.dll, poppler, its dependencies and the MinGW runtime (every DLL the executable and the Qt plugins need)
#   plugins\                                     Qt plugins (windeployqt)
#   TiMidity++\                                  MIDI to audio (timidity.exe), not in git: TABLIATO_TIMIDITY_DIR
#
# LilyPond is not bundled: the user installs it (Tabliato finds it in the registry).
# Installer: Inno Setup through CPack's INNOSETUP generator (bin/windows/build-installer.ps1).

set(TABLIATO_ICON "${PROJECT_SOURCE_DIR}/ressources/icons/tabliato.ico")
set(TABLIATO_TIMIDITY_DIR "${PROJECT_SOURCE_DIR}/windows/TiMidity++" CACHE PATH "TiMidity++ for Windows, installed next to tabliato.exe")

# ── Executable: icon and version information ─────────────────────────────────────
set(TABLIATO_VERSION_COMMAS "${PROJECT_VERSION_MAJOR},${PROJECT_VERSION_MINOR},${PROJECT_VERSION_PATCH},0")
configure_file("${CMAKE_CURRENT_LIST_DIR}/tabliato.rc.in" "${CMAKE_CURRENT_BINARY_DIR}/tabliato.rc" @ONLY)
# Compiled in its own target, without the executable's include directories: windres hands them to the
# preprocessor unquoted, so a path with a space breaks the build.
add_library(tabliato_resources OBJECT "${CMAKE_CURRENT_BINARY_DIR}/tabliato.rc")
set_target_properties(tabliato_resources PROPERTIES AUTOMOC OFF AUTOUIC OFF AUTORCC OFF)
target_link_libraries(tabliato PRIVATE tabliato_resources)

install(TARGETS tabliato RUNTIME DESTINATION .)

# ── TiMidity++ ───────────────────────────────────────────────────────────────────
if(EXISTS "${TABLIATO_TIMIDITY_DIR}/timidity.exe")
    install(DIRECTORY "${TABLIATO_TIMIDITY_DIR}/" DESTINATION TiMidity++)
else()
    message(WARNING "TiMidity++ not found in '${TABLIATO_TIMIDITY_DIR}' (set TABLIATO_TIMIDITY_DIR): "
                    "the installer will not render audio.")
endif()

# ── Qt runtime (windeployqt: Qt DLLs, plugins in plugins\, qt.conf) ──────────────
qt_generate_deploy_script(
    TARGET tabliato
    OUTPUT_SCRIPT deploy_script
    CONTENT "
set(QT_DEPLOY_BIN_DIR \".\")
set(QT_DEPLOY_LIB_DIR \".\")
set(QT_DEPLOY_PLUGINS_DIR \"plugins\")
qt_deploy_runtime_dependencies(
    EXECUTABLE \"$<TARGET_FILE_NAME:tabliato>\"
    GENERATE_QT_CONF
    NO_TRANSLATIONS
)
")
install(SCRIPT "${deploy_script}")

# ── Every other DLL (poppler, freetype, ICU, FFmpeg, MinGW runtime...) ──────────
# windeployqt only knows Qt's own DLLs. The rest is taken from the MSYS2 prefix, for the executable and for every
# plugin windeployqt installed; DLLs of Windows itself are left out.
get_filename_component(msys_bin "${CMAKE_CXX_COMPILER}" DIRECTORY)
install(CODE "
    set(app \"\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}\")
    file(GLOB_RECURSE plugins \"\${app}/plugins/*.dll\")
    file(GET_RUNTIME_DEPENDENCIES
        EXECUTABLES \"\${app}/tabliato.exe\"
        LIBRARIES \${plugins}
        DIRECTORIES \"${msys_bin}\"
        RESOLVED_DEPENDENCIES_VAR deps
        UNRESOLVED_DEPENDENCIES_VAR unresolved
        CONFLICTING_DEPENDENCIES_PREFIX conflicting
        PRE_EXCLUDE_REGEXES \"^api-ms-\" \"^ext-ms-\"
        POST_EXCLUDE_REGEXES \"[Ww][Ii][Nn][Dd][Oo][Ww][Ss].[Ss][Yy][Ss]\")  # C:/Windows/System32, SysWOW64
    foreach(dll IN LISTS deps)
        get_filename_component(name \"\${dll}\" NAME)
        if(NOT EXISTS \"\${app}/\${name}\")
            file(INSTALL \"\${dll}\" DESTINATION \"\${app}\")
        endif()
    endforeach()
    # The same DLL found in two places (windeployqt already put the Qt DLLs next to tabliato.exe, the MSYS2 prefix has
    # them too): not an error. Whatever is still missing from the package is taken from the MSYS2 prefix.
    foreach(name IN LISTS conflicting_FILENAMES)
        if(NOT EXISTS \"\${app}/\${name}\" AND EXISTS \"${msys_bin}/\${name}\")
            file(INSTALL \"${msys_bin}/\${name}\" DESTINATION \"\${app}\")
        endif()
    endforeach()
    if(unresolved)
        message(WARNING \"Unresolved DLLs (expected only for DLLs of Windows): \${unresolved}\")
    endif()
")

# ── Inno Setup installer ─────────────────────────────────────────────────────────
set(CPACK_GENERATOR "INNOSETUP")
set(CPACK_PACKAGE_FILE_NAME "tabliato-${PROJECT_VERSION}")            # tabliato-<version>.exe, as before
set(CPACK_PACKAGE_INSTALL_DIRECTORY "tabliato")                      # {autopf}\tabliato
set(CPACK_PACKAGE_EXECUTABLES "tabliato" "tabliato")                 # Start menu shortcut
set(CPACK_CREATE_DESKTOP_LINKS "tabliato")                           # optional desktop shortcut (wizard task)
set(CPACK_INNOSETUP_RUN_EXECUTABLES "tabliato")                      # "Launch tabliato" on the last page
set(CPACK_INNOSETUP_ARCHITECTURE "x64")
set(CPACK_INNOSETUP_ICON_FILE "${TABLIATO_ICON}")
set(CPACK_INNOSETUP_USE_MODERN_WIZARD ON)
set(CPACK_INNOSETUP_LANGUAGES "french")
set(CPACK_INNOSETUP_IGNORE_LICENSE_PAGE ON)
set(CPACK_INNOSETUP_IGNORE_README_PAGE ON)
# The AppId of the previous installers (windows/tabliato.iss): a new version upgrades the installed one. Never change it.
set(CPACK_INNOSETUP_SETUP_AppId "{{0596D71A-B366-4CB8-AC64-CDD4D279C428}")
set(CPACK_INNOSETUP_SETUP_AppName "tabliato")
set(CPACK_INNOSETUP_SETUP_UninstallDisplayName "tabliato")
set(CPACK_INNOSETUP_PROGRAM_MENU_FOLDER ".")                         # shortcut directly in the Start menu
set(CPACK_INNOSETUP_SETUP_AppPublisherURL "https://jean-romain.github.io/tabliato/")
set(CPACK_INNOSETUP_SETUP_UninstallDisplayIcon "{app}\\\\tabliato.exe")  # escaped twice: CPack re-reads it
