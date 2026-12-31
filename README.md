This is a simple vectorial drawing app written in C++/QT
Compiled and built on MacOS 27.2.1 with C++17 and CMake 4.4.2

It allows the following operations:

- Draw a Line, Rectangle, Circle, Arc, Polygon or Text

- Shape Selection
  Once the user clicks with the mouse inside a Shape it has the following options:
  - select and drag the shape
  - resize vertically or horizontally by pulling one of the 4 hooks
    works for Circle/Ellipse, Rectangle, Polygon
  - resize the Line and Arc by pulling from one of the round hooks
  - rotate the Text, Arc, Rectangle, Line and Polygon shape by pulling the blue rectangle
  - for the Arc shape change the arc opening angle by pulling the blue dot
  - ZoomIn ZoomOut the shape using the mouse wheel
  - remove a selected shape;
  - clone a selectes shape (Copy/Paste)
  - change the background or the foreground color of a shape
  - change the pen width, pen style, pen color and brush color

Group shapes
   By click and drag over shapes it is possible to group them and perform the
   following actions on them together:
  - drag the whole group
  - Zoom in zoom out using the wheel
  - Clone the whole group

Persistency
  - save current work that load it later

Unit tests
Install GTest:  brew install gtest
~$ cd src/tests
~$ cmake .
~$ make
run canvas_tests

Remark:
-some parts of the code were written using Google Gemini AI and Claude

Clock
![App Screenshot](./screenshots/screenshot3.png)

Rectangle
![App Screenshot](./screenshots/screenshot4.png)

Line
![App Screenshot](./screenshots/screenshot5.png)

Polygon
![App Screenshot](./screenshots/screenshot6.png)

Arc
![App Screenshot](./screenshots/screenshot7.png)

Text
![App Screenshot](./screenshots/screenshot8.png)

Building project
![App Screenshot](./screenshots/screenshot9.png)

Unit tests
![App Screenshot](./screenshots/screenshot10.png)


