#include "shapes.h"
#include "helper.h"

// ========================== ARC SHAPE ==========================

namespace {
    constexpr qreal kHookRadius    = 5.0;  // circle radius (matches draw)
    constexpr qreal kHookGap       = 4.0;  // gap between line end and circle edge
    constexpr qreal kHookTolerance = 3.0;  // extra pixels to make clicking easier
}

ArcShape::ArcShape(const QPen &pen, const QBrush& brush)
    : Shape(pen, brush), m_sweep(180.0) {
}

void ArcShape::drawCircleHandle(QPainter& painter, const QPointF& pt, const QColor& color, const QString& label) const {
    painter.setBrush(color);
    painter.setPen(QPen(Qt::white, 2.5));
    painter.drawEllipse(pt, handle_size, handle_size);
}

void ArcShape::drawRectHandle(QPainter& painter, const QPointF& pt, const QColor& color, const QString& label) const {   
    painter.setBrush(color);
    painter.setPen(QPen(Qt::white, 2.5));
    painter.drawRect(QRectF(pt, QSizeF(14, 14)));
}


std::unique_ptr<Shape> ArcShape::clone() const {
    return std::make_unique<ArcShape>(*this);
}

void ArcShape::drawArc(QPainter &painter, const QPen& pencil, DrawingMode dm) const {

    const QLineF chord(m_startPoint, m_endPoint);
    const qreal d = chord.length();

    if (qFuzzyIsNull(d)) {
        drawCircleHandle(painter, m_startPoint, Qt::black, "Start/End");
        return;
    }

    // get the arc center
    m_center = chord.center();
    QRectF bounds(0, 0, d, d);
    bounds.moveCenter(m_center);
    painter.setPen(pencil);
    painter.setBrush(Qt::NoBrush);
    // shortest step from the current value, so it doesn't jump at 0/360
    painter.drawArc(bounds, qRound(startAngle() * 16), qRound(m_sweep * 16));

    if (dm == DrawingMode::Drawing) {
        painter.setPen(QPen(Qt::gray, 1, Qt::DashLine));
        painter.drawLine(chord);
        drawCircleHandle(painter, m_startPoint, Qt::red, "Start");
        drawCircleHandle(painter, m_endPoint, Qt::red, "End");
        
    }
    else if (dm == DrawingMode::Preview) {
        // attach the hook point
        painter.setPen(QPen(Qt::gray, 1, Qt::DashLine));
        painter.drawLine(chord);
        drawCircleHandle(painter, m_startPoint, Qt::red, "Start");
        drawCircleHandle(painter, m_endPoint, Qt::red, "End");
        drawRectHandle(painter, hookPosition() - QPointF(7, 7), Qt::blue, "Hook");       
    }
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
    drawArc(painter, shape_data.pencil, DrawingMode::Drawing);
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
    out << m_pen << m_brush << m_startPoint << m_endPoint << m_sweep;
}

void ArcShape::deserialize(QDataStream &in) {
    in >> m_pen >> m_brush >> m_startPoint >> m_endPoint >> m_sweep;
}

bool ArcShape::contains(const QPointF &point) const {
    constexpr qreal tolerance = 5.0;
    const QLineF chord(m_startPoint, m_endPoint);
    const QPointF center = chord.center();
    const qreal radius = chord.length() / 2.0;

    // Degenerate arc: start and end points coincide
    if (qFuzzyIsNull(radius))
        return QLineF(m_startPoint, point).length() <= tolerance;

    const qreal arcStartAngle = startAngle();

    // 1. Is the point within tolerance of one of the arc's ends?
    const QPointF arcStart = center + QLineF::fromPolar(radius, arcStartAngle).p2();
    const QPointF arcEnd = center + QLineF::fromPolar(radius, arcStartAngle + m_sweep).p2();

    if (QLineF(arcStart, point).length() <= tolerance ||
        QLineF(arcEnd, point).length() <= tolerance)
        return true;

    // 2. Is it close enough to the circle?
    const QLineF ray(center, point);
    if (std::abs(ray.length() - radius) > tolerance)
        return false;

    // 3. Is its angle inside the sweep?
    qreal delta = std::fmod(ray.angle() - arcStartAngle, 360.0);
    if (delta < 0)
        delta += 360.0;                    // 0..360, counter-clockwise from start

    if (m_sweep < 0 && delta > 0)
        delta = 360.0 - delta;             // measure clockwise instead

    return delta <= std::abs(m_sweep);
}

void ArcShape::addPoint(const QPointF& qpoint) {
}

QPolygonF ArcShape::getPoints() {
    /*
        AI generated method
        Turn the Arc shape into a polygon
    */
    constexpr int segments = 48;
    QPolygonF points;
    const QLineF chord(m_startPoint, m_endPoint);
    const qreal d = chord.length();

    if (qFuzzyIsNull(d))
        return points;                      // nothing to approximate

    // Same geometry as drawArc()
    const QPointF center = chord.center();
    const qreal radius = d / 2.0;
    const qreal arcStartAngle = startAngle();   // includes m_startOffset
    const qreal step = m_sweep / segments;      // negative sweep goes clockwise

    points.reserve(segments + 1);
    for (int i = 0; i <= segments; ++i) {       // 49 points, 48 segments
        const qreal angle = arcStartAngle + i * step;
        points << center + QLineF::fromPolar(radius, angle).p2();
    }

    return points;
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

qreal ArcShape::startAngle() const
{
    const QPointF center = QLineF(m_startPoint, m_endPoint).center();
    return QLineF(center, m_startPoint).angle();
}

void ArcShape::resizeShape(const QPointF& startPoint, const QPointF& endPoint, const HandlePosition hp) {
    qDebug() << "resize shape, handle " << getHandleName(hp) <<  "sweep angle" << m_sweep << "start point" << startPoint << "endPoint" << endPoint;
    QPointF delta = endPoint - startPoint;
    if (hp == HandlePosition::StartPoint)
        m_startPoint += delta;
    else if (hp == HandlePosition::EndPoint)
        m_endPoint += delta;
    else if (hp == HandlePosition::ArcHook) {
        m_center = QLineF(m_startPoint, m_endPoint).center();
        const qreal mouse = QLineF(m_center, endPoint).angle();
        const qreal current = startAngle() + m_sweep;
        const qreal change = std::remainder(mouse - current, 360.0);
        m_sweep = qBound(-360.0, m_sweep + change, 360.0);
        }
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
    // check the resize hook
    if (distSquared(clickPos, hookPosition()) <= maxDistSquared) {
       return HandlePosition::ArcHook;
    }
   return HandlePosition::None;
}

QPointF ArcShape::hookPosition() const
{
    const QLineF chord(m_startPoint, m_endPoint);
    const qreal radius = chord.length() / 2.0 + 22.0;   // 22 px outside the arc
    return chord.center() + QLineF::fromPolar(radius, startAngle() + m_sweep).p2();
}
