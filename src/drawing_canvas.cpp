#include "drawing_canvas.h"
#include "helper.h"

DrawingCanvas::DrawingCanvas(QWidget *parent)
    : QWidget(parent),
    m_mode(ToolMode::None),
    m_isDrawing(false),
    m_grouping(false),
    m_handle(HandlePosition::None),
    m_group_shapes{},
    m_shapes{},
    m_shape(nullptr),
    m_selected_shape(nullptr),
    m_pen_width(Parameters::default_width),
    m_drawing_color(Qt::blue),
    m_selected_color(Qt::darkMagenta),
    m_brush_color(Qt::cyan),
    m_select_brush(QBrush(Qt::darkGray, Qt::DiagCrossPattern)),
    m_grouping_brush(QColor(100, 10, 0, 32)), // semi transparent brush
    m_grouping_pen(QPen(Qt::darkGray, 2, Qt::DashLine)),
    m_pen_style(Qt::SolidLine),
    m_zoom_factor(1.0),
    m_active_text(nullptr),
    m_position_mgr(PositionManager()),
    m_cursor_mgr(CursorManager(true))
    {
        setBackgroundRole(QPalette::Base); 
        setAutoFillBackground(true);
        setFocus();
    }

// ----- called from main.cpp as user actions -----
void DrawingCanvas::setMode(const ToolMode& mode) {
    m_mode = mode;
    m_isDrawing = false;
    m_shape.reset();
    if (m_selected_shape != nullptr) {
        m_selected_shape = nullptr;
        /*
            the shape is selected;
            reset the close hand cursor;
        */
        m_cursor_mgr.restoreCursor(Qt::ClosedHandCursor);
        update();
    }
    else if (!m_group_shapes.empty()) {
        /*
            a group is selected but the user wants to draw something
        */
        m_grouping = false;
        m_group_shapes.clear();
        m_cursor_mgr.restoreCursor(Qt::ClosedHandCursor);
        update();
    }
    else if (m_active_text) {
        /*
            edit text, but not saved yet, commit and save it;
        */
        commitText();
    }
    else if (m_mode != ToolMode::Select && m_mode != ToolMode::None) {
        /*
            Start drawing a new shape
        */
        m_cursor_mgr.setCursor(Qt::CrossCursor);
    }
}

void DrawingCanvas::setDrawingProperties(const drawing_properties_t& data) {
    if(m_selected_shape) {
        // shape is selected, store new drawing properties
        m_selected_shape->setDrawingProperties(data);
        this->restoreShape();
    }
    else
    {
        // update current drawing tools
        m_brush_color   = data.brush_color.value_or(m_brush_color);
        m_drawing_color = data.line_color.value_or(m_drawing_color);
        m_pen_style     = data.pen_style.value_or(m_pen_style);
        m_pen_width     = data.pen_width.value_or(m_pen_width);
    }
}

void DrawingCanvas::undoLast() {
    if (!m_shapes.empty()) {
        // check if the last shape is grouped
        Shape* last_shape = m_shapes.back().get();
        const auto it = std::find_if(m_group_shapes.begin(), m_group_shapes.end(),
            [last_shape](const Shape* shape) {
                return shape == last_shape;
            });
        if (it != m_group_shapes.end()) {
            // erase the shape from the group
            m_group_shapes.erase(it);
        }
        if (last_shape == m_selected_shape)
            m_selected_shape = nullptr;
        // finaly erase the last shape
        m_shapes.pop_back();
        update();
    }
}

void DrawingCanvas::clearAll() {
    // reset all
    resetInternalData(true);
    update();
}

void DrawingCanvas::copy() {
    qDebug() << "copy";
    m_cp_shapes.clear();
    if(m_selected_shape) {
        m_cp_shapes.push_back(m_selected_shape->clone());
    }
    else if (!m_group_shapes.empty()) {
        for (const Shape* shape : m_group_shapes) {
            m_cp_shapes.push_back(shape->clone());
        }
    }
}

void DrawingCanvas::paste() {
    qDebug() << "paste";
    if (!m_cp_shapes.empty()) {
        //copy from pasted shapes into m_shapes
        for (const auto& shape : m_cp_shapes) {
            m_shapes.push_back(shape->clone());
        }
        update();
    }
}

void DrawingCanvas::setShapeZoomFactor(const qreal& zoom_factor) {
    assert(m_selected_shape);
    m_selected_shape->zoomInOut(zoom_factor);
    update();
}

void DrawingCanvas::setGroupZoomFactor(const qreal& zoom_factor) {
    for(const auto& shape : m_group_shapes) {
        shape->zoomInOut(zoom_factor);
    }
    update();
}

