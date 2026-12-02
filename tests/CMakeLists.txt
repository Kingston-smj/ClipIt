find_package(Qt6 REQUIRED COMPONENTS Core Gui Test)

add_executable(test_history
    test_history.cpp
    ../src/core/clipboard_item.cpp
    ../src/core/clipboard_history.cpp
)

target_include_directories(test_history PRIVATE ../src)
target_link_libraries(test_history PRIVATE Qt6::Core Qt6::Gui Qt6::Test)

add_test(NAME test_history COMMAND test_history)

add_executable(test_shell_probe test_shell_probe.cpp)
target_include_directories(test_shell_probe PRIVATE ../src)
target_link_libraries(test_shell_probe PRIVATE Qt6::Core Qt6::Test)
add_test(NAME test_shell_probe COMMAND test_shell_probe)

add_executable(test_picker_categories
    test_picker_categories.cpp
    ../src/ui/picker_panel.cpp
    ../src/ui/emoji_panel.cpp
    ../src/ui/kaomoji_panel.cpp
    ../src/ui/symbol_panel.cpp
    ../src/app/logging.cpp
)
target_include_directories(test_picker_categories PRIVATE ../src)
target_link_libraries(test_picker_categories PRIVATE Qt6::Core Qt6::Gui Qt6::Widgets Qt6::Test)
add_test(NAME test_picker_categories COMMAND test_picker_categories)

if(APPLE)
    add_executable(macos_clipboard_helper macos_clipboard_helper.mm)
    target_link_libraries(macos_clipboard_helper PRIVATE Qt6::Core Qt6::Gui "-framework AppKit")
    target_compile_options(macos_clipboard_helper PRIVATE -fobjc-arc)

    add_executable(test_macos_bridge test_macos_bridge.cpp
        ../src/platform/macos_bridge.mm ../src/platform/macos_bridge.h
        ../src/platform/desktop_bridge.h ../src/app/logging.cpp)
    target_include_directories(test_macos_bridge PRIVATE ../src)
    target_compile_options(test_macos_bridge PRIVATE "$<$<COMPILE_LANGUAGE:OBJCXX>:-fobjc-arc>")
    target_link_libraries(test_macos_bridge PRIVATE Qt6::Core Qt6::Gui Qt6::Test
        "-framework AppKit" "-framework ApplicationServices" "-framework Carbon")
    add_dependencies(test_macos_bridge macos_clipboard_helper)
    add_test(NAME test_macos_bridge COMMAND test_macos_bridge)
    set_tests_properties(test_macos_bridge PROPERTIES RUN_SERIAL TRUE TIMEOUT 45)
endif()
