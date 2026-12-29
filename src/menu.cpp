#include "main.h"

void MainWindow::createMenus() {
    //----------------- File Menu -----------------
    // New option
    //------------
    assert(m_canvas);

    QMenu* file_menu = menuBar()->addMenu("&File");
    QAction *newAction = new QAction("&New", this);
    newAction->setShortcut(QKeySequence::New); // Ctrl+N
    connect(newAction, &QAction::triggered, []() {
    });
    file_menu->addAction(newAction);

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
    file_menu->addAction(openAction);

    // Save option
    //------------
    QAction *saveAction = new QAction("&Save", this);
    saveAction->setShortcut(QKeySequence::Save);
    file_menu->addAction(saveAction);
    connect(saveAction, &QAction::triggered, this, [this]() {
        if (m_file_path.isEmpty())
            saveAs();
        else if (!m_canvas->saveToFile(m_file_path))
            QMessageBox::warning(this, tr("Save Error"), tr("Failed to save the file."));
    });

    QAction *saveAsAction = new QAction("Save as", this);
    saveAsAction->setShortcut(QKeySequence::SaveAs);
    file_menu->addAction(saveAsAction);
    connect(saveAsAction, &QAction::triggered, this, &MainWindow::saveAs);

    connect(file_menu, &QMenu::aboutToShow, this, [this, saveAction, saveAsAction]() {
        const context_t context = m_canvas->getContext();
        const bool hasShapes = (context.nb_of_shapes > 0);
        saveAction->setEnabled(hasShapes);
        saveAsAction->setEnabled(hasShapes);
    });
    connect(file_menu, &QMenu::aboutToHide, this, [saveAction, saveAsAction]() {
        saveAction->setEnabled(true);
        saveAsAction->setEnabled(true);
    });

    file_menu->addSeparator();

    // Exit option
    //-------------
    QAction *exitAction = new QAction("E&xit", this);
    exitAction->setShortcut(QKeySequence::Quit); // Ctrl+Q
    exitAction->setMenuRole(QAction::NoRole);    // Mac OS stuff
    connect(exitAction, &QAction::triggered, []() {
        QApplication::quit();
    });
    file_menu->addAction(exitAction);

    //------------------ Edit Menu --------------
    QMenu* edit_menu = menuBar()->addMenu("&Edit");
    // Undo option
    //-------------
    QAction *undoAction = new QAction("&Undo shape", this);
    undoAction->setShortcut(QKeySequence::Undo); // Ctrl+Z
    connect(undoAction, &QAction::triggered, m_canvas, &DrawingCanvas::undoLast);
    edit_menu->addAction(undoAction);

    // Clear all option
    //-----------------
    QAction *clearAction = new QAction("&Clear All", this);
    connect(clearAction, &QAction::triggered, m_canvas, &DrawingCanvas::clearAll);
    edit_menu->addAction(clearAction);

    // copy option
    QAction *copyAction = new QAction("Copy", this);
    copyAction->setShortcut(QKeySequence::Copy);
    connect(copyAction, &QAction::triggered, m_canvas, &DrawingCanvas::copy);
    edit_menu->addAction(copyAction);

    // paste option
    QAction *pasteAction = new QAction("Paste", this);
    pasteAction->setShortcut(QKeySequence::Paste);
    connect(pasteAction, &QAction::triggered, this, [this]() {
        m_canvas->paste(m_point);
    });
    edit_menu->addAction(pasteAction);

    // only enable/disable here
    connect(edit_menu, &QMenu::aboutToShow, this, [this, copyAction, pasteAction]() {
        const context_t context = m_canvas->getContext();
        bool shapes_are_grouped = (context.nb_of_grouped_shapes > 0);
        copyAction->setEnabled(context.shape_selected != nullptr || shapes_are_grouped);
        pasteAction->setEnabled(context.nb_of_copied_shapes >0);
    });
    connect(edit_menu, &QMenu::aboutToHide, this, [copyAction]() {
        copyAction->setEnabled(true);     // keep Ctrl+C working
    });

    // Add the pen width menu
    penWidthPickMenu(edit_menu);

    //------------------- View Menu --------------------
    QMenu* view_menu = menuBar()->addMenu("&View");

    // Zoom In option
    //----------------
    QAction *zoomInAction = new QAction("&Zoom In", this);
    connect(zoomInAction, &QAction::triggered, this, [this]() {
        m_canvas->zommInOut(1.2);
    });
    view_menu->addAction(zoomInAction);

    // Zoom Out option
    //----------------
    QAction *zoomOutAction = new QAction("&Zoom Out", this);
    connect(zoomOutAction, &QAction::triggered, this, [this]() {
        m_canvas->zommInOut(0.8);
    });
    view_menu->addAction(zoomOutAction);


    // Help Menu
    QMenu* help_menu = menuBar()->addMenu("&Help");
    // About option
    //--------------
    QAction *aboutAction = new QAction("&About", this);
    connect(aboutAction, &QAction::triggered, this, [this]() {
        QMessageBox::about(this, "About", "Qt Paint 0.1");
    });
    help_menu->addAction(aboutAction);                 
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
    m_point = pos;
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
    // propose a Paste button
    else if (context.nb_of_copied_shapes >0) {
        QAction *action_paste = contextMenu.addAction("Paste");
        connect(action_paste, &QAction::triggered, this, [this]() {m_canvas->paste(m_point);});
    }
    contextMenu.exec(this->mapToGlobal(pos));
}