void DrawingCanvas::zommInOut(const qreal& zoom_factor) {
    for(const auto& shape : m_shapes) {
        shape->zoomInOut(zoom_factor);
    }
    update();
}
// ---- end of user requested actions -----

void DrawingCanvas::rebuildGridCache()
{
    const qreal dpr = devicePixelRatioF();
    QPixmap pm((size() * dpr).expandedTo(QSize(1, 1)));
    pm.setDevicePixelRatio(dpr);
    pm.fill(Qt::white);
    QPainter p(&pm);
    const int w = width();
    const int h = height();
    const int step = static_cast<int>(Parameters::grid_width);
    const QPen minorPen(Qt::lightGray, 1);
    const QPen majorPen(Qt::gray, 2);

    for (int x = 0, n = 0; x < w; x += step, ++n) {
        p.setPen(n % 5 == 0 ? majorPen : minorPen);
        p.drawLine(x, 0, x, h);
    }
    for (int y = 0, n = 0; y < h; y += step, ++n) {
        p.setPen(n % 5 == 0 ? majorPen : minorPen);
        p.drawLine(0, y, w, y);
    }
    m_grid_cache = std::move(pm);
}

void DrawingCanvas::finalizeShape(std::optional<QPointF> const&  point) {
    /*
       - reset the drawing flag, set the pencil and brush for the new shape;
       - add the shape to existing shapes
       - handle the grouping case
    */
    assert(m_shape);
    // reset drawing flag
    m_isDrawing = false;
    logging(std::move(std::string{"finalize shape"}));

    if (m_grouping) {
        // build the rectangle to group several shapes
        QRectF rectangle(m_position_mgr.getStartPos(), m_position_mgr.getCurrentPos());

        // compute the shapes beeing grouped
        for(const auto& shape : m_shapes) {
            QPolygonF polygon = shape->getPoints();
            if (isPolygonInsideRect(polygon, rectangle)) {
                // add a shape to the group
                m_group_shapes.push_back(shape.get());
            }
        }
        if (point.has_value())
            m_shape->toolHint(mapToGlobal(point.value().toPoint()),
                std::move(QString("Use the mouse wheel for zoom in zoom out")));
    }
    else {
        // store the new shape
        m_cursor_mgr.restoreCursor(Qt::CrossCursor);
        m_shapes.push_back(std::move(m_shape));
    }
}

void DrawingCanvas::restoreShape() {
    if (m_selected_shape) {
        /* 
          The shape was selected for zooming or moving, restore mouse cursor
        */
        m_cursor_mgr.restoreCursor(Qt::ClosedHandCursor);
        // restore flags
        m_selected_shape = nullptr;
        m_isDrawing = false;
        update();
    }
    else if (m_shape && m_mode == ToolMode::Polygon) {
        /*
          This section is available as a callback when
          drawing a Polygon, Right click, than click on "Done";
          The Polygon shape is new, never selected so far
        */
        this->finalizeShape(std::nullopt);
        update();
    }
}

void DrawingCanvas::removeShape() {
    assert(m_selected_shape);
    const auto it = std::find_if(m_shapes.begin(), m_shapes.end(),
        [this](const std::unique_ptr<Shape>& shape) {
            return shape.get() == m_selected_shape;
    });
    assert(it != m_shapes.end());
    m_shapes.erase(it);
    m_cursor_mgr.restoreCursor(Qt::ClosedHandCursor);
    m_selected_shape = nullptr;
    update();
}

 void DrawingCanvas::removeGroup() {
    m_shapes.erase(
        std::remove_if(m_shapes.begin(), m_shapes.end(),
            [this](const std::unique_ptr<Shape>& shape) {
                auto it = std::find(m_group_shapes.begin(), m_group_shapes.end(), shape.get());
                return it != m_group_shapes.end();
            }),
        m_shapes.end()
    );
    // cleanu-up
    m_cursor_mgr.restoreCursor(Qt::ClosedHandCursor);
    m_group_shapes.clear();
    m_grouping = false;
    m_shape.reset();
    update();
 }

void DrawingCanvas::cloneShape() {
    assert(m_selected_shape != nullptr);
    m_shape = m_selected_shape->clone();
    QPointF delta = QPointF(Parameters::clone_x_offset, Parameters::clone_y_offset);
    m_shape->moveRelative(delta);
    m_shapes.push_front(std::move(m_shape));
    update();
}

