#ifndef DRAWINGCANVAS_H
#define DRAWINGCANVAS_H
#include <QMessageBox>
#include <QFontDialog>
#include <QToolTip>
#include <QWidget>
#include <QKeyEvent>
#include <QMouseEvent>
#include <vector>
#include <memory>
#include <cmath>
#include <algorithm>

#include "shapes.h"
#include "managers.h"

typedef struct {
    Shape* shape_selected;
    unsigned nb_of_grouped_shapes;
    unsigned nb_of_shapes;
    unsigned pen_width;
    ToolMode tool_mode;
    unsigned nb_of_copied_shapes;
} context_t;

class DrawingCanvas : public QWidget {
    Q_OBJECT

public:
    explicit DrawingCanvas(QWidget *parent);

    void undoLast();
    void clearAll();
    void copy();
    void paste(const QPointF& point);

    // persistency manager access
    bool saveToFile(const QString &filePath) const;
    bool loadFromFile(const QString &filePath);

    //setters
    void setMode(const ToolMode& mode);
    void setDrawingProperties(const drawing_properties_t& data);
    void setShapeZoomFactor(const qreal& zoom_factor);
    void setGroupZoomFactor(const qreal& zoom_factor);

    /*
        return informations about drawing context
        nb of existing shapes, nb of grouped shapes, etc...;
        could be useful for unit testing..
    */
    const context_t& getContext();

    // context menu actions
    void cloneShape();   // Copy/Paste
    void cloneGroup();   // Clone all grouped shapes
    void restoreShape(); // Restore shape properties
    void removeShape();  // Remove selected shape
    void removeGroup();  // Remove grouped shapes
    void zommInOut(const qreal& factor);

protected:
    // methods called by QT
    void keyPressEvent(QKeyEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void paintEvent(QPaintEvent *) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    // reset shape related informations
    void resetInternalData(bool);

    // paint grid
    void rebuildGridCache();

    // - add the new shape on the Shape's list, restore brush and pen;
    // - handle the case of finalizing the grouping rectangle;
    void finalizeShape(std::optional<QPointF> const&  point);

    // check if a Shape is below the cursor
    Shape* getSelectedShape(const QPointF& point);

    // console log
    void logging(const std::string& message);

    // open a QLineEdit widget
    void openTextLineEditor(TextShape* shape, const QPointF& position);

    // mouse events handling by the selected shape
    void handleShapeOnMousePressEvent(const QPointF&);
    void handleShapeOnMouseMoveEvent(const QPointF&);

    // handle Mouse release event
    void handleMouseReleaseEvent(const QPointF&);

    // drawing mode, start and mouse move handling
    void startDrawing(const QPointF& position);
    void handleDrawingOnMouseMove(const QPointF& position);

    // text handling
    void commitText();
    void cancelText();

    /* ---------------  Attributes  --------------- */
    // drawing mode, Circle, Line, Selection..
    ToolMode m_mode;

    // indicates if a new shape is drawing or grouping operation
    bool m_isDrawing;
    bool m_grouping;

    // Hook handle position, CenterUp, CenterDown, MiddleRight, etc...
    HandlePosition m_handle;

    /*
        The shapes beeing grouped
    */
    std::list<Shape*> m_group_shapes;

    // list of existing shapes
    std::list<std::unique_ptr<Shape>> m_shapes;

    // list of copy/paste shapes
    std::list<std::unique_ptr<Shape>> m_cp_shapes;

    /*
        new shape beeing drawn, including grouping rectangle
    */
    std::unique_ptr<Shape> m_shape;

    /* 
        points to the selected shape,
        can be zoomed-in zoomed-out, moved, resized, cloned or deleted
    */
    Shape*       m_selected_shape;

    // drawing color, brush and pen style and width
    unsigned     m_pen_width;
    QColor       m_drawing_color;
    QColor       m_selected_color;
    QColor       m_brush_color;
    QBrush       m_select_brush;
    QBrush       m_grouping_brush;
    QPen         m_grouping_pen;
    Qt::PenStyle m_pen_style;   // apply only to the selected shape, for now

    // zoom factor, <1 zoom in, >1 zoom out
    qreal        m_zoom_factor;

    // Text editor
    QLineEdit*   m_active_text;
    std::unique_ptr<Shape> m_currentEditingShape;

    // Position manager, store drawing start/stop position, start resize position
    PositionManager m_position_mgr;

    // Cursor manager, keeps set/restore cursor coherency
    CursorManager m_cursor_mgr;

    // grid pixmap cache
    QPixmap m_grid_cache;

    // canvas context, nb of existing shapes, nb of grouped shapes
    // is shape selected, etc..
    context_t m_context;

    // persistency manager
    Persistency_Manager m_persistency_mgr;
};

#endif // DRAWINGCANVAS_H

