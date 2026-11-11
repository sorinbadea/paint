// -------------------------------------------------------------
// 2. CONCRETE SHAPES (Line & Circle)
// -------------------------------------------------------------
#include "shapes.h"
#include "helper.h"
#include <QToolTip>
#include <algorithm>

// Define the pen and the brush for the selected shapes
Shape::Shape(QPen pen, QBrush brush) :
    m_pen(pen), m_brush(brush),
    m_shape_select_brush(QBrush(Qt::darkGray, Qt::DiagCrossPattern)),
    m_shape_select_pencil(QPen(Qt::darkYellow, 1.5, Qt::DashLine)),
    m_hook_pen(QPen(Qt::blue, 2.5, Qt::SolidLine)),
    m_hook_brush(QBrush(Qt::white, Qt::SolidPattern)) {
}

void Shape::toolHint(const QPoint &point, const QString& explanation) {
    // Display the tooltip near the cursor
    // Parameters: pos, text, widget parent, rect boundary, duration in ms
    QToolTip::showText(point + QPoint(10, 10), explanation, nullptr, QRect(), 2000);
}

// ========================== LINE SHAPE ==========================
LineShape::LineShape(const QLineF &line, const QPen &pen, const QBrush& brush)
    : Shape(pen, brush), m_line(line) {
        m_pen.setJoinStyle(Qt::MiterJoin); // for sharp corners
        m_pen.setMiterLimit(10);
    }

void LineShape::draw(QPainter &painter) const {
    painter.save();
    painter.setPen(m_pen);
    if (!m_endpoint.endPoint.has_value())
        painter.drawLine(m_line);
    else
        drawArrowWidhEndPoint(painter);
    if (m_endpoint.basePoint.has_value()) {
        drawBaseEndpoints(painter);
    }
    painter.restore();
}

void LineShape::draw(QPainter &painter, const ShapeData_t& shape_data) const {
    // working assumption
    assert(shape_data.start.has_value());
    assert(shape_data.end.has_value());
    painter.save();
    QLineF line(*shape_data.start, *shape_data.end);
    painter.setPen(shape_data.pencil);
    painter.setBrush(shape_data.brush);
    painter.drawLine(line);
    painter.restore();
}

void LineShape::drawSelect(QPainter &painter, const w_wo_hooks draw_hooks) const {
    painter.save();
    painter.setPen(m_shape_select_pencil);
    painter.drawLine(m_line);
    // draw base point and line tip
    if (m_endpoint.endPoint.has_value()) {
        drawArrowWidhEndPoint(painter);
    }
    if (m_endpoint.basePoint.has_value()) {
        drawBaseEndpoints(painter);
    }

    if(draw_hooks == w_wo_hooks::w_hooks) {
        painter.setPen(m_hook_pen);
        painter.setBrush(m_hook_brush);
        qreal circleRadius = 4.0;
        qreal extraGap = 3.0; // Distance between the line end and the circle

        // Calculate circle center outside p1 (extending past p1 away from p2)
        QLineF ext1(m_line.p2(), m_line.p1());
        qreal totalLength1 = ext1.length() + circleRadius + extraGap;
        ext1.setLength(totalLength1);
        QPointF center1 = ext1.p2();

        // Calculate circle center outside p2 (extending past p2 away from p1)
        QLineF ext2(m_line.p1(), m_line.p2());
        qreal totalLength2 = ext2.length() + circleRadius + extraGap;
        ext2.setLength(totalLength2);
        QPointF center2 = ext2.p2();

        // Draw both circles
        painter.drawEllipse(center1, circleRadius, circleRadius);
        painter.drawEllipse(center2, circleRadius, circleRadius);
    }
    painter.restore();
}

void LineShape::drawArrowWidhEndPoint(QPainter &painter) const {
    painter.save();
    // Define arrow properties
    qreal penWidth = m_pen.widthF();
    if (penWidth <= 0)
        penWidth = 1.0; // Fallback safety check
    // scale arrow with pen width
    qreal arrowSize = qMax(10.0, penWidth * 3.5);
    QPointF p1 = m_line.p1();   // The extremity where the arrow goes (start of the line)

    // create a temporary line and shorten a bit, the arrow tip will look better
    QLineF shortened = m_line;
    const qreal shrink = arrowSize * 0.9;
    if (m_line.length() > shrink)
        shortened.setP1(m_line.pointAt(shrink / m_line.length()));

    // Calculate the two wing points using QLineF rotation
    // We create a line from p1 towards p2, set its length, 
    // and rotate it by +30 and -30 degrees relative to the line's angle.
    QLineF wing1(p1, m_line.p2());
    wing1.setLength(arrowSize);
    wing1.setAngle(m_line.angle() + 30);

    QLineF wing2(p1, m_line.p2());
    wing2.setLength(arrowSize);
    wing2.setAngle(m_line.angle() - 30);

    QPolygonF arrowHead;
    arrowHead << p1 << wing1.p2() << wing2.p2();

    if (m_endpoint.endPoint == ArrowEndPoint::SolidArrow)
        painter.setBrush(painter.pen().color()); // Fill the arrowhead with the current pen color
    else if (m_endpoint.endPoint == ArrowEndPoint::EmptyArrow)
        painter.setBrush(Qt::white);
    painter.drawPolygon(arrowHead);
    // draw the new line
    painter.drawLine(shortened);
    painter.restore();
}

