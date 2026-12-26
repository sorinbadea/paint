#include "helper.h"

bool hookSelected(const HandlePosition handle) {
    return (handle == HandlePosition::TopCenter ||
        handle == HandlePosition::RightCenter ||
        handle == HandlePosition::BottomCenter ||
        handle == HandlePosition::LeftCenter ||
        handle == HandlePosition::StartPoint ||
        handle == HandlePosition::EndPoint ||
        handle == HandlePosition::RotationHook);
}

bool oneShotShape(const ToolMode mode) {
    return (mode == ToolMode::Line
        || mode == ToolMode::Circle
        || mode == ToolMode::Rectangle
        || mode == ToolMode::Arc
        || mode == ToolMode::Group
        || mode == ToolMode::Text
    );
}

bool drawingShape(const ToolMode mode) {
    return (mode == ToolMode::Line
         || mode == ToolMode::Circle
         || mode == ToolMode::Rectangle
         || mode == ToolMode::Arc
         || mode == ToolMode::Polygon
         || mode == ToolMode::Text
         || mode == ToolMode::Group
    );
}

double computeRotationAngle(const QPointF& startPoint, const QPointF& endPoint) {
    // AI generated
    // 1. Guard against zero-length vectors (prevents NaN and erratic jumping near the center)
    if ((qFuzzyIsNull(startPoint.x()) && qFuzzyIsNull(startPoint.y())) ||
        (qFuzzyIsNull(endPoint.x()) && qFuzzyIsNull(endPoint.y()))) {
        return 0.0;
    }

    // 2. Calculate angles in radians using atan2
    double startAngle = std::atan2(startPoint.y(), startPoint.x());
    double endAngle = std::atan2(endPoint.y(), endPoint.x());

    // 3. Compute raw delta
    double deltaRadians = endAngle - startAngle;

    // 4. Normalize delta to [-π, π] to prevent sudden 360-degree wrapping jumps when crossing the seam
    const double TWO_PI = 2.0 * M_PI;
    while (deltaRadians > M_PI)  deltaRadians -= TWO_PI;
    while (deltaRadians < -M_PI) deltaRadians += TWO_PI;

    // 5. Convert to degrees
    return qRadiansToDegrees(deltaRadians);
}

QString getHandleName(const HandlePosition handle) {
    switch (handle) {
        case HandlePosition::None:
            return QString("None");
            break;
        case HandlePosition::TopCenter:
            return QString("Top Center");
            break;
        case HandlePosition::BottomCenter:
            return QString("Bottom Center");
            break;
        case HandlePosition::LeftCenter:
            return QString("Left Center");
            break;
        case HandlePosition::RightCenter:
            return QString("Right Center");
            break;
        case HandlePosition::StartPoint:
            return QString("Start Point");
            break;
        case HandlePosition::EndPoint:
            return QString("End Point");
            break;
        case HandlePosition::RotationHook:
            return QString("Rotation Hook");
            break;
        default:
            return QString("Error, unknown handle");
    }
}

bool isShapeBigEnough(const QPointF& delta) {
    qreal distanceSquared = delta.x() * delta.x() + delta.y() * delta.y();
    return distanceSquared >= (QApplication::startDragDistance() * QApplication::startDragDistance());
}

bool isPolygonInsideRect(const QPolygonF &polygon, const QRectF &rectangle) {
    if (polygon.isEmpty()) {
        return false;
    }
    for (const QPointF &pt : polygon) {
        if (!rectangle.contains(pt)) {
            return false;
        }
    }
    return true;
}

