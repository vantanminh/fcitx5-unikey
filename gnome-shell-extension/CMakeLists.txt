# Vendored from https://github.com/wengxt/gnome-shell-extension-kimpanel
# at commit b1e7718f445666cbe4e19ead8422f316e8cb3e39.

set(KIMPANEL_UUID "kimpanel@kde.org")
set(KIMPANEL_EXTENSION_DIR
    "${CMAKE_INSTALL_DATADIR}/gnome-shell/extensions/${KIMPANEL_UUID}")

install(FILES
    extension.js
    indicator.js
    lib.js
    menu.js
    metadata.json
    panel.js
    prefs.js
    stylesheet.css
    DESTINATION "${KIMPANEL_EXTENSION_DIR}")

install(FILES org.gnome.shell.extensions.kimpanel.gschema.xml
    DESTINATION "${CMAKE_INSTALL_DATADIR}/glib-2.0/schemas")

install(FILES COPYING
    DESTINATION "${CMAKE_INSTALL_DATADIR}/licenses/fcitx5-unikey"
    RENAME COPYING.kimpanel)

file(GLOB KIMPANEL_PO_FILES "po/*.po")
set(KIMPANEL_MO_FILES)
foreach(KIMPANEL_PO_FILE IN LISTS KIMPANEL_PO_FILES)
    get_filename_component(KIMPANEL_LANG "${KIMPANEL_PO_FILE}" NAME_WE)
    set(KIMPANEL_MO_FILE
        "${CMAKE_CURRENT_BINARY_DIR}/po/${KIMPANEL_LANG}/gnome-shell-extensions-kimpanel.mo")
    add_custom_command(
        OUTPUT "${KIMPANEL_MO_FILE}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory
                "${CMAKE_CURRENT_BINARY_DIR}/po/${KIMPANEL_LANG}"
        COMMAND "${GETTEXT_MSGFMT_EXECUTABLE}" -o "${KIMPANEL_MO_FILE}"
                "${KIMPANEL_PO_FILE}"
        DEPENDS "${KIMPANEL_PO_FILE}"
        VERBATIM)
    list(APPEND KIMPANEL_MO_FILES "${KIMPANEL_MO_FILE}")
    install(FILES "${KIMPANEL_MO_FILE}"
        DESTINATION "${CMAKE_INSTALL_DATADIR}/locale/${KIMPANEL_LANG}/LC_MESSAGES"
        RENAME gnome-shell-extensions-kimpanel.mo)
endforeach()
add_custom_target(kimpanel-translations ALL DEPENDS ${KIMPANEL_MO_FILES})