void LineShape::drawBaseEndpoints(QPainter &painter) const {
    // 1. Save the current painter state
    painter.save();
    // 2. Move origin to p2 and rotate to match the line angle
    painter.translate(m_line.p2());
    painter.rotate(m_line.angle());
    qreal rectLength, rectWidth;
    rectLength = rectWidth = m_pen.width()* 2.3;
    // 3. Center the rectangle on the point (p2):
    // - X-axis: -rectLength / 2.0 (straddles the point longitudinally)
    // - Y-axis: -rectWidth / 2.0 (straddles the line transversely)
    QRectF localRect(-rectLength / 2.0, -rectWidth / 2.0, rectLength, rectWidth);
    // 4. Fill and draw the rectangle
    painter.setBrush(painter.pen().color());
    painter.drawRect(localRect);
    // 6. Restore the painter state
    painter.restore();
}

std::unique_ptr<Shape> LineShape::clone() const {
    return std::make_unique<LineShape>(*this);
}

ShapeType LineShape::type() const { 
    return ShapeType::Line;
}

void LineShape::serialize(QDataStream &out) const {
    out << m_line << m_pen;
    // Serialize basePoint if it exists
    out << m_endpoint.basePoint.has_value();
    if (m_endpoint.basePoint) {
        out << static_cast<quint8>(*m_endpoint.basePoint);
    }

    // Serialize endPoint if it exists
    out << m_endpoint.endPoint.has_value();
    if (m_endpoint.endPoint) {
        out << static_cast<quint8>(*m_endpoint.endPoint);
    }
}

void LineShape::deserialize(QDataStream &in) {
    in >> m_line >> m_pen;
    // Deserialize basePoint, if exists
    bool hasBase = false;
    in >> hasBase;
    if (hasBase) {
        quint8 val = 0;
        in >> val;
        m_endpoint.basePoint = static_cast<ArrowBasePoint>(val);
    } else {
        m_endpoint.basePoint.reset();
    }
    // Deserialize endPoint, if exists
    bool hasEnd = false;
    in >> hasEnd;
    if (hasEnd) {
        quint8 val = 0;
        in >> val;
        m_endpoint.endPoint = static_cast<ArrowEndPoint>(val);
    } else {
        m_endpoint.endPoint.reset();
    }
}

bool LineShape::contains(const QPointF &point) const{
    // verify if the point is on the line segment using 
    // distance and length comparison
    QLineF p1_to_p(m_line.p1(), point);
    QLineF p_to_p2(point, m_line.p2());
    qreal totalLength = m_line.length();
    qreal splitLength = p1_to_p.length() + p_to_p2.length();
    // Check if total length matches split length within tolerance
    return std::abs(totalLength - splitLength) < EPSILON; // 1.0 is the epsilon for tolerance
}

void LineShape::addPoint(const QPointF& p) {
}

QPolygonF LineShape::getPoints() {
    return QPolygonF({m_line.p1(), m_line.p2()});
}

void LineShape::setShapeData(const ShapeData_t& shape_data) {
    // working assumption
    assert(shape_data.start.has_value());
    assert(shape_data.end.has_value());
    m_line.setP1(shape_data.start.value());
    m_line.setP1(shape_data.end.value());
}

void LineShape::setDrawingProperties(const drawing_properties_t& data) {
    if (data.line_color.has_value())
        m_pen.setColor(data.line_color.value());
    else if (data.pen_style.has_value())
        m_pen.setStyle(data.pen_style.value());
    else if (data.pen_width.has_value())
        m_pen.setWidth(data.pen_width.value());
    // line start point, line base point
    else if (data.endpoint.has_value() && data.endpoint->endPoint.has_value())
        m_endpoint.endPoint = data.endpoint->endPoint.value();
    else if (data.endpoint.has_value() && data.endpoint->basePoint.has_value())
        m_endpoint.basePoint = data.endpoint->basePoint.value();
    // None
    else if (data.endpoint == std::nullopt)
        m_endpoint.endPoint = std::nullopt;
    else
        qDebug() << "line shape, unknown parameter";
}

void LineShape::moveRelative(const QPointF &delta) {
    m_line.setP1(m_line.p1() + delta);
    m_line.setP2(m_line.p2() + delta);
}

void LineShape::resizeShape(const QPointF& startPoint, const QPointF& endPoint, const HandlePosition hp) {

    QPointF delta = endPoint - startPoint;
    switch (hp) {
        case HandlePosition::StartPoint: {
            // Move p1 while keeping p2 fixed
            QPointF newP1 = m_line.p1() + delta;
            m_line.setP1(newP1);
            break;
        }
        case HandlePosition::EndPoint: {
            // Move p2 while keeping p1 fixed
            QPointF newP2 = m_line.p2() + delta;
            m_line.setP2(newP2);
            break;
        }
        default:
            qDebug() << "unknown handle position, weird..";
            break;
    }
}

void LineShape::zoomInOut(const qreal& factor) {
    // factor > 1.0 lengthens the line, factor < 1.0 shortens it
    QPointF center = m_line.center();
    // Scale vectors from center to endpoints
    m_line.setP1(center + (m_line.p1() - center) * factor);
    m_line.setP2(center + (m_line.p2() - center) * factor);
}

HandlePosition LineShape::hookTest(const QPointF& pt) const {
    // AI generated and adapted
    qreal maxDistanceSquared = tollerance_radius * tollerance_radius;
    // Helper lambda for squared distance calculation
    auto distanceSquared = [](const QPointF& p1, const QPointF& p2) -> qreal {
        qreal dx = p1.x() - p2.x();
        qreal dy = p1.y() - p2.y();
        return dx * dx + dy * dy;
    };
    // Check start point p1()
    if (distanceSquared(pt, m_line.p1()) <= maxDistanceSquared) {
        return HandlePosition::StartPoint;
    }
    // Check end point p2()
    if (distanceSquared(pt, m_line.p2()) <= maxDistanceSquared) {
        return HandlePosition::EndPoint;
    }
    return HandlePosition::None;
}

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

