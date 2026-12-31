#include <gtest/gtest.h>
#include <QApplication>

#include "drawing_canvas.h"

/*
    simulate a mouse event
*/
void sendMouse(QWidget &widget, QEvent::Type type, const QPointF &pos,
               Qt::MouseButton button, Qt::MouseButtons buttons) {
    QMouseEvent event(type, pos, widget.mapToGlobal(pos),
                      button, buttons, Qt::NoModifier);
    QApplication::sendEvent(&widget, &event);
}

TEST(DrawingCanvas, LoadFileTests) {
    DrawingCanvas canvas(nullptr);
    ASSERT_TRUE(canvas.loadFromFile(TEST_FILES_DIR "/desen7.vec"));
    // expect two shapes
    EXPECT_EQ(canvas.getContext().nb_of_shapes, 2u);
    // Negative test
    ASSERT_FALSE(canvas.loadFromFile(TEST_FILES_DIR "/desen4.vec"));
}

TEST(DrawingCanvasMouse, DrawLineTest) {
    DrawingCanvas canvas(nullptr);
    canvas.resize(800, 600);
    canvas.setMode(ToolMode::Line);
    sendMouse(canvas, QEvent::MouseButtonPress,   {100, 100}, Qt::LeftButton, Qt::LeftButton);
    sendMouse(canvas, QEvent::MouseMove,          {200, 180}, Qt::NoButton,   Qt::LeftButton);
    sendMouse(canvas, QEvent::MouseButtonRelease, {200, 180}, Qt::LeftButton, Qt::NoButton);
    EXPECT_EQ(canvas.getContext().nb_of_shapes, 1u);
}

TEST(DrawingCanvasMouse, SelectRectangleTest) {
    DrawingCanvas canvas(nullptr);
    canvas.resize(800, 600);
    canvas.setMode(ToolMode::Rectangle);
    sendMouse(canvas, QEvent::MouseButtonPress,   {100, 100}, Qt::LeftButton, Qt::LeftButton);
    sendMouse(canvas, QEvent::MouseMove,          {200, 200}, Qt::NoButton,   Qt::LeftButton);
    sendMouse(canvas, QEvent::MouseButtonRelease, {200, 200}, Qt::LeftButton, Qt::NoButton);
    EXPECT_EQ(canvas.getContext().nb_of_shapes, 1u);

    canvas.setMode(ToolMode::Select);
    sendMouse(canvas, QEvent::MouseButtonPress,   {150, 150}, Qt::LeftButton, Qt::LeftButton);
    ASSERT_TRUE(canvas.getContext().shape_selected != nullptr);
}

int main(int argc, char **argv) {
    // better comented qputenv("QT_QPA_PLATFORM", "offscreen"); // no window needed
    QApplication app(argc, argv);               // required by any QWidget
    app.setFont(QFont("Arial"));
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
