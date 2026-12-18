# -----------------------------------------------------------------------------------------
#   author          : Kutay Coskuner
#   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
#   last update     : 2026-12-18
#   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
#                     Check outputs before relying on them.
# -----------------------------------------------------------------------------------------
# tests/CMakeLists.txt -- unit tests, run by ctest.

find_package(Qt6 6.5 REQUIRED COMPONENTS Test)

qt_add_executable(test_image_loader test_image_loader.cpp)
target_link_libraries(test_image_loader PRIVATE alternum_core Qt6::Test alternum_warnings)
target_compile_definitions(test_image_loader PRIVATE
    TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data")
add_test(NAME image_loader COMMAND test_image_loader)

qt_add_executable(test_folder_images test_folder_images.cpp)
target_link_libraries(test_folder_images PRIVATE alternum_core Qt6::Test alternum_warnings)
add_test(NAME folder_images COMMAND test_folder_images)

qt_add_executable(test_release_info test_release_info.cpp)
target_link_libraries(test_release_info PRIVATE alternum_core Qt6::Test alternum_warnings)
add_test(NAME release_info COMMAND test_release_info)

qt_add_executable(test_name_search test_name_search.cpp)
target_link_libraries(test_name_search PRIVATE alternum_core Qt6::Test alternum_warnings)
add_test(NAME name_search COMMAND test_name_search)

qt_add_executable(test_file_rename test_file_rename.cpp)
target_link_libraries(test_file_rename PRIVATE alternum_core Qt6::Test alternum_warnings)
add_test(NAME file_rename COMMAND test_file_rename)

qt_add_executable(test_image_edit test_image_edit.cpp)
target_link_libraries(test_image_edit PRIVATE alternum_core Qt6::Test alternum_warnings)
add_test(NAME image_edit COMMAND test_image_edit)
if(UNIX AND NOT APPLE)
    # Text needs a QGuiApplication; offscreen lets it start without a display (CI).
    set_tests_properties(image_edit PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()