// ========================== CIRCLE SHAPE ==========================
CircleShape::CircleShape(
    const QPointF &center, qreal radius, const QPen &pen, const QBrush &brush)
        : Shape(pen, brush), m_center(center),
        m_radius_x(radius),
        m_radius_y(radius) {
    }

void CircleShape::draw(QPainter &painter) const {
    if (m_radius_x >0 && m_radius_y >0) {
        painter.save();
        painter.setPen(m_pen);
        painter.setBrush(m_brush);
        painter.drawEllipse(m_center, m_radius_x, m_radius_y);
        painter.restore();
    }
}

void CircleShape::draw(QPainter &painter, const ShapeData_t& shape_data) const {
    // working assumption
    assert(shape_data.radius.has_value());
    if (shape_data.radius > 0) {
        painter.save();
        painter.setPen(shape_data.pencil);
        painter.setBrush(shape_data.brush);
        painter.drawEllipse(*shape_data.start, *shape_data.radius, *shape_data.radius);
        painter.restore();
    }
}

void CircleShape::drawSelect(QPainter &painter, const w_wo_hooks draw_hooks) const {
    if (m_radius_x <= 0.0 || m_radius_y <= 0)
        return;
    painter.save();
    // 1. Draw the circle outline / fill
    painter.setPen(m_shape_select_pencil);
    painter.setBrush(m_shape_select_brush);
    painter.drawEllipse(m_center, m_radius_x, m_radius_y);

    // 2. Compute the 4 handle midpoints on the circle perimeter
    const QPointF topCenter(m_center.x(), m_center.y() - m_radius_y);
    const QPointF rightCenter(m_center.x() + m_radius_x, m_center.y());
    const QPointF bottomCenter(m_center.x(), m_center.y() + m_radius_y);
    const QPointF leftCenter(m_center.x() - m_radius_x, m_center.y());

    const QPointF handleMidpoints[] = {
        topCenter,
        rightCenter,
        bottomCenter,
        leftCenter
    };

    // Draw small handle rectangles centered on each point
    if (draw_hooks == w_wo_hooks::w_hooks) {
        painter.setPen(m_hook_pen);
        painter.setBrush(m_hook_brush);
        for (const QPointF& center : handleMidpoints) {
            QRectF handleRect(
                center.x() - handle_size / 2.0,
                center.y() - handle_size / 2.0,
                handle_size,
                handle_size
            );
            painter.drawRect(handleRect);
        }
    }
    painter.restore();
}

std::unique_ptr<Shape> CircleShape::clone() const {
    return std::make_unique<CircleShape>(*this);
}

ShapeType CircleShape::type() const { 
    return ShapeType::Circle;
}

void CircleShape::serialize(QDataStream &out) const {
    out << m_center << m_radius_x << m_radius_y << m_pen << m_brush;
}

void CircleShape::deserialize(QDataStream &in) {
    in >> m_center >> m_radius_x >> m_radius_y >> m_pen >> m_brush;
}

bool CircleShape::contains(const QPointF &point) const{
    QRectF boundingRect(
        m_center.x() - m_radius_x,
        m_center.y() - m_radius_y,
        m_radius_x * 2.0,
        m_radius_y * 2.0
    );

    QPainterPath path;
    path.addEllipse(boundingRect);
    return path.contains(point);
}

QPolygonF CircleShape::getPoints() {
    /*
        transform a circle into a 32 segments polygon;
        Will be used for the grouping operation when is necessary
        to evaluate if the selection zone overlaps a circle
    */
    QPolygonF polygon;
    unsigned int segments = 32;
    polygon.reserve(segments);
    qreal angleStep = (2.0 * M_PI) / segments;
    for (int i = 0; i < segments; ++i) {
        qreal angle = i * angleStep;
        qreal x = m_center.x() + m_radius_x * qCos(angle);
        qreal y = m_center.y() + m_radius_y * qSin(angle);
        polygon.append(QPointF(x, y));
    }
    return polygon;
}

void CircleShape::addPoint(const QPointF& p) {
}

void CircleShape::setShapeData(const ShapeData_t& shape_data) {
    // working assumption
    assert(shape_data.start.has_value());
    assert(shape_data.end.has_value());
    m_radius_x = std::hypot(shape_data.end.value().x()
         - shape_data.start.value().x(), shape_data.end.value().y() - shape_data.start.value().y());
    m_radius_y = m_radius_x;
}