/*
TODO, transform this into a class, painter has noting to do here
*/
void drawHandlers(QPainter& painter, const QRectF& rectangle, const QPen& pen, const QBrush& brush) {
    const QPointF topCenter(rectangle.center().x(), rectangle.top());
    const QPointF bottomCenter(rectangle.center().x(), rectangle.bottom());
    const QPointF leftCenter(rectangle.left(), rectangle.center().y());
    const QPointF rightCenter(rectangle.right(), rectangle.center().y());
    const QPointF handleCenters[] = {
        topCenter,
        bottomCenter,
        leftCenter,
        rightCenter
    };
    // draw hooking points around the shape
    painter.setPen(pen);
    painter.setBrush(brush);
    for (const QPointF& center : handleCenters) {
        QRectF handleRect(
            center.x() - Parameters::handle_size/2,
            center.y() - Parameters::handle_size/2,
            Parameters::handle_size,
            Parameters::handle_size
        );
        painter.drawRect(handleRect);
    }
}

void drawRectHandle(QPainter& painter, const QPointF& pt, const QColor& color) {
    painter.setBrush(color);
    painter.setPen(QPen(Qt::white, 2.5));
    //test painter.setPen(QGuiApplication::palette().color(QPalette::Highlight));
    painter.drawRoundedRect(QRectF(pt, QSizeF(Parameters::rotation_handle, Parameters::rotation_handle)),5.0,5.0);
}

void drawCircleHandle(QPainter& painter, const QPointF& pt, const QColor& color, const QString& label) {
    Q_UNUSED(label);
    painter.setBrush(color);
    painter.setPen(QPen(Qt::white, 2.5));
    painter.drawEllipse(pt, Parameters::handle_size, Parameters::handle_size);
}

void drawRotationPreview(QPainter& painter, const QPointF& position, const qreal& radius, const QPen& pen) {
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);        // outline only
    painter.drawEllipse(position, radius, radius);
}

HandlePosition rectHookTest(const QPointF& pt, const QRectF rectangle, const qreal& rotation_angle) {
    // AI generated and adapted code
    const auto rotationTransform = [] (const QRectF& rectangle, const qreal rotation_angle) {
        const QPointF c = rectangle.center();
        QTransform t;
        t.translate(c.x(), c.y());
        t.rotate(rotation_angle);
        t.translate(-c.x(), -c.y());
        return t;
    };
    const qreal tolerance = Parameters::handle_size / 2.0 + Parameters::select_tolerance;
    // bring the click into the unrotated rectangle space
    bool ok = false;
    const QTransform inv = rotationTransform(rectangle, rotation_angle).inverted(&ok);
    if (!ok)
        return HandlePosition::None;
    const QPointF local = inv.map(pt);

    auto isNear = [](const QPointF& p1, const QPointF& p2, qreal tol) {
        return QRectF(p2.x() - tol, p2.y() - tol, tol * 2.0, tol * 2.0).contains(p1);
    };
    // Calculate edge midpoints
    const QPointF topCenter(rectangle.center().x(), rectangle.top());
    const QPointF bottomCenter(rectangle.center().x(), rectangle.bottom());
    const QPointF leftCenter(rectangle.left(), rectangle.center().y());
    const QPointF rightCenter(rectangle.right(), rectangle.center().y());

    if (isNear(local, topCenter, tolerance))
        return HandlePosition::TopCenter;
    else if (isNear(local, bottomCenter, tolerance))
        return HandlePosition::BottomCenter;
    else if (isNear(local, leftCenter, tolerance))
        return HandlePosition::LeftCenter;
    else if (isNear(local, rightCenter, tolerance))
        return HandlePosition::RightCenter;
    else if (markerContainsPoint(local, rectangle)) {
        // enable circle show when selecting the rotation hook
        return HandlePosition::RotationHook;
    }
    else
        return HandlePosition::None;
}

bool markerContainsPoint(const QPointF& point, const QRectF& rectangle) {
    const qreal tol = Parameters::select_tolerance;
    QRectF rect(rectangle.right() + Parameters::hookGap,
                rectangle.top() - Parameters::hookGap,
                Parameters::rotation_handle,
                Parameters::rotation_handle);
    return rect.adjusted(-tol, -tol, tol, tol).contains(point);
}

