#ifndef MANAGERS_H
#define MANAGERS_H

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
    PositionManager() : m_current_pos(0.0, 0.0), m_start_pos(0.0, 0.0), m_resize_start_pos(0.0, 0.0) {
    }
    //Setters
    void setStartPos(const QPointF& position) {
        m_start_pos = position;
    }
    void setCurrentPos(const QPointF& position) {
        m_current_pos = position;
    }
    void setResizeStartPos(const QPointF& position) {
        m_resize_start_pos = position;
    }
    //Getters
    const QPointF& getStartPos() const {
        return m_start_pos;
    }
    const QPointF getCurrentPos() const {
        return m_current_pos;
    }
    const QPointF getResizeStartPos() const {
        return m_resize_start_pos;
    }
};

class CursorManager {
    /*
        - manage QT cursors using setOverrideCursor and restoreOverrideCursor;
        - prevent overlap cursor stacking;
    */
    std::map<Qt::CursorShape, int> m_cursor_map;
    bool m_debug;

    public:
    CursorManager(const bool debug_flag) {
        m_cursor_map.clear();
        m_debug = debug_flag;
    }

    void setCursor(const Qt::CursorShape& shape) {
        auto [it, inserted] = m_cursor_map.try_emplace(shape, 1);
        if(inserted) {
            qDebug() << "override cursor" << shape;
            QGuiApplication::setOverrideCursor(shape);
        }
        else
            qDebug() << "cursor already used" << shape;
    }

    void restoreCursor(const Qt::CursorShape& shape) {
        auto it = m_cursor_map.find(shape);
        if (it != m_cursor_map.end()) {
            m_cursor_map.erase(shape);
            qDebug() << "restore cursor" << shape;
            QGuiApplication::restoreOverrideCursor();
        } else
            qDebug() << "cursor not used" << shape;
    }

    void display() {
        // debugging
        if(!m_debug)
            return;
        if (m_cursor_map.empty())
            qDebug() << "overrided cursors (None)";
        else {
            qDebug() << "----------------";
            for (const auto &entry : m_cursor_map) {
                qDebug() << "cursor" << entry.first;
            } 
        }
    }
};

#endif
