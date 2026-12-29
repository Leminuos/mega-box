#pragma once

#include "Page.h"

class BoxPreview;
class MacroPanel;
class QVBoxLayout;

/**
 * Trang Tổng quan: màn box đang mở, thông tin box và hồ sơ macro.
 */
class OverviewPage : public Page
{
    Q_OBJECT

public:
    explicit OverviewPage(QWidget *parent = nullptr);

signals:
    /**
     * Báo người dùng muốn sửa nút macro.
     */
    void macroEditRequested();

    /**
     * Báo người dùng muốn cập nhật firmware của box.
     */
    void firmwareUpdateRequested();

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    QVBoxLayout *createPreviewSection();
    QVBoxLayout *createDeviceSection();
    QVBoxLayout *createMacroSection();
    void showProfile(int index);

    BoxPreview *m_preview;
    MacroPanel *m_macroPanel;
};
