#pragma once

#include "../../device/Device.h"
#include "Page.h"

class BoxPreview;
class Button;
class ConnectionGuide;
class MacroPanel;
class QStackedLayout;
class QVBoxLayout;

/**
 * Trang Tổng quan: màn box đang mở, thông tin box và hồ sơ macro. Chưa kết nối được thì hiện
 * hướng dẫn.
 */
class OverviewPage : public Page
{
    Q_OBJECT

public:
    explicit OverviewPage(QWidget *parent = nullptr);

    /**
     * Đổi nội dung trang theo trạng thái kết nối.
     *
     * @param state     Trạng thái mới
     * @param portName  Cổng của box, rỗng khi không thấy box
     */
    void setConnection(Device::State state, const QString &portName);

signals:
    /**
     * Báo người dùng muốn sửa nút macro.
     */
    void macroEditRequested();

    /**
     * Báo người dùng muốn cập nhật firmware của box.
     */
    void firmwareUpdateRequested();

    /**
     * Báo người dùng muốn thử kết nối ngay.
     */
    void retryRequested();

    /**
     * Báo người dùng muốn mở mục Chẩn đoán.
     */
    void diagnosticsRequested();

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    QWidget *createDashboard();
    QVBoxLayout *createPreviewSection();
    QVBoxLayout *createDeviceSection();
    QVBoxLayout *createMacroSection();
    void showProfile(int index);

    QStackedLayout *m_views;
    ConnectionGuide *m_guide;
    QWidget *m_dashboard;
    Button *m_pauseButton;
    BoxPreview *m_preview;
    MacroPanel *m_macroPanel;
};
