#include "shapes.h"
#include "helper.h"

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
    if (draw_hooks == w_wo_hooks::w_hooks) {
        painter.drawRect(m_rect);
    }
    painter.drawText(m_rect, Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap, m_text);

    if (draw_hooks == w_wo_hooks::w_hooks) {
        const double handleRadius = 5.0;
        const double gap = 5.0;

        // --- Rotation circle ----
        // Radius = distance from the center to a corner (half the diagonal)
        const double rotRadius = std::hypot(m_rect.width(), m_rect.height()) / 2.0;

        QPen circlePen(Qt::blue, 1.5, Qt::DashLine);
        circlePen.setCosmetic(true);          // stays 1 px regardless of zoom
        painter.setPen(circlePen);
        painter.setBrush(Qt::NoBrush);        // outline only
        painter.drawEllipse(pivot, rotRadius, rotRadius);

        // --- Hooks ---
        QPointF leftCenter(m_rect.left()  - gap - handleRadius, m_rect.center().y());
        QPointF rightCenter(m_rect.right() + gap + handleRadius, m_rect.center().y());

        QPen hookPen(Qt::red, 1.5, Qt::SolidLine);
        painter.setBrush(Qt::red);
        painter.setPen(hookPen);
        painter.drawEllipse(leftCenter, handleRadius, handleRadius);
        painter.drawEllipse(rightCenter, handleRadius, handleRadius);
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

    constexpr qreal kHookRadius    = 5.0;  // must match draw()
    constexpr qreal kHookGap       = 5.0;  // gap between rect edge and ellipse edge
    constexpr qreal kHookTolerance = 4.0;  // extra pixels to make clicking easier

    const qreal hitRadius = kHookRadius + kHookTolerance;
    const qreal maxDistanceSquared = hitRadius * hitRadius;

    // Replicate the rotation matrix used in draw()
    const QPointF pivot = m_rect.center();
    QTransform transform;
    transform.translate(pivot.x(), pivot.y());
    transform.rotate(m_rotation_angle);
    transform.translate(-pivot.x(), -pivot.y());

    // World -> local shape coordinates
    bool invertible = false;
    const QTransform inverted = transform.inverted(&invertible);
    if (!invertible) {
        return HandlePosition::None;
    }
    const QPointF localPt = inverted.map(pt);

    auto distanceSquared = [](const QPointF& p1, const QPointF& p2) -> qreal {
        const qreal dx = p1.x() - p2.x();
        const qreal dy = p1.y() - p2.y();
        return dx * dx + dy * dy;
    };

    // Same centers as draw(): pushed outward by gap + radius
    const qreal offset = kHookGap + kHookRadius;
    const QPointF leftCenter (m_rect.left()  - offset, m_rect.center().y());
    const QPointF rightCenter(m_rect.right() + offset, m_rect.center().y());

    if (distanceSquared(localPt, leftCenter) <= maxDistanceSquared) {
        return HandlePosition::StartPoint;
    }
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
