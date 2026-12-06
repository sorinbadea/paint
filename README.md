This is a simple vectorial drawing app written in C++/QT
Compiled and built on MacOS 27.2.1 with C++17
It allows the following operations:

1. Draw a Line, Rectangle, Circle, Arc, Polygon and Text

2. Shape Selection
  Once the user clicks with the mouse inside a Shape he has the following options:
  - select and drag the shape
  - resize vertically or horizontally by pulling one of the 4 hooks
    (works for Circle/Ellipse, Rectangle and Polygon)
  - rotate the Text, Arc, Rectangle and Line shape
  - for the Arc shape change the arc opening degree by pulling the blue dot
    (the same action for the Line shape it allows to rotate the line)
  - ZoomIn ZoomOut the shape using the mouse wheel
  - remove a selected shape;
  - clone a selectes shape (Copy/Paste)
  - change the background or the foreground color of a shape
  - change the pen width, pen style, pen color and brush color
  - For the line shape set the start point and the end-point (e.g. a small solid rectangle and/or a small arrow tip)

3. Group shapes
   By click and drag over shapes it is possible to group them and perform the
   following actions on them together:
  - drag the whole group
  - Zoom in zoom out using the wheel
  - Clone the whole group

4. Persistency
  - save current work that load it later

Remark:
-some parts of the code were written using Google Gemini AI

![App Screenshot](./screenshots/screenshot2.png)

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


