#include "shapes.h"
#include "helper.h"

// ========================== TEXT SHAPE ==========================
TextShape::TextShape(const QPen &pen) :
    Shape(pen, Qt::NoBrush) {
    m_font = QFont("Arial", 15, true);
    m_rotation_angle = 0.0;
    m_color = pen.color();
    m_draw_circle = false;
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

void TextShape::draw(QPainter &painter, const ShapeData_t& shape_data) {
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

void TextShape::drawSelect(QPainter &painter, const ShapeCase sc) const {
    painter.save();
    QPointF pivot = m_rect.center();
    painter.translate(pivot);
    painter.rotate(m_rotation_angle);
    painter.translate(-pivot);

    // draw the text first
    painter.setPen(m_shape_select_pencil);
    painter.setFont(m_font);
    painter.drawText(m_rect, Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap, m_text);

    if (sc == ShapeCase::Selected) {
        // draw rotation hook
        QPointF point = QPointF(m_rect.right() + Parameters::hookGap, m_rect.top() - Parameters::hookGap);
        drawRectHandle(painter, point, Qt::blue, "Hook");
    }
    if (m_draw_circle) {
        // --- Rotation circle ----
        const double rotation_Radius = std::hypot(m_rect.width(), m_rect.height()) / 2.0;
        painter.setPen(m_circle_pen);
        painter.setBrush(Qt::NoBrush);        // outline only
        painter.drawEllipse(pivot, rotation_Radius, rotation_Radius);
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

bool TextShape::contains(const QPointF &point) const {
    // take into account the rotation angle when checking
    // if the user clicks on the text shape
    bool ok = false;
    const QTransform inv = rotationTransform().inverted(&ok);
    if (!ok)
        return false;

    const QPointF local = inv.map(point);
    return m_rect.normalized().contains(local);
}

void TextShape::addPoint(const QPointF& p) {
    Q_UNUSED(p);
}

QPolygonF TextShape::getPoints() {
    return QPolygonF(m_rect);
}

void TextShape::setShapeData(const ShapeData_t& shape_data) {
    // working assumption
    // assert(shape_data.start.has_value());
    // assert(shape_data.end.has_value());
    // TODO, add QText to shape_data
    Q_UNUSED(shape_data);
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
    QPointF start, center, current;
    if (hp == HandlePosition::RotationHook) {
        center = m_rect.center();
        start = startPoint - center;
        current = endPoint - center;
        double deltaDegrees = computeRotationAngle(start, current);
        setRotationAngle(deltaDegrees);
    }
    else {
        qDebug() << "Weird, unknown handle!";
    }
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
    // bring the click into the unrotated rectangle space
    bool ok = false;
    const QTransform inv = rotationTransform().inverted(&ok);
    if (!ok)
        return HandlePosition::None;
    const QPointF local = inv.map(pt);
    const QRectF hook_rect(m_rect.right() + Parameters::hookGap,
                           m_rect.top()   - Parameters::hookGap,
                           Parameters::rotation_handle,
                           Parameters::rotation_handle);
    auto tol = Parameters::hookTolerance;
    if (hook_rect.adjusted(-tol, -tol, tol, tol).contains(local)) {
        return HandlePosition::RotationHook;
    }

    return HandlePosition::None;
}

void TextShape::setRotationAngle(const double& rotation_angle) {
    m_rotation_angle += rotation_angle;
    if (m_rotation_angle >= 360.0)
        m_rotation_angle -= 360.0;
    else if (m_rotation_angle < 0.0)
        m_rotation_angle += 360.0;
}

QTransform TextShape::rotationTransform() const {
    const QPointF c = m_rect.center();
    QTransform t;
    t.translate(c.x(), c.y());
    t.rotate(m_rotation_angle);
    t.translate(-c.x(), -c.y());
    return t;
}

void TextShape::setRotationHook(const bool is_selected) {
    m_draw_circle = is_selected;
}
