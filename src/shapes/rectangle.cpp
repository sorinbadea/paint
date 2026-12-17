#include "shapes.h"
#include "helper.h"

// ========================== RECTANGLE SHAPE ==========================
RectangleShape::RectangleShape(const QRectF &rectangle, const QPen &pen, const QBrush& brush)
    : Shape(pen, brush), m_rectangle(rectangle) {
        m_rectangle = m_rectangle.normalized();
        m_pen.setJoinStyle(Qt::MiterJoin); // for sharp corners
        m_pen.setMiterLimit(10);
        m_rotation_angle = 0.0;
        m_display_circle = false;
}

void RectangleShape::draw(QPainter &painter) const {
    painter.save();
    // rotate the rectangle, if necessary
    QPointF pivot = m_rectangle.center();
    painter.translate(pivot);
    painter.rotate(m_rotation_angle);
    painter.translate(-pivot);
    painter.setPen(m_pen);
    painter.setBrush(m_brush);
    painter.drawRect(m_rectangle);
    painter.restore();
}

void RectangleShape::draw(QPainter &painter, const ShapeData_t& shape_data) {
    // working assumption
    assert(shape_data.start.has_value());
    assert(shape_data.end.has_value());
    painter.save();
    QRectF rect(*shape_data.start, *shape_data.end);
    // rotate the rectangle, if necessary
    QPointF pivot = rect.center();
    painter.translate(pivot);
    painter.rotate(m_rotation_angle);
    painter.translate(-pivot);
    painter.setPen(shape_data.pencil);
    painter.setBrush(shape_data.brush);
    painter.drawRect(rect);
    painter.restore();
}

void RectangleShape::drawSelect(QPainter &painter, const ShapeCtx sc) const {
    painter.save();
    // rotate the rectangle, if necessary
    QPointF pivot = m_rectangle.center();
    painter.translate(pivot);
    painter.rotate(m_rotation_angle);
    painter.translate(-pivot);
    painter.setPen(m_shape_select_pencil);
    painter.setBrush(m_shape_select_brush);
    painter.drawRect(m_rectangle);

    if (sc == ShapeCtx::Selected) {
        // draw hooking points around the shape
        drawHandlers(painter, m_rectangle, m_hook_pen, m_hook_brush);
        // --- Rotation circle ----
        if (m_display_circle) {
            const double radius = std::hypot(m_rectangle.width(), m_rectangle.height()) / 2.0;
            drawRotationPreview(painter, m_rectangle.center(), radius, m_circle_pen);
        }
        // draw the blue handle for rotation
        QPointF point = QPointF(m_rectangle.right() + Parameters::hookGap, m_rectangle.top() - Parameters::hookGap);
        drawRectHandle(painter, point, Qt::blue);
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
    out << m_rectangle << m_rotation_angle << m_pen << m_brush; // QDataStream natively supports Qt types!
}

void RectangleShape::deserialize(QDataStream &in) {
    in >> m_rectangle >> m_rotation_angle >> m_pen >> m_brush;
}

bool RectangleShape::contains(const QPointF &point) const {
    // take into acount the rotation angle
    const QPointF c = m_rectangle.center();
    QTransform t;
    t.translate(c.x(), c.y());
    t.rotate(m_rotation_angle);
    t.translate(-c.x(), -c.y());
    const QPointF local = t.inverted().map(point);
    return m_rectangle.contains(local);
    return m_rectangle.contains(point);
}

void RectangleShape::addPoint(const QPointF& p) {
    Q_UNUSED(p);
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
    // AI generated
    if (hp == HandlePosition::RotationHook) {
        const QPointF center  = m_rectangle.center();
        const double  delta   = computeRotationAngle(startPoint - center, endPoint - center);
        setRotationAngle(delta);
        return;
    }

    // 1. Screen delta -> local delta (undo the shape's rotation).
    //    Assumes the shape is painted with painter.rotate(m_rotationAngle) around the center.
    QTransform inv;
    inv.rotate(-m_rotation_angle);                 // pure rotation, fine for a vector
    const QPointF d = inv.map(endPoint - startPoint);

    // 2. Remember where the fixed (opposite) point is in world space.
    QPointF anchorLocal;
    switch (hp) {
        case HandlePosition::TopCenter:    anchorLocal = QPointF(m_rectangle.center().x(), m_rectangle.bottom()); break;
        case HandlePosition::BottomCenter: anchorLocal = QPointF(m_rectangle.center().x(), m_rectangle.top());    break;
        case HandlePosition::LeftCenter:   anchorLocal = QPointF(m_rectangle.right(),  m_rectangle.center().y()); break;
        case HandlePosition::RightCenter:  anchorLocal = QPointF(m_rectangle.left(),   m_rectangle.center().y()); break;
        default:
            qDebug() << "Weird, unknown handle!";
            return;
    }
    const QPointF anchorWorldBefore = localToWorld(anchorLocal);

    // 3. Resize in local space: same logic as before, but with the local delta.
    switch (hp) {
        case HandlePosition::TopCenter:    m_rectangle.setTop(m_rectangle.top()       + d.y()); break;
        case HandlePosition::BottomCenter: m_rectangle.setBottom(m_rectangle.bottom() + d.y()); break;
        case HandlePosition::LeftCenter:   m_rectangle.setLeft(m_rectangle.left()     + d.x()); break;
        case HandlePosition::RightCenter:  m_rectangle.setRight(m_rectangle.right()   + d.x()); break;
        default: break;
    }

    // 4. The center moved, so the pivot moved: shift the rect so the anchor stays put on screen.
    const QPointF anchorWorldAfter = localToWorld(anchorLocal);
    m_rectangle.translate(anchorWorldBefore - anchorWorldAfter);
}

QPointF RectangleShape::localToWorld(const QPointF& p) const {
    const QPointF c = m_rectangle.center();
    QTransform t;
    t.translate(c.x(), c.y());
    t.rotate(m_rotation_angle);
    t.translate(-c.x(), -c.y());
    return t.map(p);
}

void RectangleShape::setRotationAngle(const double& rotation_angle) {
    m_rotation_angle += rotation_angle;
    if (m_rotation_angle >= 360.0)
        m_rotation_angle -= 360.0;
    else if (m_rotation_angle < 0.0)
        m_rotation_angle += 360.0;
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
    return rectHookTest(pt, m_rectangle, m_rotation_angle);
}
    
void RectangleShape::setRotationHook(const bool is_selected) {
    m_display_circle = is_selected;
}
