# -----------------------------------------------------------------------------------------
#   author          : Kutay Coskuner
#   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
#   last update     : 2026-12-18
#   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
#                     Check outputs before relying on them.
# -----------------------------------------------------------------------------------------
# src/CMakeLists.txt -- the UI-free core library and the alternum application.

# Separate from the app so the tests can link it without any window code.
add_library(alternum_core STATIC
    core/folder_images.cpp
    core/folder_images.h
    core/release_info.cpp
    core/release_info.h
    core/name_search.cpp
    core/name_search.h
    core/file_rename.cpp
    core/file_rename.h
    core/image_edit.cpp
    core/image_edit.h
    core/image_loader.cpp
    core/image_loader.h)
target_include_directories(alternum_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(alternum_core
    PUBLIC Qt6::Gui
    PRIVATE alternum_warnings)

qt_add_executable(alternum
    main.cpp
    ui/image_view.cpp
    ui/image_view.h
    ui/keyboard_layout.cpp
    ui/keyboard_layout.h
    ui/main_window.cpp
    ui/main_window.h
    ui/about_dialog.cpp
    ui/about_dialog.h
    ui/theme.cpp
    ui/theme.h
    ui/title_bar.cpp
    ui/title_bar.h
    ui/update_checker.cpp
    ui/update_checker.h
    ui/search_popup.cpp
    ui/search_popup.h
    ui/edit_toolbar.cpp
    ui/edit_toolbar.h
    ui/empty_hint.cpp
    ui/empty_hint.h
    ui/shortcut_list.cpp
    ui/shortcut_list.h
    ui/shortcut_overlay.cpp
    ui/shortcut_overlay.h)
# Icons and stylesheet compiled into the exe; BASE turns resources/icons/app.png into
# ":/icons/app.png". The app*.png files come from scripts/make_icons.py.
set(ASSETS ${PROJECT_SOURCE_DIR}/resources)
qt_add_resources(alternum "assets"
    PREFIX "/"
    BASE ${ASSETS}
    FILES
        ${ASSETS}/icons/app.png
        ${ASSETS}/icons/app-small.png
        ${ASSETS}/icons/app-light.png
        ${ASSETS}/icons/check.svg
        ${ASSETS}/icons/chevron-left.svg
        ${ASSETS}/icons/chevron-right.svg
        ${ASSETS}/icons/close.svg
        ${ASSETS}/icons/crop.svg
        ${ASSETS}/icons/line.svg
        ${ASSETS}/icons/maximize.svg
        ${ASSETS}/icons/minimize.svg
        ${ASSETS}/icons/pen.svg
        ${ASSETS}/icons/rectangle.svg
        ${ASSETS}/icons/restore.svg
        ${ASSETS}/icons/text.svg
        ${ASSETS}/icons/thicker.svg
        ${ASSETS}/icons/thinner.svg
        ${ASSETS}/icons/undo.svg
        ${ASSETS}/styles/dark.qss)
if(WIN32)
    # The .exe icon and version block; the template gets the version from project().
    configure_file(alternum.rc.in ${CMAKE_CURRENT_BINARY_DIR}/alternum.rc @ONLY)
    target_sources(alternum PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/alternum.rc)
endif()
target_compile_definitions(alternum PRIVATE
    ALTERNUM_VERSION="${PROJECT_VERSION}"
    ALTERNUM_UPDATED="${ALTERNUM_UPDATED}"
    ALTERNUM_REPOSITORY="${ALTERNUM_REPOSITORY}")
target_link_libraries(alternum PRIVATE alternum_core Qt6::Widgets Qt6::Network alternum_warnings)
set_target_properties(alternum PROPERTIES
    WIN32_EXECUTABLE ON
    MACOSX_BUNDLE ON)

if(APPLE)
    # The bundle icon, made from app.png at build time with the Mac's own sips and iconutil,
    # so no .icns is kept in the repository. app.png is 256 px, hence no 256@2x / 512.
    set(ICONSET ${CMAKE_CURRENT_BINARY_DIR}/alternum.iconset)
    set(ICNS ${CMAKE_CURRENT_BINARY_DIR}/alternum.icns)
    set(ICON_COMMANDS)
    foreach(size 16 32 128 256)
        list(APPEND ICON_COMMANDS COMMAND sips -z ${size} ${size} ${ASSETS}/icons/app.png
             --out ${ICONSET}/icon_${size}x${size}.png)
    endforeach()
    foreach(size 16 32 128)
        math(EXPR double "${size} * 2")
        list(APPEND ICON_COMMANDS COMMAND sips -z ${double} ${double} ${ASSETS}/icons/app.png
             --out ${ICONSET}/icon_${size}x${size}@2x.png)
    endforeach()
    add_custom_command(OUTPUT ${ICNS}
        COMMAND ${CMAKE_COMMAND} -E make_directory ${ICONSET}
        ${ICON_COMMANDS}
        COMMAND iconutil -c icns ${ICONSET} -o ${ICNS}
        DEPENDS ${ASSETS}/icons/app.png
        VERBATIM)
    target_sources(alternum PRIVATE ${ICNS})
    set_source_files_properties(${ICNS} PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
    # Info.plist from packaging/macos/Info.plist.in; it reads these properties.
    set_target_properties(alternum PROPERTIES
        MACOSX_BUNDLE_INFO_PLIST ${PROJECT_SOURCE_DIR}/packaging/macos/Info.plist.in
        MACOSX_BUNDLE_ICON_FILE alternum.icns
        MACOSX_BUNDLE_BUNDLE_NAME Alternum
        MACOSX_BUNDLE_GUI_IDENTIFIER io.github.kutaycoskuner.alternum
        MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION}
        MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
        MACOSX_BUNDLE_COPYRIGHT "Kutay Coskuner")
endif()

# Started through CMake so the app gets the preset's PATH, which holds the Qt DLLs.
add_custom_target(run COMMAND alternum USES_TERMINAL)
