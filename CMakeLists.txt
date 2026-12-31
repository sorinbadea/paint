cmake_minimum_required(VERSION 3.16)
project(QtTwoExecutables LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(ENABLE_ASAN "Enable AddressSanitizer" OFF)

# Enable Qt's automatic build tools (required if using Q_OBJECT, UI files, or resources)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# 1. Find the required Qt Widgets module (supports both Qt 5 and Qt 6)
find_package(QT NAMES Qt6 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

# ----------------------------------------------------
# Binary 1: First Executable
# ----------------------------------------------------
add_executable(QtPaint
    src/main.cpp
    src/canvas/drawing_canvas.cpp
    src/canvas/handlers.cpp
    src/menu.cpp
    src/toolbar.cpp
    src/shapes/shape.cpp
    src/shapes/line.cpp
    src/shapes/rectangle.cpp
    src/shapes/circle.cpp
    src/shapes/polygon.cpp
    src/shapes/arc.cpp
    src/shapes/text.cpp
    src/icons/icons.cpp
    src/icons/icons.h
    src/helper/helper.cpp
    src/managers/managers.cpp
)

target_include_directories(QtPaint PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/src/canvas
    ${CMAKE_CURRENT_SOURCE_DIR}/src/icons
    ${CMAKE_CURRENT_SOURCE_DIR}/src/helper
    ${CMAKE_CURRENT_SOURCE_DIR}/src/shapes
    ${CMAKE_CURRENT_SOURCE_DIR}/src/managers
)

target_link_libraries(QtPaint PRIVATE
    Qt${QT_VERSION_MAJOR}::Widgets
)

if(MSVC)
    target_compile_options(QtPaint PRIVATE /W4)
else()
    target_compile_options(QtPaint PRIVATE -Wall -Wextra -Wpedantic)
endif()

option(ENABLE_LOGGING "Enable verbose logging" OFF)
target_compile_definitions(QtPaint PRIVATE ENABLE_LOGGING=$<BOOL:${ENABLE_LOGGING}>)

#if(ENABLE_ASAN AND CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
#    target_compile_options(QtPaint PRIVATE -fsanitize=address -fno-omit-frame-pointer -g)
#    target_link_options(QtPaint PRIVATE -fsanitize=address)
#endif()