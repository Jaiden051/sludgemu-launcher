cmake_minimum_required(VERSION 3.25)
project(sludgemu-launcher VERSION 0.2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_INSTALL_BINDIR .) # the zip has the exe and the Qt DLLs at its root

find_package(Qt6 6.8 REQUIRED COMPONENTS Core Qml Quick QuickControls2 QuickDialogs2 Test)
qt_standard_project_setup(REQUIRES 6.8)

# The launcher without its main(), so that the tests can use it too.
set_source_files_properties(qml/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
qt_add_library(launcher_ui STATIC)
qt_add_qml_module(launcher_ui
    URI SludgemuLauncher
    OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/SludgemuLauncher
    SOURCES
        src/config_file.cpp src/config_file.h
        src/json_list_model.cpp src/json_list_model.h
        src/launch_plan.cpp src/launch_plan.h
        src/launcher.cpp src/launcher.h
        src/log_model.cpp src/log_model.h
        src/runner.cpp src/runner.h
        src/title_config.cpp src/title_config.h
        src/title_data.cpp src/title_data.h
    QML_FILES
        qml/AddBuildButton.qml
        qml/AddGameButtons.qml
        qml/Check.qml
        qml/FocusButton.qml
        qml/FocusDialog.qml
        qml/Hero.qml
        qml/HomePage.qml
        qml/InfoGrid.qml
        qml/LogsPage.qml
        qml/Main.qml
        qml/PageScroll.qml
        qml/ProfileEditor.qml
        qml/SettingsPage.qml
        qml/SettingsRow.qml
        qml/SetupStep.qml
        qml/Theme.qml
)
target_include_directories(launcher_ui PUBLIC src)
target_link_libraries(launcher_ui PUBLIC Qt6::Quick Qt6::QuickControls2 Qt6::QuickDialogs2)

qt_add_executable(sludgemu-launcher WIN32 src/main.cpp icon/sludgemu-launcher.rc)
target_link_libraries(sludgemu-launcher PRIVATE launcher_ui launcher_uiplugin)

enable_testing()
foreach(test launch_plan_test launcher_test log_model_test runner_test title_data_test ui_test)
    qt_add_executable(${test} tests/${test}.cpp)
    target_link_libraries(${test} PRIVATE launcher_ui launcher_uiplugin Qt6::Test)
    add_test(NAME ${test} COMMAND ${test})
endforeach()
# The offscreen platform has no fonts of its own, and would lay text out too wide.
set_tests_properties(ui_test PROPERTIES ENVIRONMENT
    "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;QT_QPA_FONTDIR=$ENV{SystemRoot}/Fonts")

install(TARGETS sludgemu-launcher)
install(FILES LICENSE DESTINATION .)
qt_generate_deploy_qml_app_script(TARGET sludgemu-launcher OUTPUT_SCRIPT deploy_script NO_TRANSLATIONS
    DEPLOY_TOOL_OPTIONS --no-compiler-runtime
        # Qt Quick draws with D3D11, whose compiler is a part of Windows.
        --no-opengl-sw --no-system-d3d-compiler --no-system-dxc-compiler
        --skip-plugin-types generic,networkinformation,qmltooling,tls)
install(SCRIPT ${deploy_script})
# Qt deploys every style of its controls, while main() only ever sets Basic.
install(CODE [[
    set(root "$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}")
    foreach(style FluentWinUI3 Fusion Imagine Material Universal Windows)
        file(GLOB dlls "${root}/Qt6QuickControls2${style}*.dll")
        file(REMOVE_RECURSE "${root}/qml/QtQuick/Controls/${style}" ${dlls})
    endforeach()
    file(REMOVE_RECURSE "${root}/qml/QtQuick/NativeStyle") # what the Windows style draws with
]])
# The runtime DLLs themselves: windeployqt would add the redistributable's installer.
set(CMAKE_INSTALL_SYSTEM_RUNTIME_DESTINATION .)
include(InstallRequiredSystemLibraries)

set(CPACK_GENERATOR ZIP)
include(CPack)
