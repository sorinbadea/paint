cmake_minimum_required(VERSION 3.16)
project(PaintCanvasTest LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)   # DrawingCanvas uses Q_OBJECT

find_package(Qt6 REQUIRED COMPONENTS Widgets)
find_package(GTest REQUIRED)

set(SRC ${CMAKE_CURRENT_SOURCE_DIR}/..)

add_executable(canvas_test
    test_canvas.cpp
    ${SRC}/canvas/drawing_canvas.cpp
    ${SRC}/canvas/handlers.cpp
    ${SRC}/shapes/shape.cpp
    ${SRC}/shapes/line.cpp
    ${SRC}/shapes/rectangle.cpp
    ${SRC}/shapes/circle.cpp
    ${SRC}/shapes/polygon.cpp
    ${SRC}/shapes/arc.cpp
    ${SRC}/shapes/text.cpp
    ${SRC}/helper/helper.cpp
    ${SRC}/managers/managers.cpp
)

target_include_directories(canvas_test PRIVATE
    ${SRC}/canvas
    ${SRC}/shapes
    ${SRC}/helper
    ${SRC}/managers
)

target_link_libraries(canvas_test PRIVATE Qt6::Widgets GTest::gtest)

target_compile_definitions(canvas_test PRIVATE
    ENABLE_LOGGING=0
    TEST_FILES_DIR="${SRC}/../files"
)

enable_testing()
add_test(NAME canvas_test COMMAND canvas_test)
