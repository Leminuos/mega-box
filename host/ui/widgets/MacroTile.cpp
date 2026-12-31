#include "MacroTile.h"

#include <QApplication>
#include <QDrag>
#include <QDragEnterEvent>
#include <QMimeData>
#include <QMouseEvent>
#include <QPainter>

#include "../Theme.h"
#include "FocusOutline.h"

namespace {

// Kích thước giống màn Macro trên box
constexpr QSize TileSize{96, 97};
constexpr int Radius = 14;
constexpr int EdgeHeight = 2;
constexpr int BadgeSize = 40;
constexpr int BadgeRadius = 12;
constexpr int BadgeTop = 16;
constexpr int IconSize = 24;
constexpr int NameTop = 60;
constexpr int NameHeight = 20;
constexpr int NameMargin = 4;
constexpr int DashWidth = 2;

const QString SlotMimeType = "application/x-megabox-macro-slot";

} // namespace

MacroTile::MacroTile(int slot, QWidget *parent)
    : QAbstractButton(parent),
      m_slot(slot),
      m_focusOutline(new FocusOutline(this))
{
    setAcceptDrops(true);
    setAttribute(Qt::WA_Hover);
    setCursor(Qt::PointingHandCursor);
    setFixedSize(TileSize);
    setFocusPolicy(Qt::StrongFocus);
    setKey(std::nullopt);
}

void MacroTile::setKey(const std::optional<MacroKey> &key)
{
    m_key = key;
    setAccessibleName(
        key ? "Sửa nút " + key->name : QString("Thêm nút vào ô %1").arg(m_slot + 1)
    );
    update();
}

void MacroTile::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    if (m_key) drawKeyBackground(painter);
    else drawAddBackground(painter);
    drawContent(painter);
}

void MacroTile::mousePressEvent(QMouseEvent *event)
{
    m_pressPosition = event->position().toPoint();
    QAbstractButton::mousePressEvent(event);
}

void MacroTile::mouseMoveEvent(QMouseEvent *event)
{
    const QPoint offset = event->position().toPoint() - m_pressPosition;
    const bool isFarEnough = offset.manhattanLength() >= QApplication::startDragDistance();
    if (m_key && isDown() && isFarEnough) startDrag();
    else QAbstractButton::mouseMoveEvent(event);
}

void MacroTile::keyPressEvent(QKeyEvent *event)
{
    const bool isArrow = event->key() >= Qt::Key_Left && event->key() <= Qt::Key_Down;
    if (isArrow && event->modifiers().testFlag(Qt::AltModifier)) emit moveRequested(event->key());
    else QAbstractButton::keyPressEvent(event);
}

void MacroTile::focusInEvent(QFocusEvent *event)
{
    QAbstractButton::focusInEvent(event);
    m_focusOutline->focusIn(event->reason());
}

void MacroTile::focusOutEvent(QFocusEvent *event)
{
    QAbstractButton::focusOutEvent(event);
    m_focusOutline->focusOut();
}

void MacroTile::dragEnterEvent(QDragEnterEvent *event)
{
    if (!event->mimeData()->hasFormat(SlotMimeType) || event->source() == this) return;

    setDropTarget(true);
    event->acceptProposedAction();
}

void MacroTile::dragLeaveEvent(QDragLeaveEvent *)
{
    setDropTarget(false);
}

void MacroTile::dropEvent(QDropEvent *event)
{
    setDropTarget(false);
    event->acceptProposedAction();
    emit keyDropped(event->mimeData()->data(SlotMimeType).toInt());
}

void MacroTile::startDrag()
{
    auto *data = new QMimeData;
    data->setData(SlotMimeType, QByteArray::number(m_slot));

    auto *drag = new QDrag(this);
    drag->setMimeData(data);
    drag->setPixmap(grab());
    drag->setHotSpot(m_pressPosition);
    // Khi kéo thả, ô không nhận được sự kiện nhả chuột
    setDown(false);
    drag->exec(Qt::MoveAction);
}

void MacroTile::setDropTarget(bool isDropTarget)
{
    m_isDropTarget = isDropTarget;
    update();
}

void MacroTile::drawKeyBackground(QPainter &painter) const
{
    const QRectF frame = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    const QRectF face = QRectF(rect()).adjusted(1, 1, -1, -1 - EdgeHeight);
    const bool isHighlighted = m_isDropTarget || isDown() || underMouse();

    painter.setPen(Theme::Line);
    painter.setBrush(Theme::SurfaceEdge);
    painter.drawRoundedRect(frame, Radius, Radius);

    painter.setPen(Qt::NoPen);
    painter.setBrush(isHighlighted ? Theme::SurfaceAlt : Theme::Surface);
    painter.drawRoundedRect(face, Radius - 1, Radius - 1);
}

void MacroTile::drawAddBackground(QPainter &painter) const
{
    const qreal inset = DashWidth / 2.0;
    const QRectF frame = QRectF(rect()).adjusted(inset, inset, -inset, -inset);
    const bool isHighlighted = m_isDropTarget || underMouse();

    painter.setPen(QPen(Theme::ControlBorder, DashWidth, Qt::DashLine));
    painter.setBrush(isHighlighted ? QBrush(Theme::SurfaceAlt) : Qt::NoBrush);
    painter.drawRoundedRect(frame, Radius - inset, Radius - inset);
}

void MacroTile::drawContent(QPainter &painter) const
{
    const QRect badge((width() - BadgeSize) / 2, BadgeTop, BadgeSize, BadgeSize);
    if (m_key) {
        painter.setPen(Qt::NoPen);
        painter.setBrush(Theme::AccentSoft);
        painter.drawRoundedRect(badge, BadgeRadius, BadgeRadius);
    }

    QRect iconRect(0, 0, IconSize, IconSize);
    iconRect.moveCenter(badge.center());
    const QString icon = m_key ? macroIconName(m_key->icon) : "macro_add";
    Theme::drawIcon(painter, icon, iconRect, m_key ? Theme::Accent : Theme::TextMuted);

    const QRect nameRect(NameMargin, NameTop, width() - 2 * NameMargin, NameHeight);
    painter.setFont(Theme::font(Theme::TextStyle::Small));
    painter.setPen(m_key ? Theme::Text : Theme::TextMuted);
    const QString name = m_key ? m_key->name : "Thêm nút";
    const QString visibleName =
        painter.fontMetrics().elidedText(name, Qt::ElideRight, nameRect.width());
    painter.drawText(nameRect, Qt::AlignCenter, visibleName);
}
