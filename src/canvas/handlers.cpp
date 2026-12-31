#include "helper.h"
#include "drawing_canvas.h"

void DrawingCanvas::handleShapeOnMousePressEvent(const QPointF& mousePos) {
    assert(m_selected_shape);
    m_selected_shape->setRotationHook(false);
    m_handle = m_selected_shape->hookTest(mousePos);
    qDebug() << "Hook test:" << getHandleName(m_handle);
    if (m_handle != HandlePosition::None) {
        // Clicked a resize handle
        m_selected_shape->setRotationHook(m_handle == HandlePosition::RotationHook);
        m_position_mgr.setResizeStartPos(mousePos);
    }
    else if (m_selected_shape->contains(mousePos)) {
        // Clicked inside a shape (prepare to drag)
        m_position_mgr.setStartPos(mousePos);
        m_position_mgr.setCurrentPos(mousePos);
    }
    else {
        // Click outside the active shape -> Unselect
        restoreShape();
    }
}

void DrawingCanvas::handleShapeOnMouseMoveEvent(const QPointF& position) {
    assert(m_selected_shape);
    // Check for shape hooks click
    if (hookSelected(m_handle)) {
        /* 
            one of the hooks clicked, ask for Shape coordinates re-computation
        */
        m_selected_shape->resizeShape(m_position_mgr.getResizeStartPos(), position, m_handle);
        m_position_mgr.setResizeStartPos(position);
    }
    else {
        /* 
            Drag the selected shape, show tool hint for Zoom-in Zoom-out
        */
        m_selected_shape->toolHint(mapToGlobal(position.toPoint()),
            std::move(QString("Use the wheel to zoom-in zoom-out, use the arrows to move the shape, click outside when done")));
        QPointF delta = position - m_position_mgr.getCurrentPos();
        m_selected_shape->moveRelative(delta);
        m_position_mgr.setCurrentPos(position);
    }
}

void DrawingCanvas::handleMouseReleaseEvent(const QPointF& position) {
    assert(m_shape);
    // Line, Rectangle, Circle, Arc and the grouping rectangle
    m_position_mgr.setCurrentPos(position);
    QPointF start_pos = m_position_mgr.getStartPos();
    QPointF current_pos = m_position_mgr.getCurrentPos();
    QPointF delta = current_pos - start_pos;
    // check if the Shape is big enough
    if (isShapeBigEnough(delta)) {
        // Store the new shape, including the text and the grouping
        this->finalizeShape(position);
    }
    else {
        // !the shape is too small
        m_shape.reset();
    }
}

void DrawingCanvas::startDrawing(const QPointF& position) {

    if (m_mode == ToolMode::Group && m_shapes.empty()) {
        return;
    }
    m_position_mgr.setStartPos(position);
    m_position_mgr.setCurrentPos(position);
    m_isDrawing = true;
    m_grouping = false;

    const QPen pencil(m_drawing_color, m_pen_width, m_pen_style);
    const QBrush brush(m_brush_color, Qt::SolidPattern);

    switch (m_mode) {
    case ToolMode::Line: {
        m_shape = std::make_unique<LineShape>(m_position_mgr.getStartPos(), m_position_mgr.getCurrentPos(),
            pencil, brush);
        break;
    }
    case ToolMode::Circle: {
        // At press time, radius is 0 because start_pos == current_pos
        m_shape = std::make_unique<CircleShape>(m_position_mgr.getStartPos(), 0.0, pencil, brush);
        break;
    }
    case ToolMode::Rectangle: {
        const QRectF rect(m_position_mgr.getStartPos(), m_position_mgr.getCurrentPos());
        m_shape = std::make_unique<RectangleShape>(rect, pencil, brush);
        break;
    }
    case ToolMode::Polygon: {
        if (!m_shape) {
            m_shape = std::make_unique<PolygonShape>(pencil, brush);
        }
        m_shape->addPoint(m_position_mgr.getStartPos());
        break;
    }

    case ToolMode::Text: {
        m_isDrawing = false;
        m_shape = std::make_unique<TextShape>(pencil);
        this->openTextLineEditor(static_cast<TextShape*>(m_shape.get()), position);
        break;
    }

    case ToolMode::Arc: {
        m_shape = std::make_unique<ArcShape>(pencil, brush);
        break;
    }

    case ToolMode::Group: {
        const QRectF rect(m_position_mgr.getStartPos(), m_position_mgr.getCurrentPos());
        // rectangle grouping shapes
        m_shape = std::make_unique<RectangleShape>(rect, m_grouping_pen, m_grouping_brush);
        m_grouping = true;
        break;
    }

    default:
        m_isDrawing = false;
        qWarning() << "Mouse press event: unknown drawing mode" << static_cast<int>(m_mode);
        break;
    }
}

