#include "shapes.h"

// ========================== LINE SHAPE ==========================

namespace {
    constexpr qreal kHookRadius    = 5.0;  // circle radius (matches draw)
    constexpr qreal kHookGap       = 4.0;  // gap between line end and circle edge
    constexpr qreal kHookTolerance = 3.0;  // extra pixels to make clicking easier
}

LineShape::LineShape(const QLineF &line, const QPen &pen, const QBrush& brush)
    : Shape(pen, brush), m_line(line) {
        m_pen.setJoinStyle(Qt::MiterJoin); // for sharp corners
        m_pen.setMiterLimit(10);
    }

QPointF LineShape::hookCenter(HandlePosition hp) const {
    // Unit direction from the far end toward the end we extend past
    QLineF ext = (hp == HandlePosition::StartPoint)
        ? QLineF(m_line.p2(), m_line.p1())
        : QLineF(m_line.p1(), m_line.p2());

    if (ext.length() == 0.0) {
        // Degenerate line: no direction, fall back to the point itself
        return ext.p2();
    }
    ext.setLength(ext.length() + kHookRadius + kHookGap);
    return ext.p2();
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

        const QPointF pivot = m_line.center();   // midpoint of the line
        // --- Rotation circle ---
        const qreal rotRadius = m_line.length() / 2.0 + kHookGap + kHookRadius;
        QPen circlePen(Qt::blue, 1.0, Qt::DashLine);
        circlePen.setCosmetic(true);             // stays 1 px at any zoom
        painter.setPen(circlePen);
        painter.setBrush(Qt::NoBrush);           // outline only, don't fill
        painter.drawEllipse(pivot, rotRadius, rotRadius);

        // elipse shape hooks
        painter.setPen(m_hook_pen);
        painter.setBrush(m_hook_brush);
        painter.drawEllipse(hookCenter(HandlePosition::StartPoint), kHookRadius, kHookRadius);
        painter.drawEllipse(hookCenter(HandlePosition::EndPoint),   kHookRadius, kHookRadius);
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
    const qreal hitRadius = kHookRadius + kHookTolerance;
    const qreal maxDistanceSquared = hitRadius * hitRadius;

    auto distanceSquared = [](const QPointF& a, const QPointF& b) -> qreal {
        const qreal dx = a.x() - b.x();
        const qreal dy = a.y() - b.y();
        return dx * dx + dy * dy;
    };

    // Pick the closest circle if both are in range (very short lines)
    const qreal d1 = distanceSquared(pt, hookCenter(HandlePosition::StartPoint));
    const qreal d2 = distanceSquared(pt, hookCenter(HandlePosition::EndPoint));

    if (d1 <= maxDistanceSquared && d1 <= d2) return HandlePosition::StartPoint;
    if (d2 <= maxDistanceSquared)             return HandlePosition::EndPoint;
    return HandlePosition::None;
}


