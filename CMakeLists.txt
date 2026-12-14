cmake_minimum_required(VERSION 3.25)
project(sludgemu-launcher VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_INSTALL_BINDIR .) # the zip has the exe and the Qt DLLs at its root

find_package(Qt6 6.8 REQUIRED COMPONENTS Core Quick QuickControls2 Test)
qt_standard_project_setup(REQUIRES 6.8)

qt_add_executable(sludgemu-launcher WIN32 src/main.cpp src/runner.cpp src/runner.h)
qt_add_qml_module(sludgemu-launcher URI SludgemuLauncher QML_FILES qml/Main.qml)
target_link_libraries(sludgemu-launcher PRIVATE Qt6::Quick Qt6::QuickControls2)

enable_testing()
qt_add_executable(runner_test tests/runner_test.cpp src/runner.cpp src/runner.h)
target_include_directories(runner_test PRIVATE src)
target_link_libraries(runner_test PRIVATE Qt6::Core Qt6::Test)
add_test(NAME runner_test COMMAND runner_test)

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
