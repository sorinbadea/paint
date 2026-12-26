#ifndef SHAPES_H
#define SHAPES_H

#include <iostream>
#include <QLineEdit>
#include <QString>
#include <QApplication>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QBrush>
#include <QPointF>

class DrawingCanvas;

namespace Parameters {
    constexpr double select_tolerance = 3.0; // Line shape selection check tollerance
    constexpr unsigned grid_width = 16;
    constexpr qreal text_padding = 4.0;      // text shape extra padding
    constexpr qreal min_radius = 4.0;        // Circle shape min radius
    constexpr qreal handle_size = 8.0;       // resize handle size
    constexpr qreal tolerance = 5;           // tollerance on hooking test
    constexpr qreal hookRadius    = 5.0;     // circle radius (matches draw)
    constexpr qreal hookGap       = 4.0;     // gap between line end and circle edge
    constexpr qreal rotation_handle = 15;    // extra pixels to make clicking easier
    constexpr qreal m_min_zoom = 0.1;  // 10% minimum
    constexpr qreal m_max_zoom = 10.0; // 2000% maximum
    constexpr qreal default_width = 2.0;
    constexpr qreal clone_x_offset = 10.0;
    constexpr qreal clone_y_offset = 10.0;
    constexpr qreal text_width = 100.0;
    constexpr qreal text_height = 30.0;
    const std::vector<unsigned> preset_widths = {1, 2, 3, 4, 5, 7, 9, 12, 16, 21, 27};
};

enum class ToolMode {
    Line, Circle,  Rectangle, Polygon, Arc, Text, Select, Group, None
};

enum class ShapeType : uint8_t {
    Line = 1,
    Circle = 2,
    Rectangle = 3,
    Polygon = 4,
    Arc = 5,
    Text = 6,
    None
};

enum class HandlePosition : uint8_t {
    None = 0,
    TopCenter,
    BottomCenter,
    LeftCenter,
    RightCenter,
    StartPoint,
    EndPoint,
    RotationHook,
    Inside
};

enum class ArrowBasePoint : uint8_t {
    Dot,
    SolidRectangle,
};

/* line edges, tip and base */
enum class ArrowEndPoint : uint8_t {
    SolidArrow,
    EmptyArrow,
};

enum class ShapeCtx : uint8_t {
    Selected,
    Grouped,
    Drawing,
    Final
};

typedef struct {
    std::optional<ArrowBasePoint> basePoint;
    std::optional<ArrowEndPoint>  endPoint;
} endpoint_t;

typedef struct {
    std::optional<QColor>       line_color;
    std::optional<QColor>       brush_color;
    std::optional<Qt::PenStyle> pen_style;
    std::optional<int>          pen_width;
    std::optional<endpoint_t>   endpoint;
    std::optional<QFont>        font;
} drawing_properties_t;

typedef struct {
    ShapeType type;
    std::optional<QPointF>   start;
    std::optional<QPointF>   end;
    std::optional<qreal>     radius;
    std::optional<QPolygonF> points;
    QBrush                   brush;
    QPen                     pencil;
} ShapeData_t;

// -------------------------------------------------------------
// 1. ABSTRACT BASE SHAPE CLASS
// -------------------------------------------------------------
class Shape {

protected:
    // drawing pen and brush
    QPen m_pen;
    QBrush m_brush;
    // selected shape pen and brush
    QBrush m_shape_select_brush;
    QPen m_shape_select_pencil;
    // zooming hooks pen and brush
    QPen m_hook_pen;
    QBrush m_hook_brush;
    QPen m_circle_pen;

public:
    QString m_text;
    Shape() = default;
    Shape(QPen pen, QBrush brush);
    virtual ~Shape() = default;

    virtual std::unique_ptr<Shape> clone() const = 0;
    /*
        main render method, the shape is neither grouped or selected
    */
    virtual void draw(QPainter &painter) const = 0;
    /*
        render during drawing
    */
    virtual void draw(QPainter &painter, const ShapeData_t& shape_data) = 0;
    /*
        render shape when the shape is selected
    */
    virtual void drawSelect(QPainter &painter, const ShapeCtx) const = 0;

    // check if the current position overlaps an existing shape
    virtual bool contains(const QPointF &point) const = 0;

    // a different value than None means a hook was clicked
    virtual HandlePosition hookTest(const QPointF& pt) const = 0;

    // getters
    virtual ShapeType type() const = 0;
    virtual QPolygonF getPoints() = 0;

