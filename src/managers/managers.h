#ifndef MANAGERS_H
#define MANAGERS_H

#include "shapes.h"
#include <QFile>
#include <QPointF>
#include <QDebug>
#include <QGuiApplication>
#include <QCursor>
#include <map>

class PositionManager {

    QPointF m_current_pos;
    QPointF m_start_pos;
    QPointF m_resize_start_pos;

    public:
    PositionManager();
    //Setters
    void setStartPos(const QPointF& position);
    void setCurrentPos(const QPointF& position);
    void setResizeStartPos(const QPointF& position);

    //Getters
    const QPointF& getStartPos() const;
    const QPointF getCurrentPos() const;
    const QPointF getResizeStartPos() const;
};

class CursorManager {
    /*
        - manage QT cursors using setOverrideCursor and restoreOverrideCursor;
        - prevent overlap cursor stacking;
    */
    std::map<Qt::CursorShape, int> m_cursor_map;
    bool m_debug;

    public:
    CursorManager(const bool debug_flag);
    void setCursor(const Qt::CursorShape& shape);
    void restoreCursor(const Qt::CursorShape& shape);
    void display();
};

class Persistency_Manager {
    /*
        implement save to file and load shapes from a file
    */
    std::list<std::unique_ptr<Shape>>& m_shapes;

public:
    explicit Persistency_Manager(std::list<std::unique_ptr<Shape>>& shapes);
    bool saveToFile(const QString &filePath) const;
    bool loadFromFile(const QString &filePath);
};

#endif