void DrawingCanvas::cloneGroup() {
    assert(!m_group_shapes.empty());
    for(const auto& shape : m_group_shapes) {
        auto cloned_shape = shape->clone();
        // move a bit on the right the cloned shapes
        QPointF delta = QPointF(Parameters::clone_x_offset, Parameters::clone_y_offset);
        cloned_shape->moveRelative(delta);
        m_shapes.push_front(std::move(cloned_shape));
    }
    update();
}

const context_t& DrawingCanvas::getContext() {
    m_context.shape_selected = m_selected_shape;
    m_context.nb_of_grouped_shapes = m_group_shapes.size();
    m_context.nb_of_shapes = m_shapes.size();
    m_context.pen_width = m_pen_width;
    m_context.tool_mode = m_mode;
    m_context.nb_of_copied_shapes = m_cp_shapes.size();
    return m_context;
}

void DrawingCanvas::resizeEvent(QResizeEvent *event) {
    QWidget::resizeEvent(event);
    rebuildGridCache();
}

void DrawingCanvas::paintEvent(QPaintEvent *) {
    // allways create the QPainter object inside the paintEvent() method
    QPainter painter(this);
    Q_ASSERT(painter.isActive());
    // grid handling
    if (m_grid_cache.isNull() || m_grid_cache.devicePixelRatio() != devicePixelRatioF()) {
        rebuildGridCache();
    }
    painter.drawPixmap(0, 0, m_grid_cache);
    painter.setRenderHint(QPainter::Antialiasing);

    // draw what we have so far
    for (const auto &shape : m_shapes) {
        if (shape.get() == m_selected_shape) {
            // skip the selected shape
            continue;
        }
        auto it = std::find(m_group_shapes.begin(), m_group_shapes.end(), shape.get());
        /*
           the shape is grouped, draw it specially
        */
        if (it != m_group_shapes.end())
            // group drawing
            shape->drawSelect(painter, ShapeCtx::Grouped);
        else
            // normal drawing
            shape->draw(painter);
    }
    if (m_selected_shape) {
        /*
        Draw the selected shape as the last one (Z-order)
        */
        m_selected_shape->drawSelect(painter, ShapeCtx::Selected);
    }
    /*
        in case of grouping, draw the rectangle group
    */
    if(m_shape && m_grouping) {
        m_shape->draw(painter);
    }
    else if (m_isDrawing && m_shape) {
        /*
            Drawing mode, use a special pencil/brush
            draw a preview, prepare the shape coordinates and colors for drawing
        */
        ShapeData_t previewData;
        QPointF start_pos = m_position_mgr.getStartPos();
        QPointF current_pos = m_position_mgr.getCurrentPos();
        previewData.type = m_shape->type();
        previewData.start = start_pos;
        previewData.end = current_pos;
        previewData.radius = std::hypot(current_pos.x() - start_pos.x(), current_pos.y() - start_pos.y());
        previewData.points = m_shape->getPoints();
        previewData.pencil = QPen(m_drawing_color, m_pen_width, Qt::DashLine);
        previewData.brush = m_select_brush;
        m_shape->draw(painter, previewData);
    }
}

void DrawingCanvas::mousePressEvent(QMouseEvent *event) {
    if (!event || event->button() != Qt::LeftButton) {
        QWidget::mousePressEvent(event); // Call base class if right-click or middle-click
        return;
    }

    if (m_active_text && !m_active_text->geometry().contains(event->pos())) {
        // Force trigger focus loss, which will fire the eventFilter commit logic
        m_active_text->clearFocus();
        return; 
    }

    logging("Mouse press event");
    bool one_of_above = false;
    const QPointF mousePos = event->position();
    // Group Dragging
    if (!m_group_shapes.empty()) {
        m_cursor_mgr.setCursor(Qt::ClosedHandCursor);
        m_position_mgr.setCurrentPos(mousePos);
        one_of_above = true;
    }
    // Shape Manipulation (Resize or Move)
    else if (m_selected_shape) {
        this->handleShapeOnMousePressEvent(mousePos);
        one_of_above = true;
    }
    else if (drawingShape(m_mode)) {
        //m_cursor_mgr.setCursor(Qt::CrossCursor);
        this->startDrawing(event->position());
        one_of_above = true;
    }
    if (one_of_above) {
        update();
        event->accept();
    }
    else {
        // Shape Selection check
        m_selected_shape = getSelectedShape(mousePos);
        if (m_selected_shape) {
            m_cursor_mgr.setCursor(Qt::ClosedHandCursor);
            m_position_mgr.setCurrentPos(mousePos);
            const QPoint globalPos = mapToGlobal(mousePos.toPoint());
            m_selected_shape->toolHint(
                globalPos,
                QStringLiteral("Use the wheel to zoom-in zoom-out, use the keboard arrows to move he shape, click right for more actions")
            );
            update();
            event->accept();
        }
    }
}