    virtual void setShapeData(const ShapeData_t& shape_data) = 0;
    virtual void setDrawingProperties(const drawing_properties_t& dp) = 0;
    virtual void addPoint(const QPointF& p) = 0;

    // for selecting and moving a shape
    virtual void moveRelative(const QPointF &delta) = 0;

    // for zooming horizontaly or verticaly
    virtual void resizeShape(const QPointF& startPoint, const QPointF& end, const HandlePosition hp) = 0;

    // zoom in zoom out
    virtual void zoomInOut(const qreal& factor) = 0;

    // seralize, de-serialize
    virtual void serialize(QDataStream &out) const = 0;
    virtual void deserialize(QDataStream &in) = 0;

    // rotation hook setter
    virtual void setRotationHook(const bool is_selected) = 0;

    // context help
    void toolHint(const QPoint &point, const QString& explanation);
};

// -------------------------------------------------------------
// 2. CONCRETE SHAPES (Line, Circle...)
// -------------------------------------------------------------
class LineShape : public Shape {
public:
    LineShape() = default;
    LineShape(const QPointF &startPoint, const QPointF& endPoint, const QPen &pen, const QBrush& brush);
    std::unique_ptr<Shape> clone() const override;
    void draw(QPainter &painter) const override;
    void draw(QPainter &painter, const ShapeData_t& shape_data) override;
    void drawSelect(QPainter &painter, const ShapeCtx) const override;
    ShapeType type() const override;
    bool contains(const QPointF &point) const override;
    HandlePosition hookTest(const QPointF& pt) const override;
    // getter setters
    void setShapeData(const ShapeData_t& shape_data) override;
    void setDrawingProperties(const drawing_properties_t& dp) override;
    QPolygonF getPoints() override;
    void addPoint(const QPointF& p) override;
    void moveRelative(const QPointF &delta) override;
    void resizeShape(const QPointF& startPoint, const QPointF& end, const HandlePosition hp) override;
    void zoomInOut(const qreal& factor) override;
    void serialize(QDataStream &out) const override;
    void deserialize(QDataStream &in) override;
    void setRotationHook(const bool is_selected) override;

private:
    //coordinates
    QLineF m_line;
    endpoint_t m_endpoint;
    bool m_draw_circle;
    QPointF hookCenter(HandlePosition hp) const;
    QPointF rotationHandlerPoint() const;
    void drawLineWidhEndPoint(QPainter &painter) const;
    void drawBaseEndPoint(QPainter &painter) const;
    void drawRotationHandler(QPainter &painter) const;
};

class CircleShape : public Shape {
public:
    CircleShape() = default;
    CircleShape(const QPointF &center, qreal radius, const QPen &pen, const QBrush &brush);
    std::unique_ptr<Shape> clone() const override;
    void draw(QPainter &painter) const override;
    void draw(QPainter &painter, const ShapeData_t& shape_data) override;
    void drawSelect(QPainter &painter, const ShapeCtx) const override;
    ShapeType type() const override;
    HandlePosition hookTest(const QPointF& pt) const override;
    bool contains(const QPointF &point) const override;
    void setShapeData(const ShapeData_t& shape_data) override;
    void setDrawingProperties(const drawing_properties_t& dp) override;
    QPolygonF getPoints() override;
    void addPoint(const QPointF& p) override;
    void resizeShape(const QPointF& startPoint, const QPointF& end, const HandlePosition hp) override;
    void moveRelative(const QPointF &delta) override;
    void zoomInOut(const qreal& factor) override;
    void serialize(QDataStream &out) const override;
    void deserialize(QDataStream &in) override;
    void setRotationHook(const bool is_selected) override;

private:
    //coordinates and radius
    QPointF m_center;
    qreal m_radius_x;
    qreal m_radius_y;
};

class RectangleShape : public Shape {
public:
    RectangleShape() = default;
    RectangleShape(const QRectF &rect, const QPen &pen, const QBrush& brush);
    std::unique_ptr<Shape> clone() const override;
    void draw(QPainter &painter) const override;
    void draw(QPainter &painter, const ShapeData_t& shape_data) override;
    void drawSelect(QPainter &painter, const ShapeCtx) const override;
    ShapeType type() const override;
    HandlePosition hookTest(const QPointF& pt) const override;
    bool contains(const QPointF &point) const override;
    void setShapeData(const ShapeData_t& shape_data) override;
    void setDrawingProperties(const drawing_properties_t& dp) override;
    void addPoint(const QPointF& p) override;
    QPolygonF getPoints() override;
    void moveRelative(const QPointF &delta) override;
    void resizeShape(const QPointF& startPoint, const QPointF& end, const HandlePosition hp) override;
    void zoomInOut(const qreal& factor) override;
    void serialize(QDataStream &out) const override;
    void deserialize(QDataStream &in) override;
    void setRotationHook(const bool is_selected) override;

private:
    //coordinates
    QRectF m_rectangle;
    double m_rotation_angle;
    bool m_display_circle;
    // methods
    //bool markerContainsPoint(const QPointF& local) const;
    void setRotationAngle(const double& rotation_angle);
    QPointF localToWorld(const QPointF& p) const;
    QTransform rotationTransform() const;
};

