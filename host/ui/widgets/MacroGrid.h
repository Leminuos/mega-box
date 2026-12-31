#pragma once

#include <QList>
#include <QWidget>

#include "../../services/MacroLayout.h"

class MacroTile;

/**
 * Lưới nút macro nằm trong khung giống màn hình box, dùng để chọn và sắp xếp nút.
 */
class MacroGrid : public QWidget
{
    Q_OBJECT

public:
    explicit MacroGrid(QWidget *parent = nullptr);

    /**
     * Đổi các nút đang hiện.
     *
     * @param layout  Bộ nút cần hiện
     */
    void setMacroLayout(const MacroLayout &layout);

    /**
     * Đánh dấu ô đang chọn.
     *
     * @param slot  Vị trí ô
     */
    void setCurrentSlot(int slot);

signals:
    /**
     * Báo người dùng bấm vào một ô.
     *
     * @param slot  Vị trí ô
     */
    void slotClicked(int slot);

    /**
     * Báo người dùng muốn đổi chỗ hai ô, bằng cách kéo thả hoặc Alt và phím mũi tên.
     *
     * @param from  Ô của nút được dời
     * @param to    Ô nhận nút, có thể đang trống
     */
    void swapRequested(int from, int to);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    void moveKey(int slot, int arrowKey);

    QList<MacroTile *> m_tiles;
    int m_currentSlot = 0;
};