void DrawingCanvas::mouseMoveEvent(QMouseEvent *event) {

    if (!event || !(event->buttons() & Qt::LeftButton)) {
        QWidget::mouseMoveEvent(event);
        return;
    }
    logging(std::string{"Mouse move event"});
    if (m_isDrawing) {
        // Drawing mode
        // Check if the new shape is created
        if (!m_shape)
            return;
        this->handleDrawingOnMouseMove(event->position());
        update(); // Re-trigger paintEvent for preview
        event->accept();

    } else if (m_selected_shape != nullptr) {
        this->handleShapeOnMouseMoveEvent(event->position());
        update();
        event->accept();
    }
    else if (m_grouping && !m_group_shapes.empty()) {      
        // grouping case
        QPointF delta = event->position() - m_position_mgr.getCurrentPos();
        for(const auto& shape : m_group_shapes) {
            shape->moveRelative(delta);
        }
        assert(m_shape != nullptr);
        // move the rectangle (m_shape) grouping the shapes
        m_shape->moveRelative(delta);
        m_position_mgr.setCurrentPos(event->position());
        update();
        event->accept();
    }
}

void DrawingCanvas::mouseReleaseEvent(QMouseEvent *event)  {
    if (!event || event->button() != Qt::LeftButton) {
        QWidget::mouseReleaseEvent(event); // Call base class if right-click or middle-click
        return;
    }
    logging(std::string{"Mouse release event"});
    // Drawing or grouping case
    if (m_isDrawing && oneShotShape(m_mode)) {
        handleMouseReleaseEvent(event->position());
        update();
        event->accept();
    }
    else if (m_shape && m_grouping && !m_shape->contains(event->position())) {
        /* 
            click outside the grouping rectangle;
            Grouping is engaged but no shape selected;
            clear the list containing the grouped shapes and flags;
        */
        m_grouping = false;
        m_shape.reset();
        m_group_shapes.clear();
        m_cursor_mgr.restoreCursor(Qt::ClosedHandCursor);
        m_cursor_mgr.restoreCursor(Qt::CrossCursor);
        update();
        event->accept();
    }
}

Shape* DrawingCanvas::getSelectedShape(const QPointF& point) {
    if (m_shapes.empty())
        return nullptr;

    for (auto it = m_shapes.rbegin(); it != m_shapes.rend(); ++it) {
        Shape* shape = it->get();
        if (shape->contains(point)) {
            return shape;
        }
    }
    return nullptr;
}

bool DrawingCanvas::saveToFile(const QString &filePath) const {
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly)) {
        return false;
    }
    QDataStream out(&file);
    out.setVersion(QDataStream::Qt_6_0);
    // Write total count of shapes
    out << static_cast<quint32>(m_shapes.size());
    // Write each shape's Type ID followed by its serialized data
    for (const auto &shape : m_shapes) {
        out << static_cast<quint32>(shape->type());
        shape->serialize(out);
    }
    return true;
}

bool DrawingCanvas::loadFromFile(const QString &filePath) {
    bool result = true;
    std::list<std::unique_ptr<Shape>> tmp_shapes;

    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        return false;
    }
    QDataStream in(&file);
    in.setVersion(QDataStream::Qt_6_0);
    quint32 count = 0;
    in >> count;
    // Check if reading the header count failed
    if (in.status() != QDataStream::Ok) {
        return false;
    }
    // clear all
    resetInternalData(false);
    for (quint32 i = 0; i < count; ++i) {
        quint32 rawType = 0;
        in >> rawType;
        if (in.status() != QDataStream::Ok) {
            result = false;
            break; // Stop if stream is truncated or corrupted
        }
        std::unique_ptr<Shape> shape;
        switch (static_cast<ShapeType>(rawType)) {
            case ShapeType::Line:
                shape = std::make_unique<LineShape>();
                break;
            case ShapeType::Circle:
                shape = std::make_unique<CircleShape>();
                break;
            case ShapeType::Rectangle:
                shape = std::make_unique<RectangleShape>();
                break;
            case ShapeType::Polygon:
                shape = std::make_unique<PolygonShape>();
                break;
            case ShapeType::Arc:
                shape = std::make_unique<ArcShape>();
                break;
            case ShapeType::Text:
                shape = std::make_unique<TextShape>();
                break;
            default:
                // Unknown shape type encountered in file
                return false;
        }
        if (shape) {
            shape->deserialize(in);
            // Verify if serialization of individual shape succeeded
            if (in.status() != QDataStream::Ok)
                result = false;
            else
                tmp_shapes.push_back(std::move(shape));
        }
    }
    if (result) {
        // now safely clear all existing shapes
        m_shapes.clear();
        m_shapes = std::move(tmp_shapes);
    }
    update(); // Refresh widget canvas
    return result;
}

