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

constexpr double EPSILON = 2.0; // Tolerance for point-on-line checks
constexpr qreal handle_size = 8.0;
constexpr qreal hit_padding = 4.0;
constexpr qreal min_radius = 4.0;
constexpr qreal tollerance_radius = 8.0;
constexpr qreal hook_tollerance = 5;

enum class ShapeType : uint8_t {
    Line = 1,
    Circle = 2,
    Rectangle = 3,
    Polygon = 4,
    Arc = 5,
    Text = 6,
    None
};

enum HandlePosition : uint8_t {
    None = 0,
    TopCenter,
    BottomCenter,
    LeftCenter,
    RightCenter,
    StartPoint,
    EndPoint,
    ArcHook,
    Inside
};

enum DrawingMode : uint8_t {
    Drawing,
    Preview,
    Final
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

enum class w_wo_hooks : uint8_t {
    wo_hooks,
    w_hooks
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
    std::optional<bool>         bold_text;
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
    // shape select pen and brush
    QBrush m_shape_select_brush;
    QPen m_shape_select_pencil;
    // zooming hooks pen and brush
    QPen m_hook_pen;
    QBrush m_hook_brush;

public:
    QString m_text;
    Shape() = default;
    Shape(QPen pen, QBrush brush);
    virtual ~Shape() = default;

    // for Shape cloning
    virtual std::unique_ptr<Shape> clone() const = 0;

    //draw methods
    virtual void draw(QPainter &painter) const = 0;
    // draw preview
    virtual void draw(QPainter &painter, const ShapeData_t& shape_data) const = 0;
    // draw a selected shape
    virtual void drawSelect(QPainter &painter, const w_wo_hooks draw_hooks) const = 0;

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

    // context help
    void toolHint(const QPoint &point, const QString& explanation);
};

// -------------------------------------------------------------
// 2. CONCRETE SHAPES (Line, Circle...)
// -------------------------------------------------------------
class LineShape : public Shape {
public:
    LineShape() = default;
    LineShape(const QLineF &line, const QPen &pen, const QBrush& brush);
    std::unique_ptr<Shape> clone() const override;
    void draw(QPainter &painter) const override;
    void draw(QPainter &painter, const ShapeData_t& shape_data) const override;
    void drawSelect(QPainter &painter, const w_wo_hooks draw_hooks) const override;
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

private:
    //coordinates
    QLineF m_line;
    endpoint_t m_endpoint;
    QPointF hookCenter(HandlePosition hp) const;
    void drawArrowWidhEndPoint(QPainter &painter) const;
    void drawBaseEndpoints(QPainter &painter) const;
};

class CircleShape : public Shape {
public:
    CircleShape() = default;
    CircleShape(const QPointF &center, qreal radius, const QPen &pen, const QBrush &brush);
    std::unique_ptr<Shape> clone() const override;
    void draw(QPainter &painter) const override;
    void draw(QPainter &painter, const ShapeData_t& shape_data) const override;
    void drawSelect(QPainter &painter, const w_wo_hooks draw_hooks) const override;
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
    void draw(QPainter &painter, const ShapeData_t& shape_data) const override;
    void drawSelect(QPainter &painter, const w_wo_hooks draw_hooks) const override;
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

private:
    QRectF getHandleRect(const QPointF& center) const;
    //coordinates
    QRectF m_rectangle;
};

class PolygonShape : public Shape {
public:
    PolygonShape() = default;
    PolygonShape(const QPen &pen, const QBrush& brush);
    std::unique_ptr<Shape> clone() const override;
    void draw(QPainter &painter) const override;
    void draw(QPainter &painter, const ShapeData_t& shape_data) const override;
    void drawSelect(QPainter &painter, const w_wo_hooks draw_hooks) const override;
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

private:
    //coordinates
    QPolygonF m_points;
};

class ArcShape : public Shape {
public:
    ArcShape() = default;
    ArcShape(const QPen &pen, const QBrush& brush);
    std::unique_ptr<Shape> clone() const override;
    void draw(QPainter &painter) const override;
    void draw(QPainter &painter, const ShapeData_t& shape_data) const override;
    void drawSelect(QPainter &painter, const w_wo_hooks draw_hooks) const override;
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

private:
    //Arc coordinates
    mutable QPointF m_startPoint;
    mutable QPointF m_endPoint;
    mutable QPointF m_center;
    mutable qreal m_sweep;

    qreal startAngle() const;
    QPointF hookPosition() const;
    void drawArc(QPainter &painter, const QPen& pencil, DrawingMode dm) const;
    void drawCircleHandle(QPainter& painter, const QPointF& pt, const QColor& color, const QString& label) const;
    void drawRectHandle(QPainter& painter, const QPointF& pt, const QColor& color, const QString& label) const;
};

class TextShape : public Shape {
public:
    TextShape() = default;
    TextShape(const QPen &pen);
    std::unique_ptr<Shape> clone() const override;
    void draw(QPainter &painter) const override;
    void draw(QPainter &painter, const ShapeData_t& shape_data) const override;
    void drawSelect(QPainter &painter, const w_wo_hooks draw_hooks) const override;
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
    //Text Shape framing rectangle
    QRectF m_rect;
    
private:
    mutable QFont  m_font;
    QColor  m_color;
    double  m_rotation_angle;
    QRectF  getHandleRect(const QPointF& center) const;
};
#endif