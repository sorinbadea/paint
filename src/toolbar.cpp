#include "main.h"

void MainWindow::createToolbars() {
    // Create the Toolbars
    // Left toolbar, Pen and Brush pickers
    //-------------------------------------
    assert(m_canvas);
    QToolBar* left_toolbar = new QToolBar("Pencils", this);
    addToolBar(left_toolbar);
    left_toolbar->setMovable(false);
    left_toolbar->setStyleSheet(R"(
        QToolBar {
            spacing: 4px;
            padding: 2px;
        }
        QToolButton {
            border: 1px solid transparent;
            border-radius: 4px;
            padding: 4px;
            background: transparent;
        }
        QToolButton:hover {
            background: #97f0fa;
            border: 1px solid #9fc4e8;
        }
        QToolButton:pressed {
            background: #bcd8f2;
        }
        QToolButton:checked {
            background: #3b82f6;        /* strong selected color */
            border: 1px solid #1d4ed8;
            color: white;                 /* text-only buttons */
        }
        QToolButton:checked:hover {
            background: #2563eb;
        }
    )");

    addToolBar(Qt::LeftToolBarArea, left_toolbar);
    // Drawing color picker
    colorPick(left_toolbar, "Pen Color", createPencilIcon, Qt::white, [this](const QColor& c) {
        drawing_properties_t data;
        data.line_color = c;
        m_canvas->setDrawingProperties(data);
        m_pen_width_action->setIcon(createLinePreviewIcon(Qt::SolidLine, m_pen_width, QSize(48, 20), c));
    });

    // Brush color picker
    colorPick(left_toolbar, "Brush Color", createBrushIcon, Qt::white, [this](const QColor& c) {
        drawing_properties_t data;
        data.brush_color = c;
        m_canvas->setDrawingProperties(data);
    });

    // Pen width picker
    m_pen_width_action = penWidthPickMenu(
        left_toolbar, 
        "Pen Width", 
        // Capture drawing_color by value so icon_creator matches std::function<QIcon(int)>
        [](unsigned w) { 
            return createLinePreviewIcon(Qt::SolidLine, w,  QSize(48, 20), Qt::black); 
        }, 
        Parameters::default_width,  // initialWidth
        // Callback signature only receives (int width)
        [this](unsigned width) {
            drawing_properties_t data;
            data.pen_width = width;
            m_canvas->setDrawingProperties(data);
            m_pen_width = width;
        }
    );

    // top tool bar, Line, Circle, Rectangle, Polygon and Select actions
    //------------------------------------------------------------------
    QToolBar* top_toolbar = new QToolBar("Shape Tools", this);
    addToolBar(top_toolbar);
    top_toolbar->setMovable(false);
    QActionGroup *toolGroup = new QActionGroup(this);
    top_toolbar->setStyleSheet(R"(
        QToolBar {
            spacing: 4px;
            padding: 2px;
        }
        QToolButton {
            border: 1px solid transparent;
            border-radius: 4px;
            padding: 4px;
            background: transparent;
        }
        QToolButton:hover {
            background: #97f0fa;
            border: 1px solid #9fc4e8;
        }
        QToolButton:pressed {
            background: #bcd8f2;
        }
        QToolButton:checked {
            background: #3b82f6;        /* strong selected color */
            border: 1px solid #1d4ed8;
            color: white;                 /* text-only buttons */
        }
        QToolButton:checked:hover {
            background: #2563eb;
        }
    )");

    addToolBar(Qt::TopToolBarArea, top_toolbar);
    top_toolbar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);

    // 1. Add Line Action with custom icon
    QAction *lineToolBarAction = new QAction(createLineIcon(), "Line", this);
    lineToolBarAction->setCheckable(true); // Useful for toggle mode selection
    top_toolbar->addAction(lineToolBarAction);
    toolGroup->addAction(lineToolBarAction);
    connect(lineToolBarAction, &QAction::triggered, this, [this]() {
        m_canvas->setMode(ToolMode::Line);
    });

    // 2. Add Circle Action with custom icon
    QAction *circleToolBarAction = new QAction(createCircleIcon(), "Circle", this);
    circleToolBarAction->setCheckable(true);
    top_toolbar->addAction(circleToolBarAction);
    toolGroup->addAction(circleToolBarAction);
    connect(circleToolBarAction, &QAction::triggered, this, [this]() {
        m_canvas->setMode(ToolMode::Circle);
    });

    // 3. Add Rectangle Action with custom icon
    QAction *rectangleToolBarAction = new QAction(createRectangleIcon(), "Rectangle", this);
    rectangleToolBarAction->setCheckable(true);
    top_toolbar->addAction(rectangleToolBarAction);
    toolGroup->addAction(rectangleToolBarAction);
    connect(rectangleToolBarAction, &QAction::triggered, this, [this]() {
        m_canvas->setMode(ToolMode::Rectangle);
    });

    // 4. Add Polygon Action with custom icon
    QAction *polygonToolBarAction = new QAction(createPolygonIcon(), "Polygon", this);
    polygonToolBarAction->setCheckable(true);
    top_toolbar->addAction(polygonToolBarAction);
    toolGroup->addAction(polygonToolBarAction);
    connect(polygonToolBarAction, &QAction::triggered, this, [this]() {
        m_canvas->setMode(ToolMode::Polygon);
    });

    // 5. Add Arc Action with custom icon
    QAction *arcToolBarAction = new QAction(createArcToolIcon(), "Arc", this);
    arcToolBarAction->setCheckable(true);
    top_toolbar->addAction(arcToolBarAction);
    toolGroup->addAction(arcToolBarAction);
    connect(arcToolBarAction, &QAction::triggered, this, [this]() {
        m_canvas->setMode(ToolMode::Arc);
    });

    // 6. Add Text shape option
    QAction *textIconAction = new QAction(createAbIcon(), "Text", this);
    textIconAction->setCheckable(true);
    top_toolbar->addAction(textIconAction);
    toolGroup->addAction(textIconAction);
    connect(textIconAction, &QAction::triggered, this, [this]() {
        m_canvas->setMode(ToolMode::Text);
    });

    // 7. Add Select Action with custom icon
    QAction *selectToolBarAction = new QAction(createSelectIcon(), "Select", this);
    selectToolBarAction->setCheckable(true);
    top_toolbar->addAction(selectToolBarAction);
    toolGroup->addAction(selectToolBarAction);
    connect(selectToolBarAction, &QAction::triggered, this, [this]() {
        m_canvas->setMode(ToolMode::Select);
    });

    // 8. Add Group shapes option
    QAction *groupToolBarAction = new QAction(createGroupIcon(), "Group", this);
    groupToolBarAction->setCheckable(true);
    top_toolbar->addAction(groupToolBarAction);
    toolGroup->addAction(groupToolBarAction);
    connect(groupToolBarAction, &QAction::triggered, this, [this]() {
        m_canvas->setMode(ToolMode::Group);
    });
}
