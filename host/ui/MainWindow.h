#pragma once

#include <QMainWindow>

/**
 * Cửa sổ chính của app.
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
};
