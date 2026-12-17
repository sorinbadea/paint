#ifndef HELPER_H
#define HELPER_H

#include "shapes.h"

/*
    returns true if one of the 4 surounding hooks is clicked
*/ 
bool hookSelected(const HandlePosition);

/*
    returns true if the shape beeing draw is
    Line, Rectangle, Circle, Arc or grouping (draw in one shot, except Polygon)
*/
bool oneShotShape(const ToolMode);

/*
    returns true for drawing shapes
*/
bool drawingShape(const ToolMode);

/*
    computes the rotation angle
*/
double computeRotationAngle(const QPointF& startPoint, const QPointF& endPoint);

/*
    tranform an enum into a string
*/
QString getHandleName(const HandlePosition handle);

/*
    Check if the shape is big enough to be considered
*/
bool isShapeBigEnough(const QPointF& delta);

/*
    Check if the rectangle overlaps a polygon
*/
bool isPolygonInsideRect(const QPolygonF &polygon, const QRectF &rectangle);

/*
    Draw the rectangle handlers (hooks) around a shape
    TO BE moved in a render class !
*/
void drawHandlers(QPainter& painter, const QRectF& rectangle, const QPen& pen, const QBrush& brush);

void drawRectHandle(QPainter& painter, const QPointF& pt, const QColor& color);

void drawCircleHandle(QPainter& painter, const QPointF& pt, const QColor& color, const QString& label);

void drawRotationPreview(QPainter& painter, const QPointF& position, const qreal& radius, const QPen& pen);

/*
    Geometry computation
*/
HandlePosition rectHookTest(const QPointF& pt, const QRectF rectangle, const qreal& rotation_angle);

bool markerContainsPoint(const QPointF& point, const QRectF& rectangle);

#endif


