# -----------------------------------------------------------------------------------------
#   author          : Kutay Coskuner
#   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
#   last update     : 2026-12-15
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
        ${ASSETS}/icons/maximize.svg
        ${ASSETS}/icons/minimize.svg
        ${ASSETS}/icons/pen.svg
        ${ASSETS}/icons/rectangle.svg
        ${ASSETS}/icons/restore.svg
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

# Started through CMake so the app gets the preset's PATH, which holds the Qt DLLs.
add_custom_target(run COMMAND alternum USES_TERMINAL)
