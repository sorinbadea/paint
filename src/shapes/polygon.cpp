
#include "shapes.h"
#include "helper.h"

// ========================== POLYGON SHAPE ==========================
PolygonShape::PolygonShape(const QPen &pen, const QBrush& brush)
    : Shape(pen, brush) {
        m_pen.setJoinStyle(Qt::MiterJoin); // for sharp corners
        m_pen.setMiterLimit(10);
        m_rotation_angle = 0.0;
        m_display_circle = false;
}

void PolygonShape::draw(QPainter &painter) const {
    if (m_points.isEmpty()) {
        return;
    }
    painter.save();
    // rotate the canvas if necessary
    const QPointF pivot = m_points.boundingRect().center();
    painter.translate(pivot);
    painter.rotate(m_rotation_angle);
    painter.translate(-pivot);
    painter.setPen(m_pen);
    painter.setBrush(m_brush);
    painter.drawPolygon(m_points);
    painter.restore();
}

std::unique_ptr<Shape> PolygonShape::clone() const {
    return std::make_unique<PolygonShape>(*this);
}

void PolygonShape::draw(QPainter &painter, const ShapeData_t& shape_data) {
    // working assumption
    assert(shape_data.start.has_value());
    assert(shape_data.end.has_value());
    assert(shape_data.points.has_value());
    painter.save();
    painter.setPen(shape_data.pencil);
    painter.setBrush(shape_data.brush);
    // Draw existing segments using drawPolyline
    painter.drawPolyline(m_points);
    painter.drawLine((*shape_data.points).last(), *shape_data.end);
    // Highlight individual polygon points with small circles
    painter.setPen(Qt::NoPen);
    painter.setBrush(Qt::red);
    for (const QPointF &pt : *shape_data.points) {
        painter.drawEllipse(pt, 4, 4);
    }
    painter.restore();
}

void PolygonShape::drawSelect(QPainter &painter, const ShapeCase sc) const {
    painter.save();
    QPointF pivot = m_points.boundingRect().center();
    painter.translate(pivot);
    painter.rotate(m_rotation_angle);
    painter.translate(-pivot);
    painter.setPen(m_shape_select_pencil);
    painter.setBrush(m_shape_select_brush);
    painter.drawPolygon(m_points);
    
    if (sc == ShapeCase::Selected) {
        QRectF frameRect = m_points.boundingRect();
        // draw resize handlers
        drawHandlers(painter, frameRect, m_hook_pen, m_hook_brush);
        // --- Rotation circle ----
        if (m_display_circle) {
            const double radius = std::hypot(frameRect.width(), frameRect.height()) / 2.0;
            painter.setPen(m_circle_pen);
            painter.setBrush(Qt::NoBrush);        // outline only
            painter.drawEllipse(frameRect.center(), radius, radius);
        }
        // draw rotation hook
        QPointF point = QPointF(frameRect.right() + Parameters::hookGap, frameRect.top() - Parameters::hookGap);
        drawRectHandle(painter, point, Qt::blue, "Hook");
    }
    painter.restore();
}

ShapeType PolygonShape::type() const { 
    return ShapeType::Polygon;
}

void PolygonShape::serialize(QDataStream &out) const {
    out << m_points << m_rotation_angle << m_pen << m_brush; 
}

void PolygonShape::deserialize(QDataStream &in) {
    in >> m_points >> m_rotation_angle >> m_pen >> m_brush;
}

bool PolygonShape::contains(const QPointF &point) const {
    // take into account the rotation angle
    const QPointF c = m_points.boundingRect().center();
    QTransform t;
    t.translate(c.x(), c.y());
    t.rotate(m_rotation_angle);
    t.translate(-c.x(), -c.y());
    const QPointF local = t.inverted().map(point);
    return m_points.containsPoint(local, Qt::OddEvenFill);
}

void PolygonShape::addPoint(const QPointF& qpoint) {
    m_points.append(qpoint);
}

QPolygonF PolygonShape::getPoints() {
    return m_points;
}

void PolygonShape::setShapeData(const ShapeData_t& shape_data) {
    Q_UNUSED(shape_data);
}

void PolygonShape::setDrawingProperties(const drawing_properties_t& data) {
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

void PolygonShape::moveRelative(const QPointF &delta) {
    m_points.translate(delta);
}

void PolygonShape::resizeShape(const QPointF& startPoint, const QPointF& endPoint, const HandlePosition hp) {
    // AI generated and adapted code
    if (m_points.isEmpty())
        return;
    // Bounding rectangle of the unrotated polygon
    const QRectF origRect = m_points.boundingRect();
    if (origRect.width() <= 0 || origRect.height() <= 0)
        return;
    // Rotation: the points don't change, only the angle
    if (hp == HandlePosition::RotationHook) {
        const QPointF center = origRect.center();
        setRotationAngle(computeRotationAngle(startPoint - center, endPoint - center));
        return;
    }
    // Mouse movement expressed in the polygon's unrotated coordinates
    const QPointF delta = QTransform().rotate(-m_rotation_angle).map(endPoint - startPoint);
    QRectF newRect = origRect;
    switch (hp) {
        case HandlePosition::TopCenter:
            newRect.setTop(origRect.top() + delta.y());
            break;
        case HandlePosition::BottomCenter:
            newRect.setBottom(origRect.bottom() + delta.y());
            break;
        case HandlePosition::LeftCenter:
            newRect.setLeft(origRect.left() + delta.x());
            break;
        case HandlePosition::RightCenter:
            newRect.setRight(origRect.right() + delta.x());
            break;
        default:
            qDebug() << "Weird, unknown handle!";
            return;
    }
    // Guard against flipping or a too small shape
    constexpr qreal minSize = 10.0;
    if (newRect.width() < minSize || newRect.height() < minSize)
        return;

    // The pivot moves with the bounding box: keep the opposite side in place
    const QPointF centerShift = newRect.center() - origRect.center();
    const QPointF offset = QTransform().rotate(m_rotation_angle).map(centerShift) - centerShift;

    // Remap each vertex into the new rectangle
    for (QPointF& pt : m_points) {
        const qreal normX = (pt.x() - origRect.left()) / origRect.width();
        const qreal normY = (pt.y() - origRect.top()) / origRect.height();
        pt = QPointF(newRect.left() + normX * newRect.width(),
                     newRect.top()  + normY * newRect.height()) + offset;
    }
}

void PolygonShape::setRotationAngle(const double& rotation_angle) {
    m_rotation_angle += rotation_angle;
    if (m_rotation_angle >= 360.0)
        m_rotation_angle -= 360.0;
    else if (m_rotation_angle < 0.0)
        m_rotation_angle += 360.0;
}

void PolygonShape::zoomInOut(const qreal& factor) {
    if (m_points.isEmpty())
        return;
    QPointF center = m_points.boundingRect().center();
    QTransform transform;
    transform.translate(center.x(), center.y()); // Shift center to (0,0)
    transform.scale(factor, factor);             // Scale
    transform.translate(-center.x(), -center.y()); // Shift back
    m_points = transform.map(m_points);
}

HandlePosition PolygonShape::hookTest(const QPointF& pt) const {
    if (m_points.isEmpty()) 
        return HandlePosition::None;
    QRectF frameRect = m_points.boundingRect();
    return rectHookTest(pt, frameRect, m_rotation_angle);
}

void PolygonShape::setRotationHook(const bool is_selected) {
    m_display_circle = is_selected;
}
