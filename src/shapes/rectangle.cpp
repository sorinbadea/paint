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

void RectangleShape::drawSelect(QPainter &painter, const ShapeCase sc) const {
    painter.save();
    // rotate the rectangle, if necessary
    QPointF pivot = m_rectangle.center();
    painter.translate(pivot);
    painter.rotate(m_rotation_angle);
    painter.translate(-pivot);
    painter.setPen(m_shape_select_pencil);
    painter.setBrush(m_shape_select_brush);
    painter.drawRect(m_rectangle);

    if (sc == ShapeCase::Selected) {
        // draw hooking points around the shape
        drawHandlers(painter, m_rectangle, m_hook_pen, m_hook_brush);
        // --- Rotation circle ----
        if (m_display_circle) {
            const double radius = std::hypot(m_rectangle.width(), m_rectangle.height()) / 2.0;
            painter.setPen(m_circle_pen);
            painter.setBrush(Qt::NoBrush);        // outline only
            painter.drawEllipse(m_rectangle.center(), radius, radius);
        }
        // draw the blue handle for rotation
        QPointF point = QPointF(m_rectangle.right() + Parameters::hookGap, m_rectangle.top() - Parameters::hookGap);
        drawRectHandle(painter, point, Qt::blue, "Hook");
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
    double deltaDegrees;
    QPointF start, center, current;
    QPointF delta = endPoint - startPoint;
    // AI generated and adapted code
    qreal topEnlarge    = -delta.y(); // Moving UP (-y) ENLARGES top
    qreal bottomEnlarge =  delta.y(); // Moving DOWN (+y) ENLARGES bottom
    qreal leftEnlarge   = -delta.x(); // Moving LEFT (-x) ENLARGES left
    qreal rightEnlarge  =  delta.x(); // Moving RIGHT (+x) ENLARGES right

    switch (hp) {
        case HandlePosition::TopCenter:
            // Moving mouse up (-delta.y) moves top higher
            m_rectangle.setTop(m_rectangle.top() - topEnlarge);
            break;
        case HandlePosition::BottomCenter:
            m_rectangle.setBottom(m_rectangle.bottom() + bottomEnlarge);
            break;
        case HandlePosition::LeftCenter:
            m_rectangle.setLeft(m_rectangle.left() - leftEnlarge);
            break;
        case HandlePosition::RightCenter:
            m_rectangle.setRight(m_rectangle.right() + rightEnlarge);
            break;
        case HandlePosition::RotationHook:
            center = m_rectangle.center();
            start = startPoint - center;
            current = endPoint - center;
            deltaDegrees = computeRotationAngle(start, current);
            setRotationAngle(deltaDegrees);
            // qDebug() << "====> Rotation angle" << deltaDegrees;
            break;
        default:
            qDebug() << "Weird, unknown handle!";
            return;
    }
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
    // AI generated and adapted code
    m_display_circle = false;
    const qreal tolerance = Parameters::handle_size / 2.0 + Parameters::hit_padding;

    // bring the click into the unrotated rectangle space
    bool ok = false;
    const QTransform inv = rotationTransform().inverted(&ok);
    if (!ok)
        return HandlePosition::None;
    const QPointF local = inv.map(pt);

    auto isNear = [](const QPointF& p1, const QPointF& p2, qreal tol) {
        return QRectF(p2.x() - tol, p2.y() - tol, tol * 2.0, tol * 2.0).contains(p1);
    };

    // Calculate edge midpoints
    const QPointF topCenter(m_rectangle.center().x(), m_rectangle.top());
    const QPointF bottomCenter(m_rectangle.center().x(), m_rectangle.bottom());
    const QPointF leftCenter(m_rectangle.left(), m_rectangle.center().y());
    const QPointF rightCenter(m_rectangle.right(), m_rectangle.center().y());

    if (isNear(local, topCenter, tolerance))
        return HandlePosition::TopCenter;
    else if (isNear(local, bottomCenter, tolerance))
        return HandlePosition::BottomCenter;
    else if (isNear(local, leftCenter, tolerance))
        return HandlePosition::LeftCenter;
    else if (isNear(local, rightCenter, tolerance))
        return HandlePosition::RightCenter;
    else if (markerContainsLocal(local)) {
        // enable circle show when selecting the rotation hook
        m_display_circle = true;
        return HandlePosition::RotationHook;
    }
    else
        return HandlePosition::None;
}

QRectF RectangleShape::markerRect() const {
    return QRectF(m_rectangle.right() + Parameters::hookGap, 
    m_rectangle.top() - Parameters::hookGap,Parameters::rotation_handle, Parameters::rotation_handle);
}

bool RectangleShape::markerContainsLocal(const QPointF& local) const
{
    const qreal tol = Parameters::select_tolerance;
    return markerRect().adjusted(-tol, -tol, tol, tol).contains(local);
}

bool RectangleShape::markerContains(const QPointF& point) const
{
    bool ok = false;
    const QTransform inv = rotationTransform().inverted(&ok);
    return ok && markerContainsLocal(inv.map(point));
}

QTransform RectangleShape::rotationTransform() const {
    const QPointF c = m_rectangle.center();
    QTransform t;
    t.translate(c.x(), c.y());
    t.rotate(m_rotation_angle);
    t.translate(-c.x(), -c.y());
    return t;
}

