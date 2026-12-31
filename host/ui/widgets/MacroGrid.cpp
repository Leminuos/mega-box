#include "MacroGrid.h"

#include <QGridLayout>
#include <QPainter>

#include "../Theme.h"
#include "MacroTile.h"

namespace {

// Kích thước giống màn Macro trên box
constexpr QSize ScreenSize{320, 240};
constexpr int BezelWidth = 12;
constexpr int BezelRadius = 22;
constexpr int ScreenRadius = 6;
constexpr QColor BezelColor{0x0F, 0x0E, 0x0D};
constexpr int TitleHeight = 20;
constexpr int GridLeft = 8;
constexpr int GridTop = 24;
constexpr int TileGap = 8;
constexpr int ColumnCount = 3;
constexpr int RowCount = MacroLayout::SlotCount / ColumnCount;
constexpr QSize HandleSize{40, 4};
constexpr int HandleBottom = 5;

constexpr int SelectionWidth = 3;
constexpr int SelectionGap = 1;
constexpr int SelectionRadius = 16;

} // namespace

MacroGrid::MacroGrid(QWidget *parent) : QWidget(parent)
{
    setFixedSize(ScreenSize + 2 * QSize(BezelWidth, BezelWidth));

    auto *layout = new QGridLayout(this);
    layout->setContentsMargins(BezelWidth + GridLeft, BezelWidth + GridTop, 0, 0);
    layout->setSpacing(TileGap);
    layout->setAlignment(Qt::AlignLeft | Qt::AlignTop);

    for (int slot = 0; slot < MacroLayout::SlotCount; ++slot) {
        auto *tile = new MacroTile(slot);
        connect(tile, &MacroTile::clicked, this, [this, slot] { emit slotClicked(slot); });
        connect(
            tile,
            &MacroTile::keyDropped,
            this,
            [this, slot](int from) { emit swapRequested(from, slot); }
        );
        connect(
            tile,
            &MacroTile::moveRequested,
            this,
            [this, slot](int arrowKey) { moveKey(slot, arrowKey); }
        );
        layout->addWidget(tile, slot / ColumnCount, slot % ColumnCount);
        m_tiles.append(tile);
    }
}

void MacroGrid::setMacroLayout(const MacroLayout &layout)
{
    for (int slot = 0; slot < MacroLayout::SlotCount; ++slot)
        m_tiles[slot]->setKey(layout.keys[slot]);
}

void MacroGrid::setCurrentSlot(int slot)
{
    m_currentSlot = slot;
    update();
}

void MacroGrid::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(BezelColor);
    painter.drawRoundedRect(rect(), BezelRadius, BezelRadius);

    const QRect screen(QPoint(BezelWidth, BezelWidth), ScreenSize);
    painter.setBrush(Theme::Background);
    painter.drawRoundedRect(screen, ScreenRadius, ScreenRadius);

    const int handleLeft = screen.center().x() + 1 - HandleSize.width() / 2;
    const int handleTop = screen.bottom() + 1 - HandleBottom - HandleSize.height();
    const qreal handleRadius = HandleSize.height() / 2.0;
    painter.setBrush(Theme::SurfaceEdge);
    painter.drawRoundedRect(
        QRect(QPoint(handleLeft, handleTop), HandleSize),
        handleRadius,
        handleRadius
    );

    const QRect title(screen.left(), screen.top(), screen.width(), TitleHeight);
    painter.setPen(Theme::TextMuted);
    painter.setFont(Theme::font(Theme::TextStyle::Small));
    painter.drawText(title, Qt::AlignCenter, "Macro");

    const qreal margin = SelectionGap + SelectionWidth / 2.0;
    const QRectF tile = m_tiles[m_currentSlot]->geometry();
    painter.setPen(QPen(Theme::Accent, SelectionWidth));
    painter.setBrush(Qt::NoBrush);
    painter.drawRoundedRect(
        tile.adjusted(-margin, -margin, margin, margin),
        SelectionRadius,
        SelectionRadius
    );
}

void MacroGrid::moveKey(int slot, int arrowKey)
{
    int column = slot % ColumnCount;
    int row = slot / ColumnCount;
    switch (arrowKey) {
    case Qt::Key_Left:  --column; break;
    case Qt::Key_Right: ++column; break;
    case Qt::Key_Up:    --row; break;
    case Qt::Key_Down:  ++row; break;
    }
    if (column < 0 || column >= ColumnCount || row < 0 || row >= RowCount) return;

    const int target = row * ColumnCount + column;
    m_tiles[target]->setFocus();
    emit swapRequested(slot, target);
}
