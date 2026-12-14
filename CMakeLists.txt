cmake_minimum_required(VERSION 3.25)
project(sludgemu-launcher VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_INSTALL_BINDIR .) # the zip has the exe and the Qt DLLs at its root

find_package(Qt6 6.8 REQUIRED COMPONENTS Core Qml Quick QuickControls2 QuickDialogs2 Test)
qt_standard_project_setup(REQUIRES 6.8)

# Everything but the pages; the tests build it too.
set(BACKEND
    src/config_file.cpp src/config_file.h
    src/json_list_model.cpp src/json_list_model.h
    src/launcher.cpp src/launcher.h
    src/runner.cpp src/runner.h
    src/title_config.cpp src/title_config.h
)

qt_add_executable(sludgemu-launcher WIN32 src/main.cpp ${BACKEND})
set_source_files_properties(qml/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
qt_add_qml_module(sludgemu-launcher
    URI SludgemuLauncher
    QML_FILES
        qml/AddBuildButton.qml
        qml/AddGameButtons.qml
        qml/FocusButton.qml
        qml/FocusDialog.qml
        qml/Hero.qml
        qml/HomePage.qml
        qml/InfoGrid.qml
        qml/Main.qml
        qml/SettingsPage.qml
        qml/SettingsRow.qml
        qml/Theme.qml
)
target_include_directories(sludgemu-launcher PRIVATE src)
target_link_libraries(sludgemu-launcher PRIVATE Qt6::Quick Qt6::QuickControls2 Qt6::QuickDialogs2)

enable_testing()
foreach(test launcher_test runner_test)
    qt_add_executable(${test} tests/${test}.cpp ${BACKEND})
    target_include_directories(${test} PRIVATE src)
    target_link_libraries(${test} PRIVATE Qt6::Qml Qt6::Test)
    add_test(NAME ${test} COMMAND ${test})
endforeach()

install(TARGETS sludgemu-launcher)
install(FILES LICENSE DESTINATION .)
qt_generate_deploy_qml_app_script(TARGET sludgemu-launcher OUTPUT_SCRIPT deploy_script NO_TRANSLATIONS
    DEPLOY_TOOL_OPTIONS --no-compiler-runtime)
install(SCRIPT ${deploy_script})
# The runtime DLLs themselves: windeployqt would add the redistributable's installer.
set(CMAKE_INSTALL_SYSTEM_RUNTIME_DESTINATION .)
include(InstallRequiredSystemLibraries)

set(CPACK_GENERATOR ZIP)
include(CPack)
