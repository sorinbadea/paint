
#include "managers.h"

PositionManager::PositionManager() :
m_current_pos(0.0, 0.0), m_start_pos(0.0, 0.0), m_resize_start_pos(0.0, 0.0) {
}

//Setters
void PositionManager::setStartPos(const QPointF& position) {
    m_start_pos = position;
}
void PositionManager::setCurrentPos(const QPointF& position) {
    m_current_pos = position;
}
void PositionManager::setResizeStartPos(const QPointF& position) {
    m_resize_start_pos = position;
}
//Getters
const QPointF& PositionManager::getStartPos() const {
    return m_start_pos;
}
const QPointF PositionManager::getCurrentPos() const {
    return m_current_pos;
}
const QPointF PositionManager::getResizeStartPos() const {
    return m_resize_start_pos;
}

CursorManager::CursorManager(const bool debug_flag) {
    m_cursor_map.clear();
    m_debug = debug_flag;
}

void CursorManager::setCursor(const Qt::CursorShape& shape) {
    auto [it, inserted] = m_cursor_map.try_emplace(shape, 1);
    if(inserted) {
        #if ENABLE_LOGGING
            qDebug() << "override cursor" << shape;
        #endif
        QGuiApplication::setOverrideCursor(shape);
    }
    else {
        #if ENABLE_LOGGING
            qDebug() << "cursor already used" << shape;
        #endif
    }
}

void CursorManager::restoreCursor(const Qt::CursorShape& shape) {
    auto it = m_cursor_map.find(shape);
    if (it != m_cursor_map.end()) {
        m_cursor_map.erase(shape);
        #if ENABLE_LOGGING
            qDebug() << "restore cursor" << shape;
        #endif
        QGuiApplication::restoreOverrideCursor();
    } else {
        #if ENABLE_LOGGING
            qDebug() << "cursor not used" << shape;
        #endif
    }
}

void CursorManager::display() {
    // debugging
    #if ENABLE_LOGGING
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
    #endif
}

Persistency_Manager::Persistency_Manager(std::list<std::unique_ptr<Shape>>& shapes)
    : m_shapes(shapes) {
}

bool Persistency_Manager::saveToFile(const QString &filePath) const {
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

bool Persistency_Manager::loadFromFile(const QString &filePath) {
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
    return result;
}
