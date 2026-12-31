#pragma once

#include "../../services/MacroLayout.h"
#include "Page.h"

class ApplyBar;
class MacroEditor;
class MacroGrid;

/**
 * Trang Macro: sắp xếp và sửa nút trên box. Thay đổi chỉ có hiệu lực khi bấm Áp dụng.
 */
class MacroPage : public Page
{
    Q_OBJECT

public:
    explicit MacroPage(QWidget *parent = nullptr);

    /**
     * Đổi bộ nút đang dùng, bỏ mọi thay đổi chưa áp dụng.
     *
     * @param layout  Bộ nút đang dùng
     */
    void setMacroLayout(const MacroLayout &layout);

    /**
     * Đổi trạng thái kết nối đang hiện.
     *
     * @param isConnected  true khi box đang kết nối
     */
    void setConnected(bool isConnected);

    /**
     * Hiện kết quả chạy thử.
     *
     * @param isDone  true nếu chạy được
     */
    void showTestResult(bool isDone);

    /**
     * Đổi icon của nút đang sửa.
     *
     * @param icon  Icon mới
     */
    void setKeyIcon(const MacroIcon &icon);

signals:
    /**
     * Báo người dùng muốn xem mọi icon để chọn.
     *
     * @param current  Icon đang dùng
     */
    void iconListRequested(const MacroIcon &current);

    /**
     * Báo người dùng muốn dùng bộ nút vừa sửa.
     *
     * @param layout  Bộ nút mới
     */
    void layoutApplied(const MacroLayout &layout);

    /**
     * Báo người dùng muốn chạy thử một hành động.
     *
     * @param action  Hành động cần chạy
     */
    void testRequested(const MacroAction &action);

private:
    QLayout *createGridSection();
    void selectSlot(int slot);
    void openSlot(int slot);
    void swapSlots(int from, int to);
    void changeKey(const MacroKey &key);
    void duplicateKey();
    void removeKey();
    void discardChanges();
    void updateGrid();
    void updateBar();
    int changeCount() const;

    MacroLayout m_applied;
    MacroLayout m_draft;
    int m_currentSlot = 0;
    bool m_isConnected = false;
    MacroGrid *m_grid;
    MacroEditor *m_editor;
    ApplyBar *m_applyBar;
};
