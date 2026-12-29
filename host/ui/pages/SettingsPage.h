#pragma once

#include "Page.h"

class QButtonGroup;
class QLayout;
class QStackedLayout;
class QVBoxLayout;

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

private:
    void addSections();
    QWidget *addSection(
        Section section,
        const QString &icon,
        const QString &title,
        QLayout *content
    );

    QButtonGroup *m_group;
    QVBoxLayout *m_menuLayout;
    QStackedLayout *m_sections;
};