void CircleShape::setDrawingProperties(const drawing_properties_t& data) {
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

void CircleShape::moveRelative(const QPointF &delta) {
    m_center = m_center + delta;
}

void CircleShape::resizeShape(const QPointF& startPoint, const QPointF& endPoint, const HandlePosition hp) {
    QPointF delta = endPoint - startPoint;
    qreal startRadiusX = m_radius_x;
    qreal startRadiusY = m_radius_y;
    QPointF startCenter = m_center;
    
    switch (hp) {
        case HandlePosition::RightCenter: {
            m_radius_x = qMax(min_radius, m_radius_x + delta.x() / 2.0);
            m_center.setX(startCenter.x() + (m_radius_x - startRadiusX));
            break;
        }
        case HandlePosition::LeftCenter: {
            m_radius_x = qMax(min_radius, startRadiusX - delta.x() / 2.0);
            m_center.setX(startCenter.x() - (m_radius_x - startRadiusX));
            break;
        }
        case HandlePosition::TopCenter: {
            m_radius_y = qMax(min_radius, startRadiusY - delta.y() / 2.0);
            m_center.setY(startCenter.y() - (m_radius_y - startRadiusY));
            break;
        }
        case HandlePosition::BottomCenter: {
            m_radius_y = qMax(min_radius, startRadiusY + delta.y() / 2.0);
            m_center.setY(startCenter.y() + (m_radius_y - startRadiusY));
            break;
        }
        default:
            qDebug() << "resize shape, unknown handle";
            break;
    }
}

void CircleShape::zoomInOut(const qreal& factor) {
    m_radius_x = m_radius_x * factor;
    m_radius_y = m_radius_y * factor;
}

HandlePosition CircleShape::hookTest(const QPointF& pt) const {
    // AI generated and adapted code
    if (m_radius_x <= 0.0 || m_radius_y <= 0) 
        return HandlePosition::None;

    // Calculate the 4 cardinal points on the circle boundary
    const QPointF topCenter(m_center.x(), m_center.y() - m_radius_y);
    const QPointF rightCenter(m_center.x() + m_radius_x, m_center.y());
    const QPointF bottomCenter(m_center.x(), m_center.y() + m_radius_y);
    const QPointF leftCenter(m_center.x() - m_radius_x, m_center.y());

    const qreal total_size = handle_size + (hit_padding * 2.0);
    auto makeHitRect = [total_size](const QPointF& center) {
        return QRectF(
            center.x() - total_size / 2.0,
            center.y() - total_size / 2.0,
            total_size,
            total_size
        );
    };

    if (makeHitRect(topCenter).contains(pt))
        return HandlePosition::TopCenter;
    else if (makeHitRect(rightCenter).contains(pt))
        return HandlePosition::RightCenter;
    else if (makeHitRect(bottomCenter).contains(pt))
        return HandlePosition::BottomCenter;
    else if (makeHitRect(leftCenter).contains(pt))
        return HandlePosition::LeftCenter;
    else
        return HandlePosition::None;
}

// ========================== POLYGON SHAPE ==========================
PolygonShape::PolygonShape(const QPen &pen, const QBrush& brush)
    : Shape(pen, brush) {
        m_pen.setJoinStyle(Qt::MiterJoin); // for sharp corners
        m_pen.setMiterLimit(10);
}

void PolygonShape::draw(QPainter &painter) const {
    painter.save();
    painter.setPen(m_pen);
    painter.setBrush(m_brush);
    if (m_points.isEmpty()) {
        return;
    }
    painter.drawPolygon(m_points);
    painter.restore();
}

std::unique_ptr<Shape> PolygonShape::clone() const {
    return std::make_unique<PolygonShape>(*this);
}

void PolygonShape::draw(QPainter &painter, const ShapeData_t& shape_data) const {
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
    // Highlight individual vertices with small circles
    painter.setPen(Qt::NoPen);
    painter.setBrush(Qt::red);
    for (const QPointF &pt : *shape_data.points) {
        painter.drawEllipse(pt, 3, 3);
    }
    painter.restore();
}

void PolygonShape::drawSelect(QPainter &painter, const w_wo_hooks draw_hooks) const {
    painter.save();
    painter.setPen(m_shape_select_pencil);
    painter.setBrush(m_shape_select_brush);
    painter.drawPolygon(m_points);

    QRectF frameRect = m_points.boundingRect();
    const QPointF topCenter(frameRect.center().x(), frameRect.top());
    const QPointF rightCenter(frameRect.right(), frameRect.center().y());
    const QPointF bottomCenter(frameRect.center().x(), frameRect.bottom());
    const QPointF leftCenter(frameRect.left(), frameRect.center().y());

    const QPointF handleMidpoints[] = {
        topCenter,
        rightCenter,
        bottomCenter,
        leftCenter
    };
    if (draw_hooks == w_wo_hooks::w_hooks) {
        painter.setPen(m_hook_pen);
        painter.setBrush(m_hook_brush);
        for (const QPointF& center : handleMidpoints) {
            QRectF handleRect(
                center.x() - handle_size / 2.0,
                center.y() - handle_size / 2.0,
                handle_size,
                handle_size
            );
            painter.drawRect(handleRect);
        }
    }
    painter.restore();
}

ShapeType PolygonShape::type() const { 
    return ShapeType::Polygon;
}

void PolygonShape::serialize(QDataStream &out) const {
    out << m_points << m_pen << m_brush;
}

void PolygonShape::deserialize(QDataStream &in) {
    in >> m_points >> m_pen >> m_brush;
}

bool PolygonShape::contains(const QPointF &point) const {
    return m_points.containsPoint(point, Qt::OddEvenFill);
}

void PolygonShape::addPoint(const QPointF& qpoint) {
    m_points.append(qpoint);
}

QPolygonF PolygonShape::getPoints() {
    return m_points;
}

void PolygonShape::setShapeData(const ShapeData_t& shape_data) {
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
    QPointF delta = endPoint - startPoint;
    // AI generated and adapted code
    if (m_points.isEmpty())
        return;

    // 1. Calculate enlarge amounts from delta
    qreal topEnlarge    = -delta.y(); // Moving UP (-y) ENLARGES top
    qreal bottomEnlarge =  delta.y(); // Moving DOWN (+y) ENLARGES bottom
    qreal leftEnlarge   = -delta.x(); // Moving LEFT (-x) ENLARGES left
    qreal rightEnlarge  =  delta.x(); // Moving RIGHT (+x) ENLARGES right

    // 2. Get original framing bounding rectangle
    QRectF origRect = m_points.boundingRect();
    if (origRect.width() <= 0 || origRect.height() <= 0)
        return;

    // 3. Construct new target bounding rectangle based on active handle
    QRectF newRect = origRect;

    switch (hp) {
        case HandlePosition::TopCenter:
            newRect.setTop(origRect.top() - topEnlarge);
            break;
        case HandlePosition::BottomCenter:
            newRect.setBottom(origRect.bottom() + bottomEnlarge);
            break;
        case HandlePosition::LeftCenter:
            newRect.setLeft(origRect.left() - leftEnlarge);
            break;
        case HandlePosition::RightCenter:
            newRect.setRight(origRect.right() + rightEnlarge);
            break;
        default:
            return;
    }

    // Guard against flipping or zero size (minimum size threshold)
    constexpr qreal minSize = 10.0;
    if (newRect.width() < minSize || newRect.height() < minSize) {
        return;
    }

    // 4. Remap each vertex of the polygon to the new bounding rectangle
    QPolygonF initialPoly = m_points;
    m_points.clear();
    m_points.reserve(m_points.size());

    for (const QPointF& pt : initialPoly) {
        // Calculate normalized position (0.0 to 1.0) inside old bounding rect
        qreal normX = (pt.x() - origRect.left()) / origRect.width();
        qreal normY = (pt.y() - origRect.top()) / origRect.height();
        // Map normalized position to new bounding rect
        qreal newX = newRect.left() + normX * newRect.width();
        qreal newY = newRect.top() + normY * newRect.height();
        m_points.append(QPointF(newX, newY));
    }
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
    // AI generated and adapted code
    if (m_points.isEmpty()) 
        return HandlePosition::None;

    QRectF frameRect = m_points.boundingRect();
    const QPointF topCenter(frameRect.center().x(), frameRect.top());
    const QPointF rightCenter(frameRect.right(), frameRect.center().y());
    const QPointF bottomCenter(frameRect.center().x(), frameRect.bottom());
    const QPointF leftCenter(frameRect.left(), frameRect.center().y());

    // Optional padding (in pixels) to make small handles easier to hit/click
    const qreal total_size = handle_size + (hit_padding * 2.0);
    auto makeHitRect = [total_size](const QPointF& center) {
        return QRectF(
            center.x() - total_size / 2.0,
            center.y() - total_size / 2.0,
            total_size,
            total_size
        );
    };

    if (makeHitRect(topCenter).contains(pt))
        return HandlePosition::TopCenter;
    else if (makeHitRect(rightCenter).contains(pt))
        return HandlePosition::RightCenter;
    else if (makeHitRect(bottomCenter).contains(pt))
        return HandlePosition::BottomCenter;
    else if (makeHitRect(leftCenter).contains(pt))
        return HandlePosition::LeftCenter;
    else
        return HandlePosition::None;
}

// ========================== ARC SHAPE ==========================
ArcShape::ArcShape(const QPen &pen, const QBrush& brush)
    : Shape(pen, brush) {
}

void ArcShape::drawHandle(QPainter& painter, const QPointF& pt, const QString& label, bool isDragging) const {
    painter.save();
    double m_handleRadius = 7.0;
    QColor fill = isDragging ? QColor(255, 120, 0) : QColor(30, 144, 255);
    painter.setBrush(fill);
    painter.setPen(QPen(Qt::white, 2));
    painter.drawEllipse(pt, m_handleRadius, m_handleRadius);
    painter.setPen(Qt::black);
    //painter.drawText(pt + QPointF(10, 5), label);
    painter.restore();
}

std::unique_ptr<Shape> ArcShape::clone() const {
    return std::make_unique<ArcShape>(*this);
}

void ArcShape::drawArc(QPainter &painter, const QPen& pencil, DrawingMode dm) const {
    // AI generated and adapted
    painter.save();
    m_chordLine = QLineF(m_startPoint, m_endPoint);
    m_d = m_chordLine.length();

    if (qFuzzyIsNull(m_d)) {
        drawHandle(painter, m_startPoint, "Start / End", false);
        return;
    }

    // Calculate Midpoint of chord
    m_chordMid = m_chordLine.center();
    // Fixed height = 1/2 of distance
    m_h = m_d / 2.0;
    // Calculate perpendicular normal vector pointing "upward" relative to the line
    QPointF m_dir = (m_endPoint - m_startPoint) / m_d;
    m_normal = QPointF(-m_dir.y(), m_dir.x()); // 90 degree CCW rotation
    // Apex point of the arc
    m_pMid = m_chordMid + m_normal * m_h;

    m_R = (m_h / 2.0) + (m_d * m_d) / (8.0 * m_h); // Equals 0.625 * d
    // Center of Circle (offset from chord midpoint along normal)
    m_center = m_chordMid + m_normal * (m_h - m_R);
    // Angles in degrees (converting top-left origin Y to standard math coordinates)
    m_aStart = qRadiansToDegrees(qAtan2(-(m_startPoint.y() - m_center.y()), m_startPoint.x() - m_center.x()));
    m_aMid   = qRadiansToDegrees(qAtan2(-(m_pMid.y() - m_center.y()), m_pMid.x() - m_center.x()));
    m_aEnd   = qRadiansToDegrees(qAtan2(-(m_endPoint.y() - m_center.y()), m_endPoint.x() - m_center.x()));
    // Calculate sweep angle directing through the apex point
    double sweep = m_aEnd - m_aStart;
    if (sweep < 0) sweep += 360.0;
    double midSweep = m_aMid - m_aStart;
    if (midSweep < 0) midSweep += 360.0;
    if (midSweep > sweep) {
        sweep -= 360.0;
    }
    // 7. Render Arc
    QRectF bounds(m_center.x() - m_R, m_center.y() - m_R, 2 * m_R, 2 * m_R);
    painter.setPen(pencil);
    painter.setBrush(Qt::NoBrush);
    painter.drawArc(bounds, qRound(m_aStart * 16.0), qRound(sweep * 16.0));
    if(dm == DrawingMode::Preview) {
        // Render Chord baseline (dashed guide line)
        painter.setPen(QPen(QColor(Qt::gray), 1, Qt::DashLine));
        painter.drawLine(m_startPoint, m_endPoint);
        // Render Draggable End Handles
        drawHandle(painter, m_startPoint, "Start", false);
        drawHandle(painter, m_endPoint, "End", true);
    }
    painter.restore();
}

void ArcShape::draw(QPainter &painter) const {
    painter.save();
    painter.setPen(m_pen);
    painter.setBrush(m_brush);
    drawArc(painter, m_pen, DrawingMode::Final);
    painter.restore();
}

void ArcShape::draw(QPainter &painter, const ShapeData_t& shape_data) const {
    // working assumption
    assert(shape_data.start.has_value());
    assert(shape_data.end.has_value());

    painter.save();
    painter.setPen(shape_data.pencil);
    painter.setBrush(shape_data.brush);
    m_startPoint = *shape_data.start;
    m_endPoint = *shape_data.end;
    drawArc(painter, shape_data.pencil, DrawingMode::Preview);
    painter.restore();
}

void ArcShape::drawSelect(QPainter &painter, const w_wo_hooks draw_hooks) const {
    painter.save();
    painter.setPen(m_shape_select_pencil);
    drawArc(painter, m_shape_select_pencil, DrawingMode::Preview);
    painter.restore();
}

ShapeType ArcShape::type() const { 
    return ShapeType::Arc;
}

void ArcShape::serialize(QDataStream &out) const {
    out << m_pen << m_brush << m_startPoint << m_endPoint;
}

void ArcShape::deserialize(QDataStream &in) {
    in >> m_pen >> m_brush >> m_startPoint >> m_endPoint;
}

bool ArcShape::contains(const QPointF &pt) const {
    double tolerance = 6.0;

    // Degenerate case: Start and End are the same point
    if (qFuzzyIsNull(m_d)) {
        return QLineF(pt, m_startPoint).length() <= tolerance;
    }

    // 2. Distance Check: Is point near the circumference?
    double distToCenter = QLineF(pt, m_center).length();
    if (std::abs(distToCenter - m_R) > tolerance) {
        return false; // Point is too far from the circular arc line
    }

    // Normalize angles to [0, 360)
    auto normalize = [](double angle) {
        angle = std::fmod(angle, 360.0);
        return (angle < 0) ? angle + 360.0 : angle;
    };

    double sweep = m_aEnd - m_aStart;
    if (sweep < 0) sweep += 360.0;

    double midSweep = m_aMid - m_aStart;
    if (midSweep < 0) midSweep += 360.0;

    if (midSweep > sweep) {
        sweep -= 360.0;
    }

    // Calculate click angle relative to start angle
    double clickAngle = qRadiansToDegrees(qAtan2(-(pt.y() - m_center.y()), pt.x() - m_center.x()));
    double relativeClick = normalize(clickAngle - m_aStart);

    // If sweep is positive (CCW), relative angle must be between 0 and sweep
    // If sweep is negative (CW), relative angle normalized must be between 360 + sweep and 360
    if (sweep >= 0) {
        return relativeClick <= sweep;
    } else {
        return relativeClick >= (360.0 + sweep);
    }
}

void ArcShape::addPoint(const QPointF& qpoint) {
}

QPolygonF ArcShape::getPoints() {
    /*
        AI generated method
        Turn the Arc shape into a polygon
    */
    QPolygonF poly;
    uint32_t segments = 32;

    QLineF chordLine(m_startPoint, m_endPoint);
    double d = chordLine.length();

    // Degenerate case: single point
    if (qFuzzyIsNull(d)) {
        poly << m_startPoint;
        return poly;
    }

    // 1. Recompute Circle Geometry (matching drawArc)
    QPointF chordMid = chordLine.center();
    double h = d / 2.0;

    QPointF dir = (m_endPoint - m_startPoint) / d;
    QPointF normal(-dir.y(), dir.x()); // 90 degree CCW rotation

    QPointF pMid = chordMid + normal * h;
    double R = (h / 2.0) + (d * d) / (8.0 * h); // Equals 0.625 * d
    QPointF center = chordMid + normal * (h - R);

    // 2. Compute Angles (converted to radians for qCos/qSin)
    double aStartRad = qAtan2(-(m_startPoint.y() - center.y()), m_startPoint.x() - center.x());
    double aMidRad   = qAtan2(-(pMid.y() - center.y()), pMid.x() - center.x());
    double aEndRad   = qAtan2(-(m_endPoint.y() - center.y()), m_endPoint.x() - center.x());

    double aStartDeg = qRadiansToDegrees(aStartRad);
    double aMidDeg   = qRadiansToDegrees(aMidRad);
    double aEndDeg   = qRadiansToDegrees(aEndRad);

    double sweepDeg = aEndDeg - aStartDeg;
    if (sweepDeg < 0) sweepDeg += 360.0;

    double midSweepDeg = aMidDeg - aStartDeg;
    if (midSweepDeg < 0) midSweepDeg += 360.0;

    if (midSweepDeg > sweepDeg) {
        sweepDeg -= 360.0;
    }

    // Convert back to radians for sampling steps
    double startRad = qDegreesToRadians(aStartDeg);
    double sweepRad = qDegreesToRadians(sweepDeg);

    // Ensure at least 2 segments
    segments = std::max<unsigned>(2, segments);

    // 3. Sample Points Along the Arc
    poly.reserve(segments + 1);

    for (int i = 0; i <= segments; ++i) {
        double t = static_cast<double>(i) / segments; // Interpolation factor [0.0, 1.0]
        double currentAngleRad = startRad + t * sweepRad;

        // Note: Y is inverted (- R * qSin) to match Qt screen coordinates
        double x = center.x() + R * qCos(currentAngleRad);
        double y = center.y() - R * qSin(currentAngleRad);

        poly.append(QPointF(x, y));
    }

    // Explicitly lock exact endpoints to prevent floating point drift
    if (!poly.isEmpty()) {
        poly.first() = m_startPoint;
        poly.last()  = m_endPoint;
    }

    return poly;
}

void ArcShape::setShapeData(const ShapeData_t& shape_data) {
}

void ArcShape::setDrawingProperties(const drawing_properties_t& data) {
    if (data.line_color.has_value())
        m_pen.setColor(data.line_color.value());
    else if (data.pen_style.has_value())
        m_pen.setStyle(data.pen_style.value());
    else if (data.pen_width.has_value())
        m_pen.setWidth(data.pen_width.value());
}  

void ArcShape::moveRelative(const QPointF &delta) {
    m_startPoint += delta;
    m_endPoint += delta;
}

void ArcShape::resizeShape(const QPointF& startPoint, const QPointF& endPoint, const HandlePosition hp) {
    QPointF delta = endPoint - startPoint;
    if (hp == HandlePosition::StartPoint)
        m_startPoint += delta;
    else if (hp == HandlePosition::EndPoint)
        m_endPoint += delta;
    else
        qDebug() << __FUNCTION__ << " Unknown handle..";
}

void ArcShape::zoomInOut(const qreal& factor) {
    // m_centerPoint computed in contains() method
    m_startPoint = m_center + (m_startPoint - m_center) * factor;
    // Scale end point relative to centerPoint
    m_endPoint = m_center + (m_endPoint - m_center) * factor;
}

HandlePosition ArcShape::hookTest(const QPointF& clickPos) const {
    // AI generated and adapted code
    qreal tollerance = QApplication::startDragDistance() * 1.5;
    qreal maxDistSquared = tollerance * tollerance;
    // Helper lambda for squared distance: dx^2 + dy^2
    auto distSquared = [](const QPointF& a, const QPointF& b) -> qreal {
        qreal dx = a.x() - b.x();
        qreal dy = a.y() - b.y();
        return dx * dx + dy * dy;
    };
    // Check StartPoint (p1)
    if (distSquared(clickPos, m_startPoint) <= maxDistSquared) {
        return HandlePosition::StartPoint;
    }
    // Check EndPoint (p2)
    if (distSquared(clickPos, m_endPoint) <= maxDistSquared) {
        return HandlePosition::EndPoint;
    }
    // Optional: Check Apex / Mid-height point (pHeight)
    //if (distSquared(clickPos, m_Apex) <= maxDistSquared) {
    //    return HandlePosition::ApexPoint;
    //}
   return HandlePosition::None;
}

// ========================== TEXT SHAPE ==========================
TextShape::TextShape(const QPen &pen) :
    Shape(pen, Qt::NoBrush) {
    m_font = QFont("Arial", 15, true);
    m_rotation_angle = 0.0;
    m_color = pen.color();
}

void TextShape::draw(QPainter &painter) const {
    painter.save();
    QPointF pivot = m_rect.center();
    painter.translate(pivot);
    painter.rotate(m_rotation_angle);
    painter.translate(-pivot);
    painter.setPen(m_color);
    painter.setFont(m_font); // Apply the stored font
    painter.drawText(m_rect, Qt::AlignLeft | Qt::AlignTop | static_cast<int>(Qt::TextWordWrap), m_text);
    painter.restore();
}

void TextShape::draw(QPainter &painter, const ShapeData_t& shape_data) const {
    painter.save();
    QPointF pivot = m_rect.center();
    painter.translate(pivot);
    painter.rotate(m_rotation_angle);
    painter.translate(-pivot);
    painter.setFont(m_font); // Apply the stored font
    painter.setPen(shape_data.pencil);
    painter.drawText(m_rect, Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap, m_text);
    painter.restore();
}

void TextShape::drawSelect(QPainter &painter, const w_wo_hooks draw_hooks) const {

    painter.save();
    QPointF pivot = m_rect.center();
    painter.translate(pivot);
    painter.rotate(m_rotation_angle);
    painter.translate(-pivot);

    // draw the text first
    painter.setPen(m_shape_select_pencil);
    painter.setFont(m_font);
    // draw the box framing the text
    if (draw_hooks == w_wo_hooks::w_hooks)
        painter.drawRect(m_rect);
    painter.drawText(m_rect, Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap, m_text);

    if (draw_hooks== w_wo_hooks::w_hooks) {
        //Draw the two small ellipses at the middle of the Left and Right sides
        double handleRadius = 4.0; // Radius of the circle (8x8 pixels total size)
        // Calculate center coordinates
        QPointF leftCenter(m_rect.left(), m_rect.center().y());
        QPointF rightCenter(m_rect.right(), m_rect.center().y());
        // Style for the handle circles (e.g., white fill with a blue border)
        painter.setBrush(Qt::white);
        painter.setPen(QPen(Qt::blue, 1.5));
        // Draw Left Ellipse
        QRectF leftEllipseRect(leftCenter.x() - handleRadius, leftCenter.y() - handleRadius, 
                            handleRadius * 2.0, handleRadius * 2.0);
        painter.drawEllipse(leftEllipseRect);
        // Draw Right Ellipse
        QRectF rightEllipseRect(rightCenter.x() - handleRadius, rightCenter.y() - handleRadius, 
                                handleRadius * 2.0, handleRadius * 2.0);
        painter.drawEllipse(rightEllipseRect);
    }
    painter.restore();
}

std::unique_ptr<Shape> TextShape::clone() const {
    return std::make_unique<TextShape>(*this);
}

ShapeType TextShape::type() const {
    return ShapeType::Text;
}

void TextShape::serialize(QDataStream &out) const {
    out << m_rect << m_text << m_color << m_font << false << m_rotation_angle;
}

void TextShape::deserialize(QDataStream &in) {
    bool foo;
    in >> m_rect >> m_text >> m_color >> m_font >> foo >> m_rotation_angle;
}

bool TextShape::contains(const QPointF &point) const{
    return m_rect.contains(point);
}

void TextShape::addPoint(const QPointF& p) {
}

QPolygonF TextShape::getPoints() {
    return QPolygonF(m_rect);
}

void TextShape::setShapeData(const ShapeData_t& shape_data) {
    // working assumption
    // assert(shape_data.start.has_value());
    // assert(shape_data.end.has_value());
    // TODO, add QText to shape_data
}

void TextShape::setDrawingProperties(const drawing_properties_t& data) {
    if (data.line_color.has_value()) {
        m_color = data.line_color.value();
    }
    else if (data.font.has_value()) {
        m_font = data.font.value();
        QFontMetricsF fontMetrics(m_font);
        QSizeF textSize = fontMetrics.size(Qt::TextSingleLine, m_text);
        m_rect.setSize(textSize);
    }
    else
        qDebug() << "text shape, unknown parameter";
}

void TextShape::moveRelative(const QPointF &delta) {
    m_rect.setTopLeft( m_rect.topLeft() + delta);
    m_rect.setBottomRight( m_rect.bottomRight() + delta);
    m_rect = m_rect.normalized();
}

void TextShape::resizeShape(const QPointF& startPoint, const QPointF& endPoint, const HandlePosition hp) {

    QPointF center = m_rect.center();
    QPointF start =  startPoint - center;
    QPointF current = endPoint - center;
    double deltaDegrees = computeRotationAngle(start, current);
    setRotationAngle(deltaDegrees);
}

void TextShape::zoomInOut(const qreal& factor) {
    int newSize = qRound(m_font.pointSize() * factor);
    m_font.setPointSize(qMax(1, newSize));
    // resize the text box rectangle taking inot account the font size
    QFontMetricsF fontMetrics(m_font);
    QSizeF textSize = fontMetrics.size(Qt::TextSingleLine, m_text);
    // Update the rect with the new calculated width and height
    m_rect.setSize(textSize);
}

HandlePosition TextShape::hookTest(const QPointF& pt) const {
    // AI generated and adapted
    // 1. Define tolerance (e.g., handleRadius + a few extra pixels for easier clicking)
    qreal handleRadius = 4.0;
    qreal tolerance = handleRadius + 3.0; // Adjust as needed
    qreal maxDistanceSquared = tolerance * tolerance;
    // 2. Replicate the rotation/translation matrix used in draw()
    QPointF pivot = m_rect.center();
    QTransform transform;
    transform.translate(pivot.x(), pivot.y());
    transform.rotate(m_rotation_angle);
    transform.translate(-pivot.x(), -pivot.y());
    // 3. Invert the transform to map world coordinates (pt) -> local shape coordinates
    bool invertible = false;
    QTransform invertedTransform = transform.inverted(&invertible);
    if (!invertible) {
        return HandlePosition::None;
    }
    QPointF localPt = invertedTransform.map(pt);
    // 4. Helper lambda for squared distance calculation (matching your LineShape style)
    auto distanceSquared = [](const QPointF& p1, const QPointF& p2) -> qreal {
        qreal dx = p1.x() - p2.x();
        qreal dy = p1.y() - p2.y();
        return dx * dx + dy * dy;
    };
    // 5. Calculate local center coordinates of the Left and Right ellipses (same as draw())
    QPointF leftCenter(m_rect.left(), m_rect.center().y());
    QPointF rightCenter(m_rect.right(), m_rect.center().y());
    // 6. Check Left Handle
    if (distanceSquared(localPt, leftCenter) <= maxDistanceSquared) {
        return HandlePosition::StartPoint;
    }
    // 7. Check Right Handle
    if (distanceSquared(localPt, rightCenter) <= maxDistanceSquared) {
        return HandlePosition::EndPoint;
    }
    return HandlePosition::None;
}

QRectF TextShape::getHandleRect(const QPointF& center) const {
    return QRectF(center.x() - handle_size / 2.0,
        center.y() - handle_size / 2.0,
        handle_size,
        handle_size);
}

void TextShape::setRotationAngle(const double& rotation_angle) {
    m_rotation_angle += rotation_angle;
    if (m_rotation_angle >= 360.0)
        m_rotation_angle -= 360.0;
    else if (m_rotation_angle < 0.0)
        m_rotation_angle += 360.0;
}
