# -----------------------------------------------------------------------------------------
#   author          : Kutay Coskuner
#   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
#   last update     : 2026-12-14
#   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
#                     Check outputs before relying on them.
# -----------------------------------------------------------------------------------------
# src/CMakeLists.txt -- the UI-free core library and the alternum application.

# Separate from the app so the tests can link it without any window code.
add_library(alternum_core STATIC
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
    ui/main_window.h)
target_compile_definitions(alternum PRIVATE ALTERNUM_VERSION="${PROJECT_VERSION}")
target_link_libraries(alternum PRIVATE alternum_core Qt6::Widgets alternum_warnings)
set_target_properties(alternum PROPERTIES
    WIN32_EXECUTABLE ON
    MACOSX_BUNDLE ON)

# Started through CMake so the app gets the preset's PATH, which holds the Qt DLLs.
add_custom_target(run COMMAND alternum USES_TERMINAL)
