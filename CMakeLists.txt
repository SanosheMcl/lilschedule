cmake_minimum_required(VERSION 3.16)
project(TimeManager LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(TimeManager WIN32
    src/main.cpp
    src/TaskManager.cpp
    src/Notification.cpp
    src/AddTaskDialog.cpp
)

target_include_directories(TimeManager PRIVATE src)

target_compile_definitions(TimeManager PRIVATE
    UNICODE
    _UNICODE
    WIN32_LEAN_AND_MEAN
    NOMINMAX
)

# MSVC: treat source files as UTF-8 so Russian literals compile correctly.
if(MSVC)
    target_compile_options(TimeManager PRIVATE /utf-8 /W3)
endif()

target_link_libraries(TimeManager PRIVATE
    comctl32
    shell32
    winmm
    user32
    gdi32
)
