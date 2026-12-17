#include <QToolTip>
#include "shapes.h"

// Define the pen and the brush for the selected shapes
Shape::Shape(QPen pen, QBrush brush) :
    m_pen(pen), m_brush(brush),
    m_shape_select_brush(QBrush(Qt::darkMagenta, Qt::DiagCrossPattern)),
    m_shape_select_pencil(QPen(Qt::darkYellow, 2, Qt::DashLine)),
    m_hook_pen(QPen(Qt::blue, 2.5, Qt::SolidLine)),
    m_hook_brush(QBrush(Qt::white, Qt::SolidPattern)),
    m_circle_pen(QPen(Qt::gray, 1.5, Qt::DashLine)) {
}

void Shape::toolHint(const QPoint &point, const QString& explanation) {
    // Display the tooltip near the cursor
    // Parameters: pos, text, widget parent, rect boundary, duration in ms
    QToolTip::showText(point + QPoint(10, 10), explanation, nullptr, QRect(), 2000);
}
