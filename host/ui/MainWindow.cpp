#include "MainWindow.h"

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
    setWindowTitle("Mega Box Studio");
    setMinimumSize(960, 600);
    resize(1280, 800);
    setStyleSheet("QMainWindow { background-color: #F3F0E8; }");
}
