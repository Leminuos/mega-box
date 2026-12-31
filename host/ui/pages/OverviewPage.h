#pragma once

#include "../../device/Device.h"
#include "../../services/MacroProfiles.h"
#include "Page.h"

class BoxPreview;
class Button;
class ComboBox;
class ConnectionGuide;
class MacroPanel;
class QStackedLayout;
class QVBoxLayout;
class Slider;
class TextLabel;

/**
 * Trang Tổng quan: màn box đang mở, thông tin box và các nút macro. Chưa kết nối được thì hiện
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

    /**
     * Đổi thông tin box đang hiện.
     *
     * @param info  Thông tin box gửi, trống thì hiện dấu gạch
     */
    void setInfo(const Device::Info &info);

    /**
     * Đổi thời gian box đã chạy.
     *
     * @param seconds  Số giây, -1 khi chưa biết
     */
    void setUptime(qint64 seconds);

    /**
     * Đổi độ sáng và âm lượng đang hiện.
     *
     * @param settings  Cài đặt của box
     */
    void setSettings(const BoxSettings &settings);

    /**
     * Đổi màn đang hiện trong ô chọn màn.
     *
     * @param screen  Màn đang mở trên box
     */
    void setScreen(BoxScreen screen);

    /**
     * Đổi hình xem trước.
     *
     * @param image  Hình màn hình của box
     */
    void setScreenImage(const QImage &image);

    /**
     * Đổi nút tạm dừng theo việc gửi số liệu PC.
     *
     * @param isPaused  true khi đang tạm dừng
     */
    void setPaused(bool isPaused);

    /**
     * Đổi hồ sơ macro và các nút đang hiện.
     *
     * @param profiles  Các hồ sơ
     * @param activeId  Hồ sơ box đang dùng
     * @param isPinned  true khi người dùng giữ hồ sơ này, false khi tự đổi theo app
     */
    void setMacroProfiles(const MacroProfiles &profiles, int activeId, bool isPinned);

signals:
    /**
     * Báo người dùng muốn tạm dừng hoặc tiếp tục gửi số liệu PC sang box.
     *
     * @param isPaused  true để tạm dừng
     */
    void pauseRequested(bool isPaused);

    /**
     * Báo người dùng vừa đổi cài đặt của box.
     *
     * @param settings  Toàn bộ cài đặt mới
     */
    void settingsEdited(const BoxSettings &settings);

    /**
     * Báo người dùng muốn giữ một hồ sơ macro.
     *
     * @param id  Mã hồ sơ
     */
    void macroProfilePicked(int id);

    /**
     * Báo người dùng muốn hồ sơ macro tự đổi theo app đang mở.
     */
    void automaticProfilePicked();

    /**
     * Báo người dùng muốn sửa nút macro.
     */
    void macroEditRequested();

    /**
     * Báo người dùng muốn mở một màn trên box.
     *
     * @param screen  Màn cần mở
     */
    void screenRequested(BoxScreen screen);

    /**
     * Báo trang bắt đầu hoặc ngừng hiện trên màn hình PC.
     *
     * @param isVisible  true khi người dùng thấy được trang
     */
    void visibilityChanged(bool isVisible);

    /**
     * Báo người dùng muốn thử kết nối ngay.
     */
    void retryRequested();

    /**
     * Báo người dùng muốn mở mục Chẩn đoán.
     */
    void diagnosticsRequested();

protected:
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;

private:
    QWidget *createDashboard();
    QVBoxLayout *createPreviewSection();
    QVBoxLayout *createDeviceSection();
    QVBoxLayout *createMacroSection();
    void changeBrightness(int percent);
    void changeVolume(int percent);
    void pickMacroProfile(int index);

    QStackedLayout *m_views;
    ConnectionGuide *m_guide;
    QWidget *m_dashboard;
    Button *m_pauseButton;
    BoxPreview *m_preview;
    ComboBox *m_screenBox;
    TextLabel *m_connectionValue;
    TextLabel *m_firmwareValue;
    TextLabel *m_uptimeValue;
    Slider *m_brightnessSlider;
    Slider *m_volumeSlider;
    BoxSettings m_settings;
    bool m_isPaused = false;
    QList<int> m_profileIds;   /* Theo thứ tự trong ô chọn, sau mục Tự động */
    ComboBox *m_profileBox;
    MacroPanel *m_macroPanel;
};
