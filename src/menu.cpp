#include "main.h"

void MainWindow::createMenus() {
    //----------------- File Menu -----------------
    // New option
    //------------
    assert(m_canvas);

    m_file_menu = menuBar()->addMenu("&File");
    QAction *newAction = new QAction("&New", this);
    newAction->setShortcut(QKeySequence::New); // Ctrl+N
    connect(newAction, &QAction::triggered, []() {
    });
    m_file_menu->addAction(newAction);

    //Open option
    //-----------
    QAction *openAction = new QAction("&Open", this);
    openAction->setShortcut(QKeySequence::Open); // Ctrl+Q
    connect(openAction, &QAction::triggered, this, [this]() {
        QString filter = "Vector Graphic Files (*.vec);;All Files (*)";
        m_file_path = QFileDialog::getOpenFileName(
        this, 
        "File open", 
        QDir::currentPath(),
        "Files .vec (*.*)"
    );
    if (m_file_path.isEmpty()) {
        return;
    }
    if (!m_canvas->loadFromFile(m_file_path)) {
        QMessageBox::warning(this, tr("Open Error"), tr("Some shapes could not be created"));
    }
    });
    m_file_menu->addAction(openAction);

    // Save option
    //------------
    QAction *saveAction = new QAction("&Save", this);
    saveAction->setShortcut(QKeySequence::Save);
    m_file_menu->addAction(saveAction);
    connect(saveAction, &QAction::triggered, this, [this]() {
        if (m_file_path.isEmpty())
            saveAs();
        else if (!m_canvas->saveToFile(m_file_path))
            QMessageBox::warning(this, tr("Save Error"), tr("Failed to save the file."));
    });

    QAction *saveAsAction = new QAction("Save as", this);
    saveAsAction->setShortcut(QKeySequence::SaveAs);
    m_file_menu->addAction(saveAsAction);
    connect(saveAsAction, &QAction::triggered, this, &MainWindow::saveAs);

    connect(m_file_menu, &QMenu::aboutToShow, this, [this, saveAction, saveAsAction]() {
        const context_t context = m_canvas->getContext();
        const bool hasShapes = (context.nb_of_shapes > 0);
        saveAction->setEnabled(hasShapes);
        saveAsAction->setEnabled(hasShapes);
    });
    connect(m_file_menu, &QMenu::aboutToHide, this, [saveAction, saveAsAction]() {
        saveAction->setEnabled(true);
        saveAsAction->setEnabled(true);
    });

    m_file_menu->addSeparator();

    // Exit option
    //-------------
    QAction *exitAction = new QAction("E&xit", this);
    exitAction->setShortcut(QKeySequence::Quit); // Ctrl+Q
    exitAction->setMenuRole(QAction::NoRole);    // Mac OS stuff
    connect(exitAction, &QAction::triggered, []() {
        QApplication::quit();
    });
    m_file_menu->addAction(exitAction);

    //------------------ Edit Menu --------------
    m_edit_menu = menuBar()->addMenu("&Edit");
    // Undo option
    //-------------
    QAction *undoAction = new QAction("&Undo shape", this);
    undoAction->setShortcut(QKeySequence::Undo); // Ctrl+Z
    connect(undoAction, &QAction::triggered, m_canvas.get(), &DrawingCanvas::undoLast);
    m_edit_menu->addAction(undoAction);

    // Clear all option
    //-----------------
    QAction *clearAction = new QAction("&Clear All", this);
    connect(clearAction, &QAction::triggered, m_canvas.get(), &DrawingCanvas::clearAll);
    m_edit_menu->addAction(clearAction);

    // copy option
    QAction *copyAction = new QAction("Copy", this);
    copyAction->setShortcut(QKeySequence::Copy);
    connect(copyAction, &QAction::triggered, m_canvas.get(), &DrawingCanvas::copy);
    m_edit_menu->addAction(copyAction);

    // paste option
    QAction *pasteAction = new QAction("Paste", this);
    pasteAction->setShortcut(QKeySequence::Paste);
    connect(pasteAction, &QAction::triggered, m_canvas.get(), &DrawingCanvas::paste);
    m_edit_menu->addAction(pasteAction);

    // only enable/disable here
    connect(m_edit_menu, &QMenu::aboutToShow, this, [this, copyAction]() {
        const context_t context = m_canvas->getContext();
        bool shapes_are_grouped = (context.nb_of_grouped_shapes > 0);
        copyAction->setEnabled(context.shape_selected != nullptr || shapes_are_grouped);
        
    });
    connect(m_edit_menu, &QMenu::aboutToHide, this, [copyAction]() {
        copyAction->setEnabled(true);     // keep Ctrl+C working
    });

    // Add the pen width menu
    penWidthPickMenu(m_edit_menu);

    //------------------- View Menu --------------------
    m_view_menu = menuBar()->addMenu("&View");

    // Zoom In option
    //----------------
    QAction *zoomInAction = new QAction("&Zoom In", this);
    connect(zoomInAction, &QAction::triggered, this, [this]() {
        m_canvas->zommInOut(1.2);
    });
    m_view_menu->addAction(zoomInAction);

    // Zoom Out option
    //----------------
    QAction *zoomOutAction = new QAction("&Zoom Out", this);
    connect(zoomOutAction, &QAction::triggered, this, [this]() {
        m_canvas->zommInOut(0.8);
    });
    m_view_menu->addAction(zoomOutAction);


    // Help Menu
    m_help_menu = menuBar()->addMenu("&Help");
    // About option
    //--------------
    QAction *aboutAction = new QAction("&About", this);
    connect(aboutAction, &QAction::triggered, this, [this]() {
        QMessageBox::about(this, "About", "Qt Paint 0.1");
    });
    m_help_menu->addAction(aboutAction);                 
}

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
        [](int w) { 
            return createLinePreviewIcon(Qt::SolidLine, w,  QSize(48, 20), Qt::black); 
        }, 
        Parameters::default_width,  // initialWidth
        // Callback signature only receives (int width)
        [this](int width) {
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

void MainWindow::showContextMenu(const QPoint &pos) {
    /*
        Context menu popping-up on mouse right click
    */
    assert(m_canvas);
    QMenu contextMenu(tr("Context Menu"), this);
    QFont font = contextMenu.font();
    font.setPointSize(13);
    contextMenu.setFont(font);
    /*
        Recover DrawingCanvas context
    */
    const context_t context = m_canvas->getContext();
    const Shape* shape = context.shape_selected;
    if (shape != nullptr) {

        // the sape is selected
        QAction *copy_action = contextMenu.addAction("Clone");
        connect(copy_action, &QAction::triggered, this, [this]() {m_canvas->cloneShape();});

        QAction *action_zoom_in = contextMenu.addAction("Zoom In");
        connect(action_zoom_in, &QAction::triggered, this, [this]() {m_canvas->setShapeZoomFactor(1.1);});

        QAction *action_zoom_out = contextMenu.addAction("Zoom Out");
        connect(action_zoom_out, &QAction::triggered, this, [this]() {m_canvas->setShapeZoomFactor(0.9);});

        QAction *action_remove = contextMenu.addAction("Delete");
        connect(action_remove, &QAction::triggered, this, [this]() {m_canvas->removeShape();});

        contextMenu.addSeparator();

        if (shape->type() == ShapeType::Text) {
            QAction* textColorAction = colorPick(&contextMenu, "Text Color", createPencilIcon, Qt::white, [this](const QColor& c) {
                drawing_properties_t data;
                data.line_color = c;
                m_canvas->setDrawingProperties(data);
            });
            contextMenu.addAction(textColorAction);

            QAction *chooseFontAction = contextMenu.addAction(createAbIcon(), tr("Font"));
            chooseFontAction->setIconVisibleInMenu(true);
            QMenu* pContextMenu = &contextMenu;
            connect(chooseFontAction, &QAction::triggered, this, [this, pContextMenu]() {
                bool ok = false;
                drawing_properties_t data;
                QFont myfont = QFontDialog::getFont(&ok, pContextMenu->font(), this, QObject::tr("Select a Font"), QFontDialog::DontUseNativeDialog);
                if (ok) {
                    data.font = myfont;
                    m_canvas->setDrawingProperties(data);
                }
            });            
        }
        else {

            // add a sub-menu for different line styles
            connectPenStyleSubmenu(contextMenu, font);
            connectPenWidthSubmenu(contextMenu, font);
            if (shape->type() == ShapeType::Line) {
                connectLineEndPointSubmenu(contextMenu, font);
                connectLineBasePointSubmenu(contextMenu, font);
            }

            QAction* penColorAction = colorPick(&contextMenu, "Pen Color", createPencilIcon, Qt::white, [this](const QColor& c) {
                drawing_properties_t data;
                data.line_color = c;
                m_canvas->setDrawingProperties(data);
            });
            // Add action to context menu
            contextMenu.addAction(penColorAction);

            if (shape->type() == ShapeType::Circle
                || shape->type() == ShapeType::Rectangle
                || shape->type() == ShapeType::Polygon) {
                // add brush color picker for those shapes
                QAction* brushColorAction = colorPick(&contextMenu, "Brush Color", createBrushIcon, Qt::white, [this](const QColor& c) {
                    drawing_properties_t data;
                    data.brush_color = c;
                    m_canvas->setDrawingProperties(data);
                });
                // Add action to context menu
                contextMenu.addAction(brushColorAction);

                QAction* transparentBrushAction = contextMenu.addAction("Transparent");               
                // Add action to context menu
                connect(transparentBrushAction, &QAction::triggered, this, [this]() {
                    drawing_properties_t data;
                    data.brush_color = Qt::NoBrush;
                    m_canvas->setDrawingProperties(data);
                });
            }
        }
    }
    else if (context.nb_of_grouped_shapes >0) {

        QAction *action_clone = contextMenu.addAction("Clone");
        connect(action_clone, &QAction::triggered, this, [this]() {m_canvas->cloneGroup();});

        QAction *action_zoom_in = contextMenu.addAction("Zoom In");
        connect(action_zoom_in, &QAction::triggered, this, [this]() {m_canvas->setGroupZoomFactor(1.1);});

        QAction *action_zoom_out = contextMenu.addAction("Zoom Out");
        connect(action_zoom_out, &QAction::triggered, this, [this]() {m_canvas->setGroupZoomFactor(0.9);});

        QAction *action_remove = contextMenu.addAction("Remove");
        connect(action_remove, &QAction::triggered, this, [this]() {m_canvas->removeGroup();});
    }
    // last step of Polygon drawing
    else if (context.tool_mode == ToolMode::Polygon) {
        QAction *action_keep = contextMenu.addAction("Done");
        connect(action_keep, &QAction::triggered, this, [this]() {m_canvas->restoreShape();});
    }
    contextMenu.exec(this->mapToGlobal(pos));
}
