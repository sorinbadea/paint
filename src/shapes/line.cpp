#include "shapes.h"
#include "helper.h"

// ========================== LINE SHAPE ==========================
LineShape::LineShape(const QPointF &startPoint, const QPointF& endPoint, const QPen &pen, const QBrush& brush)
    : Shape(pen, brush), m_draw_circle(false) {
        m_line = QLineF(startPoint, endPoint);
        m_pen.setJoinStyle(Qt::MiterJoin); // for sharp corners
        m_pen.setMiterLimit(10);
    }

void LineShape::draw(QPainter &painter) const {
    painter.save();
    painter.setPen(m_pen);
    if (m_endpoint.endPoint.has_value())
        // line with an arrow tip
        drawLineWidhEndPoint(painter);
    else
        // simple line, no tip
        painter.drawLine(m_line);
    if (m_endpoint.basePoint.has_value())
        drawBaseEndPoint(painter);
    painter.restore();
}

void LineShape::draw(QPainter &painter, const ShapeData_t& shape_data) {
    // working assumption
    assert(shape_data.start.has_value());
    assert(shape_data.end.has_value());
    painter.save();
    QLineF line(*shape_data.start, *shape_data.end);
    painter.setPen(shape_data.pencil);
    painter.drawLine(line);
    painter.restore();
}

void LineShape::drawSelect(QPainter &painter, const ShapeCtx sc) const {
    painter.save();
    painter.setPen(m_shape_select_pencil);
    // draw base point and line tip
    if (m_endpoint.endPoint.has_value())
        drawLineWidhEndPoint(painter);
    else
        painter.drawLine(m_line);
    if (m_endpoint.basePoint.has_value()) {
        drawBaseEndPoint(painter);
    }
    if (m_draw_circle) {
        const QPointF pivot = m_line.center();   // midpoint of the line
        // --- Rotation circle --- //
        const qreal radius = m_line.length()/2.0 + Parameters::hookGap;
        drawRotationPreview(painter, pivot, radius, m_circle_pen);
    }

    if(sc == ShapeCtx::Selected) {
        // rectangle resize hooks
        drawCircleHandle(painter, hookCenter(HandlePosition::StartPoint), Qt::red, "Start");
        drawCircleHandle(painter, hookCenter(HandlePosition::EndPoint), Qt::red, "Start");
        // rotation hook
        const qreal half = Parameters::rotation_handle / 2.0;
        drawRectHandle(painter, rotationHandlerPoint() - QPointF(half, half), Qt::blue);
    }
    painter.restore();
}

QPointF LineShape::rotationHandlerPoint() const {
    if (m_line.length() == 0.0)
        return m_line.p2();                       // degenerate line: no direction
    QLineF ext(m_line.p1(), m_line.p2());         // direction p1 -> p2
    ext.setLength(ext.length() + Parameters::hookGap);
    ext.setLength(ext.length() + 22.0);           // 22 px past p2
    return ext.p2();
}

void LineShape::drawLineWidhEndPoint(QPainter &painter) const {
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
        // Fill the arrowhead with the current pen color
        painter.setBrush(painter.pen().color());
    else if (m_endpoint.endPoint == ArrowEndPoint::EmptyArrow)
        // No fill
        painter.setBrush(Qt::white);
    // draw the line tio, (an arrow))
    painter.drawPolygon(arrowHead);
    // draw the new line
    painter.drawLine(shortened);
    painter.restore();
}

void LineShape::drawBaseEndPoint(QPainter &painter) const {
    // Save the current painter state
    painter.save();
    // Move origin to p2 and rotate to match the line angle
    painter.translate(m_line.p2());
    painter.rotate(m_line.angle());
    qreal rectLength, rectWidth;
    rectLength = rectWidth = m_pen.width()* 2.3;
    // Center the rectangle on the point (p2):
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

bool LineShape::contains(const QPointF &point) const {
    const QPointF a  = m_line.p1();
    const QPointF ab = m_line.p2() - a;
    const qreal len2 = QPointF::dotProduct(ab, ab);
    // Projection of the point onto the segment, clamped to [0, 1]
    qreal t = 0.0;
    if (len2 > 0.0)
        t = qBound(qreal(0.0), QPointF::dotProduct(point - a, ab) / len2, qreal(1.0));
    const QPointF d = point - (a + t * ab);   // vector to the closest point on the segment
    const qreal tol = Parameters::select_tolerance + m_pen.widthF();
    // Compare squared distances to avoid a sqrt
    return QPointF::dotProduct(d, d) <= tol * tol;
}

void LineShape::addPoint(const QPointF& p) {
    Q_UNUSED(p);
}

QPolygonF LineShape::getPoints() {
    return QPolygonF({m_line.p1(), m_line.p2()});
}

void LineShape::setShapeData(const ShapeData_t& shape_data) {
    // working assumption
    assert(shape_data.start.has_value());
    assert(shape_data.end.has_value());
    m_line.setP1(shape_data.start.value());
    m_line.setP2(shape_data.end.value());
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
    else if (data.endpoint->endPoint == std::nullopt)
        m_endpoint.endPoint = std::nullopt;
    else if (data.endpoint->basePoint == std::nullopt)
        m_endpoint.basePoint = std::nullopt;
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
        case HandlePosition::RotationHook: {
            const QPointF c = m_line.center();
            const qreal a0 = std::atan2(startPoint.y() - c.y(), startPoint.x() - c.x());
            const qreal a1 = std::atan2(endPoint.y()   - c.y(), endPoint.x()   - c.x());
            const qreal deltaDeg = qRadiansToDegrees(a1 - a0);

            QTransform t;
            t.translate(c.x(), c.y());
            t.rotate(deltaDeg);                       // clockwise on screen, same as the painter
            t.translate(-c.x(), -c.y());

            m_line = QLineF(t.map(m_line.p1()), t.map(m_line.p2()));   // length unchanged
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

HandlePosition LineShape::hookTest(const QPointF& clickPos) const
{
    //AI generated
    const qreal tolerance = QApplication::startDragDistance() * 1.5;
    const qreal maxDistSquared = tolerance * tolerance;

    auto distSquared = [](const QPointF& a, const QPointF& b) -> qreal {
        const qreal dx = a.x() - b.x();
        const qreal dy = a.y() - b.y();
        return dx * dx + dy * dy;
    };

    const qreal dStart    = distSquared(clickPos, m_line.p1());
    const qreal dEnd      = distSquared(clickPos, m_line.p2());
    const qreal dRotation = distSquared(clickPos, rotationHandlerPoint());

    // Pick the closest handle among those within range
    HandlePosition best = HandlePosition::None;
    qreal bestDist = maxDistSquared;

    if (dStart <= bestDist) {
        best = HandlePosition::StartPoint;
        bestDist = dStart;
    }
    if (dEnd <= bestDist) {
        best = HandlePosition::EndPoint;
        bestDist = dEnd;
    }
    if (dRotation <= bestDist) {
        best = HandlePosition::RotationHook;
        bestDist = dRotation;
    }
    return best;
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
    ext.setLength(ext.length() + Parameters::hookRadius + Parameters::hookGap);
    return ext.p2();
}

void LineShape::setRotationHook(const bool is_selected) {
    m_draw_circle = is_selected;
}

