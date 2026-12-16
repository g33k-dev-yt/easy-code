# Developer tools. Not shipped with the app; built only with -DEASYCODE_BUILD_TOOLS=ON.

# Renders the real window offscreen to PNG files, so the UI can be reviewed
# without a display and without a screenshot tool. Usage:
#   easycode_screenshot <output-folder>
add_executable(easycode_screenshot screenshot.cpp)
target_link_libraries(easycode_screenshot PRIVATE easycode_ui Qt6::Widgets)
