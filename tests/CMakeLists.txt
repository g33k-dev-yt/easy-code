# Easy-Code tests. Every target links the same libraries the app uses, so a
# passing test says something about the shipped code, not a copy of it.

get_filename_component(_qt_bin_dir "${Qt6_DIR}/../../../bin" ABSOLUTE)

set(_easycode_test_env
    "QT_QPA_PLATFORM=offscreen"
    "QT_LOGGING_RULES=*.debug=false"
)
if(WIN32)
    list(APPEND _easycode_test_env "QT_QPA_FONTDIR=C:/Windows/Fonts")
endif()

function(easycode_add_core_test name)
    add_executable(${name} ${name}.cpp)
    target_link_libraries(${name} PRIVATE easycode_core Qt6::Test)
    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES
        ENVIRONMENT "${_easycode_test_env}"
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:${_qt_bin_dir}"
    )
endfunction()

# Shared EasyScript tables (keywords, builtins, buttons) and lint behaviour.
easycode_add_core_test(test_lint)
# Deterministic, idempotent formatter.
easycode_add_core_test(test_format)
# Windowless --version, --help and --lint.
easycode_add_core_test(test_cli)
# Bravo runtime discovery order (pure function, controlled environment).
easycode_add_core_test(test_runtime)

# A tiny stand-in for the Bravo runtime (bravo.exe), used only by test_ui to
# drive Check and Run without opening a game window.
add_executable(fake_bravo fake_bravo.cpp)

# Drives the real MainWindow offscreen: tabs, dirty tracking, saving, live
# lint, Problems navigation, Format, Find/Replace, Check and Run.
add_executable(test_ui test_ui.cpp)
target_link_libraries(test_ui PRIVATE easycode_ui Qt6::Test Qt6::Widgets)
add_dependencies(test_ui fake_bravo)
target_compile_definitions(test_ui PRIVATE FAKE_BRAVO_PATH="$<TARGET_FILE:fake_bravo>")
add_test(NAME test_ui COMMAND test_ui)
set_tests_properties(test_ui PROPERTIES
    ENVIRONMENT "${_easycode_test_env}"
    ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:${_qt_bin_dir}"
)
