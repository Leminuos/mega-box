#pragma once

#include <optional>

#include "../../device/Device.h"
#include "Page.h"

class Button;
class ComboBox;
class IconLabel;
class LogView;
class QButtonGroup;
class QLayout;
class QStackedLayout;
class QVBoxLayout;
class Slider;
class Switch;
class TextLabel;

/**
 * Trang Cài đặt: danh sách mục ở bên trái, nội dung của mục đang chọn ở bên phải.
 */
class SettingsPage : public Page
{
    Q_OBJECT

public:
    /**
     * Các mục, theo thứ tự trong danh sách.
     */
    enum class Section {
        Display,       /* Màn hình box */
        Sound,         /* Âm thanh box */
        Connection,    /* Kết nối */
        Firmware,      /* Firmware */
        App,           /* App */
        Backup,        /* Sao lưu */
        Diagnostics,   /* Chẩn đoán */
    };

    explicit SettingsPage(QWidget *parent = nullptr);

    /**
     * Mở một mục.
     *
     * @param section  Mục cần mở
     */
    void showSection(Section section);

    /**
     * Đổi trạng thái kết nối đang hiện ở mục Kết nối và Chẩn đoán.
     *
     * @param state     Trạng thái mới
     * @param portName  Cổng của box, rỗng khi không thấy box
     */
    void setConnection(Device::State state, const QString &portName);

    /**
     * Đổi cài đặt đang hiện ở mục Màn hình box và Âm thanh box.
     *
     * @param settings  Cài đặt của box, trống thì làm mờ hai mục
     * @param isSaved   true nếu box đã lưu cài đặt này
     */
    void setSettings(const std::optional<BoxSettings> &settings, bool isSaved);

    /**
     * Đổi phiên bản firmware đang hiện.
     *
     * @param version  Phiên bản, trống thì hiện dấu gạch
     */
    void setFirmwareVersion(const QString &version);

    /**
     * Khóa hai nút ở mục Firmware trong lúc box khởi động lại.
     *
     * @param isRestarting  true khi đang chờ box
     */
    void setRestarting(bool isRestarting);

    /**
     * Thêm một dòng vào log ở mục Chẩn đoán.
     *
     * @param line  Nội dung, không có ký tự xuống dòng ở cuối
     */
    void appendLog(const QString &line);

signals:
    /**
     * Báo người dùng vừa đổi cài đặt của box.
     *
     * @param settings  Toàn bộ cài đặt mới
     */
    void settingsEdited(const BoxSettings &settings);

    /**
     * Báo người dùng muốn khởi động lại box.
     */
    void rebootRequested();

    /**
     * Báo người dùng muốn đặt lại box, chưa hỏi lại.
     */
    void factoryResetRequested();

    /**
     * Báo người dùng muốn gửi Ping tới box.
     */
    void pingRequested();

private:
    void addSections();
    QLayout *createDisplayContent();
    QLayout *createSoundContent();
    QLayout *createConnectionContent();
    QLayout *createFirmwareContent();
    QLayout *createDiagnosticsContent();
    void copyLog();
    void changeBrightness(int percent);
    void changeDimming(int option);
    void changeVolume(int percent);
    void changeStartupSound(bool isOn);
    void changeTouchSound(bool isOn);
    void changeChime(int option);
    void updateSavedLabel();
    void updateFirmwareSection();
    QWidget *addSection(
        Section section,
        const QString &icon,
        const QString &title,
        QLayout *content
    );

    QButtonGroup *m_group;
    QVBoxLayout *m_menuLayout;
    QStackedLayout *m_sections;
    IconLabel *m_savedLabel;
    QWidget *m_displaySection = nullptr;
    QWidget *m_soundSection = nullptr;
    QWidget *m_firmwareSection = nullptr;
    Slider *m_brightnessSlider;
    ComboBox *m_dimBox;
    Slider *m_volumeSlider;
    TextLabel *m_mutedNote;
    Switch *m_startupSwitch;
    Switch *m_touchSwitch;
    ComboBox *m_chimeBox;
    TextLabel *m_usbNote;
    TextLabel *m_usbState;
    TextLabel *m_firmwareVersion;
    Button *m_rebootButton;
    Button *m_resetButton;
    LogView *m_logView;
    Button *m_pingButton;
    BoxSettings m_settings;
    bool m_isSaved = false;
    bool m_isConnected = false;
    bool m_isRestarting = false;
    bool m_isResetLast = false;
};
