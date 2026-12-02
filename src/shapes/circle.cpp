#include "shapes.h"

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