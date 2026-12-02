
#include "shapes.h"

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