void DrawingCanvas::logging(const std::string& message) {
    #if ENABLE_LOGGING
        qDebug() << message << "- drawing" << m_isDrawing << "- grouping" << m_grouping <<
            "grouped shapes" << m_group_shapes.size() << "-" <<
            "nb of shapes" << m_shapes.size() << "-" <<
            (m_shape == nullptr ? "shape not defined" : "new shape defined") << "-" <<
            (m_selected_shape != nullptr ? "shape selected" : "shape not selected ");
            m_cursor_mgr.display();
    #else
        Q_UNUSED(message);
    #endif
}

void DrawingCanvas::openTextLineEditor(TextShape* shape, const QPointF& position) {
    assert(shape);
    // If an editor is already open elsewhere, clean it up first
    if (m_active_text) {
        m_active_text->deleteLater();
    }
    m_active_text = new QLineEdit(this);
    QFont editFont = m_active_text->font();
    editFont.setPointSize(17);
    m_active_text->setFont(editFont);
    const qreal pad = Parameters::text_padding;
    const QRectF text_frame =
        QRectF(position, QSizeF(Parameters::text_width, Parameters::text_height)).adjusted(-pad, -pad, pad, pad);
    shape->m_rect = text_frame;
    m_active_text->setGeometry(text_frame.toRect());
    m_active_text->setStyleSheet(
        "QLineEdit {"
        "   color: black;"
        "   background-color: white;"
        "   border: 2px solid black;"  // Correct order: width, style, color
        "   padding: 3px 3px;"
        "}"
    );
    m_active_text->installEventFilter(this);
    m_active_text->setFocus();
    m_active_text->show();
    update(); // Redraw canvas
}

bool DrawingCanvas::eventFilter(QObject *watched, QEvent *event) {
    //qDebug() << "m_active_text"<< m_active_text << "watched"<< watched << "event type" << event->type();
    if (!m_active_text || watched != m_active_text) {
        return QWidget::eventFilter(watched, event);
    }
    if (event->type() == QEvent::KeyPress) {
        const auto *keyEvent = static_cast<QKeyEvent *>(event);
        if (keyEvent->key() == Qt::Key_Return || keyEvent->key() == Qt::Key_Enter) {
            setFocus();
            return true;
        }
        if (keyEvent->key() == Qt::Key_Escape) {
            cancelText();
            return true;
        }
    } else if (event->type() == QEvent::FocusOut) {
        const auto reason = static_cast<QFocusEvent *>(event)->reason();
        qDebug() << "Focus Out event" << reason;
        if (reason != Qt::ActiveWindowFocusReason) {
            commitText();
        }
    }
    return false;
}

void DrawingCanvas::commitText() {
    m_active_text->removeEventFilter(this);
    const QString text = m_active_text->text();
    m_active_text->deleteLater();
    m_active_text = nullptr;
    if (m_shape && !text.isEmpty()) {
        m_shape->m_text = text;
        m_shape->zoomInOut(1.0);
        m_shapes.push_back(std::move(m_shape));
        setFocus();
    }
    m_shape.reset(); // no-op if moved, discards otherwise
    m_cursor_mgr.restoreCursor(Qt::CrossCursor);
    update();
}

void DrawingCanvas::cancelText() {
    m_active_text->removeEventFilter(this);
    m_active_text->deleteLater();
    m_active_text = nullptr;
    m_shape.reset();
    m_cursor_mgr.restoreCursor(Qt::CrossCursor);
    setFocus();
    update();
}

void DrawingCanvas::resetInternalData(bool destroy_shapes) {
    // clear all
    m_shape.reset();
    m_selected_shape = nullptr;
    m_grouping = false;
    m_isDrawing = false;
    if (destroy_shapes)
        m_shapes.clear();
    m_group_shapes.clear();
    if (m_active_text) {
        m_active_text->removeEventFilter(this);
        m_active_text->deleteLater();
        m_active_text = nullptr;
    }
    m_cursor_mgr.restoreCursor(Qt::ClosedHandCursor);
    m_cursor_mgr.restoreCursor(Qt::CrossCursor);
}
