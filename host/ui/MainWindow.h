#pragma once

#include "FramelessWindow.h"

/**
 * Cửa sổ chính của app.
 */
class MainWindow : public FramelessWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
};