class PolygonShape : public Shape {
public:
    PolygonShape() = default;
    PolygonShape(const QPen &pen, const QBrush& brush);
    std::unique_ptr<Shape> clone() const override;
    void draw(QPainter &painter) const override;
    void draw(QPainter &painter, const ShapeData_t& shape_data) override;
    void drawSelect(QPainter &painter, const ShapeCtx) const override;
    ShapeType type() const override;
    HandlePosition hookTest(const QPointF& pt) const override;
    bool contains(const QPointF &point) const override;
    void setShapeData(const ShapeData_t& shape_data) override;
    void setDrawingProperties(const drawing_properties_t& dp) override;
    void addPoint(const QPointF& p) override;
    QPolygonF getPoints() override;
    void moveRelative(const QPointF &delta) override;
    void resizeShape(const QPointF& startPoint, const QPointF& end, const HandlePosition hp) override;
    void zoomInOut(const qreal& factor) override;
    void serialize(QDataStream &out) const override;
    void deserialize(QDataStream &in) override;
    void setRotationHook(const bool is_selected) override;

private:
    //coordinates
    QPolygonF m_points;
    bool m_display_circle;
    qreal m_rotation_angle;
    void setRotationAngle(const double& rotation_angle);
};

class ArcShape : public Shape {
public:
    ArcShape() = default;
    ArcShape(const QPen &pen, const QBrush& brush);
    std::unique_ptr<Shape> clone() const override;
    void draw(QPainter &painter) const override;
    void draw(QPainter &painter, const ShapeData_t& shape_data) override;
    void drawSelect(QPainter &painter, const ShapeCtx) const override;
    ShapeType type() const override;
    HandlePosition hookTest(const QPointF& pt) const override;
    bool contains(const QPointF &point) const override;
    void setShapeData(const ShapeData_t& shape_data) override;
    void setDrawingProperties(const drawing_properties_t& dp) override;
    void addPoint(const QPointF& p) override;
    QPolygonF getPoints() override;
    void moveRelative(const QPointF &delta) override;
    void resizeShape(const QPointF& startPoint, const QPointF& end, const HandlePosition hp) override;
    void zoomInOut(const qreal& factor) override;
    void serialize(QDataStream &out) const override;
    void deserialize(QDataStream &in) override;
    void setRotationHook(const bool is_selected) override;

private:
    //Arc coordinates
    QPointF m_startPoint;
    QPointF m_endPoint;
    QPointF m_center;
    qreal m_sweep;

    qreal startAngle() const;
    QPointF hookPosition() const;
    void drawArc(QPainter &painter, const QPen& pencil, ShapeCtx) const;
};

class TextShape : public Shape {
public:
    TextShape() = default;
    TextShape(const QPen &pen);
    std::unique_ptr<Shape> clone() const override;
    void draw(QPainter &painter) const override;
    void draw(QPainter &painter, const ShapeData_t& shape_data) override;
    void drawSelect(QPainter &painter, const ShapeCtx) const override;
    ShapeType type() const override;
    HandlePosition hookTest(const QPointF& pt) const override;
    bool contains(const QPointF &point) const override;
    void setShapeData(const ShapeData_t& shape_data) override;
    void setDrawingProperties(const drawing_properties_t& dp) override;
    void addPoint(const QPointF& p) override;
    QPolygonF getPoints() override;
    void moveRelative(const QPointF &delta) override;
    void resizeShape(const QPointF& startPoint, const QPointF& end, const HandlePosition hp) override;
    void zoomInOut(const qreal& factor) override;
    void serialize(QDataStream &out) const override;
    void deserialize(QDataStream &in) override;
    void setRotationAngle(const double& rotation_angle);
    void setRotationHook(const bool is_selected) override;
    //Text Shape framing rectangle
    QRectF m_rect;
    
private:
    QFont m_font;
    bool m_draw_circle;
    QColor m_color;
    qreal  m_rotation_angle;
    QTransform rotationTransform() const;
};
#endif
