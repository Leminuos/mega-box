#include "Sidebar.h"

#include <QButtonGroup>
#include <QVBoxLayout>

#include "Theme.h"
#include "widgets/ConnectionStatus.h"
#include "widgets/NavButton.h"

namespace {

constexpr int FullWidth = 216;
constexpr int CompactWidth = 64;
constexpr int ItemSpacing = 2;
constexpr int ConnectionStatusGap = 8;
constexpr QMargins FullMargins{12, 8, 12, 12};
constexpr QMargins CompactMargins{8, 6, 8, 8};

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

    m_itemLayout->setSpacing(ItemSpacing);

    auto *layout = new QVBoxLayout(this);
    layout->setSpacing(ConnectionStatusGap);
    layout->addLayout(m_itemLayout, 1);
    layout->addWidget(m_connectionStatus);
    setCompact(false);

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

void Sidebar::setCompact(bool isCompact)
{
    setFixedWidth(isCompact ? CompactWidth : FullWidth);
    layout()->setContentsMargins(isCompact ? CompactMargins : FullMargins);
    for (NavButton *button : std::as_const(m_buttons)) {
        button->setCompact(isCompact);
    }
    m_connectionStatus->setCompact(isCompact);
}

void Sidebar::setConnection(Device::State state, const QString &portName)
{
    m_connectionStatus->setConnection(state, portName);
}
