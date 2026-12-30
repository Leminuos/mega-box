#include "Sidebar.h"

#include <QButtonGroup>
#include <QVBoxLayout>

#include "Theme.h"
#include "widgets/ConnectionStatus.h"
#include "widgets/NavButton.h"

namespace {

constexpr int Width = 216;
constexpr int ItemSpacing = 2;
constexpr int ConnectionStatusGap = 8;
constexpr QMargins Margins{12, 8, 12, 12};

} // namespace

Sidebar::Sidebar(QWidget *parent)
    : QWidget(parent),
      m_itemLayout(new QVBoxLayout),
      m_connectionStatus(new ConnectionStatus),
      m_group(new QButtonGroup(this))
{
    QPalette framePalette = palette();
    framePalette.setColor(QPalette::Window, Theme::FrameBackground);
    setPalette(framePalette);
    setAutoFillBackground(true);
    setFixedWidth(Width);

    m_itemLayout->setSpacing(ItemSpacing);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(Margins);
    layout->setSpacing(ConnectionStatusGap);
    layout->addLayout(m_itemLayout, 1);
    layout->addWidget(m_connectionStatus);

    connect(m_group, &QButtonGroup::idClicked, this, &Sidebar::itemSelected);
}

void Sidebar::addItem(const QString &icon, const QString &title)
{
    auto *button = new NavButton(icon, title, this);
    button->setChecked(m_buttons.isEmpty());
    m_group->addButton(button, m_buttons.size());
    m_itemLayout->addWidget(button);
    m_buttons.append(button);
}

void Sidebar::selectItem(int index)
{
    m_buttons.at(index)->click();
}

void Sidebar::addStretch()
{
    m_itemLayout->addStretch();
}

void Sidebar::setConnection(Device::State state, const QString &portName)
{
    m_connectionStatus->setConnection(state, portName);
}
