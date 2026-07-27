cmake_minimum_required(VERSION 3.16)
project(Calender LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)

add_executable(calender calender.cpp calender.h
    main.cpp
    loginSys.h
    lib/Reminder.h)
target_compile_definitions(calender PRIVATE _HAS_STD_BYTE=0)

# Keep the GUI buildable with the Qt 6.2 LTS kits used by other group members.
# qt_standard_project_setup() is intentionally not used because it was added
# in Qt 6.3.
find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets)

qt_add_executable(calender_gui WIN32
    gui/main.cpp
    gui/MainWindow.cpp
    gui/MainWindow.h
)
target_link_libraries(calender_gui PRIVATE Qt6::Widgets)
add_dependencies(calender_gui calender)

# target_compile_definitions(main PRIVATE 
#     WORKSPACE_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
# )
add_executable(test_runner 
    test/saveLoadTest.cpp
    calender.cpp
    calender.h
    test/addDelTest.cpp
    test/getTest.cpp
)
target_compile_definitions(test_runner PRIVATE _HAS_STD_BYTE=0)
target_compile_definitions(test_runner PRIVATE 
    WORKSPACE_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
)
