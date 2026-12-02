#include "shapes.h"

// ========================== RECTANGLE SHAPE ==========================
RectangleShape::RectangleShape(const QRectF &rectangle, const QPen &pen, const QBrush& brush)
    : Shape(pen, brush), m_rectangle(rectangle) {
        m_rectangle = m_rectangle.normalized();
        m_pen.setJoinStyle(Qt::MiterJoin); // for sharp corners
        m_pen.setMiterLimit(10);
    }

void RectangleShape::draw(QPainter &painter) const {
    painter.save();
    painter.setPen(m_pen);
    painter.setBrush(m_brush);
    painter.drawRect(m_rectangle);
    painter.restore();
}

void RectangleShape::draw(QPainter &painter, const ShapeData_t& shape_data) const {
    // working assumption
    assert(shape_data.start.has_value());
    assert(shape_data.end.has_value());
    painter.save();

    QRectF rect(*shape_data.start, *shape_data.end);
    rect = rect.normalized();
    painter.setPen(shape_data.pencil);
    painter.setBrush(shape_data.brush);
    painter.drawRect(rect);
    painter.restore();
}

QRectF RectangleShape::getHandleRect(const QPointF& center) const {
    return QRectF(center.x() - handle_size / 2.0,
        center.y() - handle_size / 2.0,
        handle_size,
        handle_size);
}

void RectangleShape::drawSelect(QPainter &painter, const w_wo_hooks draw_hooks) const {
    painter.save();
    painter.setPen(m_shape_select_pencil);
    painter.setBrush(m_shape_select_brush);
    painter.drawRect(m_rectangle);
    if (draw_hooks == w_wo_hooks::w_hooks) {
        const QPointF topCenter(m_rectangle.center().x(), m_rectangle.top());
        const QPointF bottomCenter(m_rectangle.center().x(), m_rectangle.bottom());
        const QPointF leftCenter(m_rectangle.left(), m_rectangle.center().y());
        const QPointF rightCenter(m_rectangle.right(), m_rectangle.center().y());
        const QPointF handleCenters[] = {
            topCenter,
            bottomCenter,
            leftCenter,
            rightCenter
        };
        painter.setPen(m_hook_pen);
        painter.setBrush(m_hook_brush);
        // draw hooking points around the shape
        for (const QPointF& handle : handleCenters) {
            painter.drawRect(getHandleRect(handle));
        }
    }
    painter.restore();
}

std::unique_ptr<Shape> RectangleShape::clone() const {
    return std::make_unique<RectangleShape>(*this);
}

ShapeType RectangleShape::type() const { 
    return ShapeType::Rectangle;
}

void RectangleShape::serialize(QDataStream &out) const {
    out << m_rectangle << m_pen << m_brush; // QDataStream natively supports Qt types!
}

void RectangleShape::deserialize(QDataStream &in) {
    in >> m_rectangle >> m_pen >> m_brush;
}

bool RectangleShape::contains(const QPointF &point) const{
    return m_rectangle.contains(point);
}

void RectangleShape::addPoint(const QPointF& p) {
}

QPolygonF RectangleShape::getPoints() {
    return QPolygonF(m_rectangle);
}

void RectangleShape::setShapeData(const ShapeData_t& shape_data) {
    // working assumption
    assert(shape_data.start.has_value());
    assert(shape_data.end.has_value());
    m_rectangle.setTopLeft(shape_data.start.value());
    m_rectangle.setBottomRight(shape_data.end.value());
    m_rectangle = m_rectangle.normalized();
}

void RectangleShape::setDrawingProperties(const drawing_properties_t& data) {
    if (data.line_color.has_value())
        m_pen.setColor(data.line_color.value());
    else if (data.pen_width.has_value())
        m_pen.setWidth(data.pen_width.value());
    else if(data.brush_color.has_value()) {
       if (data.brush_color.value() != Qt::NoBrush) 
            m_brush.setColor(data.brush_color.value());
        else {
            // transparent brush
            m_brush.setColor(Qt::transparent);
            m_brush.setStyle(Qt::SolidPattern);
        }
    }
    else if (data.pen_style.has_value())
        m_pen.setStyle(data.pen_style.value());
}

void RectangleShape::moveRelative(const QPointF &delta) {
    m_rectangle.setTopLeft( m_rectangle.topLeft() + delta);
    m_rectangle.setBottomRight( m_rectangle.bottomRight() + delta);
    m_rectangle = m_rectangle.normalized();
}

void RectangleShape::resizeShape(const QPointF& startPoint, const QPointF& endPoint, const HandlePosition hp) {
    QPointF delta = endPoint - startPoint;
    // AI generated and adapted code
    qreal topEnlarge    = -delta.y(); // Moving UP (-y) ENLARGES top
    qreal bottomEnlarge =  delta.y(); // Moving DOWN (+y) ENLARGES bottom
    qreal leftEnlarge   = -delta.x(); // Moving LEFT (-x) ENLARGES left
    qreal rightEnlarge  =  delta.x(); // Moving RIGHT (+x) ENLARGES right

    switch (hp) {
        case TopCenter:
            // Moving mouse up (-delta.y) moves top higher
            m_rectangle.setTop(m_rectangle.top() - topEnlarge);
            break;
        case BottomCenter:
            m_rectangle.setBottom(m_rectangle.bottom() + bottomEnlarge);
            break;
        case LeftCenter:
            m_rectangle.setLeft(m_rectangle.left() - leftEnlarge);
            break;
        case RightCenter:
            m_rectangle.setRight(m_rectangle.right() + rightEnlarge);
            break;
        default:
            break;
    }
}

void RectangleShape::zoomInOut(const qreal& factor) {
    QPointF center = m_rectangle.center();
    qreal newWidth = m_rectangle.width() * factor;
    qreal newHeight = m_rectangle.height() * factor;
    m_rectangle.setSize(QSizeF(newWidth, newHeight));
    m_rectangle.moveCenter(center);
}

// Rectangle hook checker
HandlePosition RectangleShape::hookTest(const QPointF& pt) const {
    // AI generated and adapted code
    const qreal tolerance = handle_size / 2.0 + hit_padding;

    auto isNear = [](const QPointF& p1, const QPointF& p2, qreal tol) {
        return QRectF(p2.x() - tol, p2.y() - tol, tol * 2.0, tol * 2.0).contains(p1);
    };

    // Calculate edge midpoints
    const QPointF topCenter(m_rectangle.center().x(), m_rectangle.top());
    const QPointF bottomCenter(m_rectangle.center().x(), m_rectangle.bottom());
    const QPointF leftCenter(m_rectangle.left(), m_rectangle.center().y());
    const QPointF rightCenter(m_rectangle.right(), m_rectangle.center().y());

    // 1. Check Edge-Center Handles Only
    if (isNear(pt, topCenter, tolerance))
        return HandlePosition::TopCenter;
    else if (isNear(pt, bottomCenter, tolerance))
        return HandlePosition::BottomCenter;
    else if (isNear(pt, leftCenter, tolerance))
        return HandlePosition::LeftCenter;
    else if (isNear(pt, rightCenter, tolerance))
        return HandlePosition::RightCenter;
    else
        return HandlePosition::None;
}