#pragma once

#include "../../device/Device.h"
#include "Page.h"

class QButtonGroup;
class QLayout;
class QStackedLayout;
class QVBoxLayout;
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
     * Đổi trạng thái kết nối đang hiện ở mục Kết nối.
     *
     * @param state     Trạng thái mới
     * @param portName  Cổng của box, rỗng khi không thấy box
     */
    void setConnection(Device::State state, const QString &portName);

private:
    void addSections();
    QLayout *createConnectionContent();
    QWidget *addSection(
        Section section,
        const QString &icon,
        const QString &title,
        QLayout *content
    );

    QButtonGroup *m_group;
    QVBoxLayout *m_menuLayout;
    QStackedLayout *m_sections;
    TextLabel *m_usbNote;
    TextLabel *m_usbState;
};