void DrawingCanvas::handleDrawingOnMouseMove(const QPointF& position) {
    assert(m_shape);
    if (m_mode == ToolMode::Polygon) {
        // tool hint text in case of Polygon
        m_shape->toolHint(mapToGlobal(position.toPoint()),
            std::move(QString("Mouse right click to finish the shape")));
    }
    m_position_mgr.setCurrentPos(position);
    QPen pencil(QPen(m_selected_color, m_pen_width, Qt::DashLine));
    ShapeData_t shape_data = {
        m_shape->type(),
        m_position_mgr.getStartPos(),
        m_position_mgr.getCurrentPos(),
        std::nullopt,
        m_shape->getPoints(),
        m_select_brush,
        pencil
    };
    m_shape->setShapeData(shape_data);
}

void DrawingCanvas::keyPressEvent(QKeyEvent *event) {
    Q_ASSERT(event);
    const qreal step = (event->modifiers() & Qt::ShiftModifier) ? 10.0 : 5.0;
    QPointF delta;
    // qDebug() << "Key press event, hit key" << event->key();
    switch (event->key()) {
        case Qt::Key_Left:
            delta = {-step, 0};
            break;
        case Qt::Key_Right:
            delta = { step, 0};
            break;
        case Qt::Key_Up:
            delta = {0, -step};
            break;
        case Qt::Key_Down:
            delta = {0,  step};
            break;
        case Qt::Key_Return:
        case Qt::Key_Enter:
        case Qt::Key_Escape:
            restoreShape();
            break;
        default:
            QWidget::keyPressEvent(event);   // let Qt handle other keys
            return;
    }
    if (m_selected_shape) {
        m_selected_shape->moveRelative(delta);
        update();
        event->accept();
    }
}

void DrawingCanvas::wheelEvent(QWheelEvent *event) {
    Q_ASSERT(event);
    // Determine scroll direction (positive = scroll up/zoom in, negative = scroll down/zoom out)
    int delta = event->angleDelta().y();
    if (delta == 0)
        return; // Ignore horizontal scrolling
    // Define the step ratio (e.g., 10% per wheel notch)
    qreal stepFactor = (delta > 0) ? 1.10 : (1.0 / 1.10);
    // Update and clamp the accumulated zoom factor
    qreal zoom_factor = 1.0;
    zoom_factor = qBound(Parameters::m_min_zoom, zoom_factor * stepFactor, Parameters::m_max_zoom);
    if(m_selected_shape) {
        m_selected_shape->zoomInOut(zoom_factor);
        // qDebug() << "zoom factor " << zoom_factor;
        // Display the tooltip near the cursor
        m_selected_shape->toolHint(event->globalPosition().toPoint(),
            std::move(QString("Use the mouse wheel to zoom, click outside when done")));
        // trigger a redraw
        update();
        event->accept();
     }
     // zoom the group of shapes
     else if (m_group_shapes.size() > 0) {
        for(const auto& shape : m_group_shapes)
            shape->zoomInOut(zoom_factor);
        update();
        event->accept();
     }
}


