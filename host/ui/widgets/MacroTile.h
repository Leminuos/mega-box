#pragma once

#include <QAbstractButton>

#include <optional>

#include "../../services/MacroLayout.h"

class FocusOutline;

/**
 * Một ô trong lưới nút, vẽ giống nút thật trên box. Kéo sang ô khác để đổi chỗ.
 */
class MacroTile : public QAbstractButton
{
    Q_OBJECT

public:
    /**
     * Tạo ô trống.
     *
     * @param slot  Vị trí ô trên lưới
     */
    explicit MacroTile(int slot, QWidget *parent = nullptr);

    /**
     * Đổi nút trong ô.
     *
     * @param key  Nút cần hiện, trống thì hiện ô thêm nút
     */
    void setKey(const std::optional<MacroKey> &key);

signals:
    /**
     * Báo một nút vừa được kéo rồi thả vào ô này.
     *
     * @param fromSlot  Ô ban đầu của nút
     */
    void keyDropped(int fromSlot);

    /**
     * Báo người dùng muốn dời nút bằng bàn phím.
     *
     * @param arrowKey  Phím mũi tên vừa bấm cùng Alt
     */
    void moveRequested(int arrowKey);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void focusInEvent(QFocusEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dragLeaveEvent(QDragLeaveEvent *event) override;
    void dropEvent(QDropEvent *event) override;

private:
    void startDrag();
    void setDropTarget(bool isDropTarget);
    void drawKeyBackground(QPainter &painter) const;
    void drawAddBackground(QPainter &painter) const;
    void drawContent(QPainter &painter) const;

    int m_slot;
    std::optional<MacroKey> m_key;
    QPoint m_pressPosition;
    bool m_isDropTarget = false;
    FocusOutline *m_focusOutline;
};
