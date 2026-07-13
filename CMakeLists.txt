cmake_minimum_required(VERSION 3.15)
project(Calender LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
add_compile_definitions(_HAS_STD_BYTE=0)

add_executable(calender calender.cpp calender.h
    main.cpp
    loginSys.h
    lib/Reminder.h)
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
target_compile_definitions(test_runner PRIVATE 
    WORKSPACE_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
)
