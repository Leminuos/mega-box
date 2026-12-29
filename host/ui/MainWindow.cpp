#include "MainWindow.h"

#include <QGridLayout>
#include <QStackedWidget>

#include "Sidebar.h"
#include "TitleBar.h"
#include "pages/Page.h"

namespace {

constexpr QSize MinimumSize{960, 600};
constexpr QSize DefaultSize{1280, 800};
constexpr int FullSidebarMinWidth = 1100;

} // namespace

MainWindow::MainWindow(QWidget *parent)
    : FramelessWindow(parent),
      m_sidebar(new Sidebar),
      m_pages(new QStackedWidget)
{
    setWindowTitle("Mega Box Studio");
    setMinimumSize(MinimumSize);
    resize(DefaultSize);

    auto *titleBar = new TitleBar(this);
    setTitleBar(titleBar);

    auto *layout = new QGridLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(titleBar, 0, 0, 1, 2);
    layout->addWidget(m_sidebar, 1, 0);
    layout->addWidget(m_pages, 1, 1);

    connect(m_sidebar, &Sidebar::itemSelected, m_pages, &QStackedWidget::setCurrentIndex);
    addPages();
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    FramelessWindow::resizeEvent(event);
    m_sidebar->setCompact(width() < FullSidebarMinWidth);
}

void MainWindow::addPages()
{
    addPage("nav_overview", new Page("Tổng quan"));
    addPage("nav_macro", new Page("Macro"));
    addPage("nav_home", new Page("Trang chính & Dock"));
    addPage("nav_monitor", new Page("Theo dõi PC"));
    addPage("nav_audio", new Page("Âm thanh & Media"));
    addPage("nav_notifications", new Page("Thông báo"));
    addPage("nav_power", new Page("Nguồn"));
    m_sidebar->addStretch();
    addPage("nav_settings", new Page("Cài đặt"));
}

void MainWindow::addPage(const QString &icon, Page *page)
{
    m_sidebar->addItem(icon, page->title());
    m_pages->addWidget(page);
}
