#include "MainWindow.h"

#include <QVBoxLayout>

#include "TitleBar.h"

namespace {

constexpr QSize MinimumSize{960, 600};
constexpr QSize DefaultSize{1280, 800};

} // namespace

MainWindow::MainWindow(QWidget *parent) : FramelessWindow(parent)
{
    setWindowTitle("Mega Box Studio");
    setMinimumSize(MinimumSize);
    resize(DefaultSize);

    auto *titleBar = new TitleBar(this);
    setTitleBar(titleBar);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(titleBar);
    layout->addStretch();
}
