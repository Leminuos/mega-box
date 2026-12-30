#pragma once

#include <QtTypes>

/**
 * Các màn của box. Giá trị là mã màn trong docs/protocol.md.
 */
enum class BoxScreen : quint8 {
    Home,                 /* Trang chính */
    Monitor,              /* Theo dõi PC */
    Macro,                /* Macro */
    Media,                /* Media */
    Focus,                /* Tập trung */
    AllModes,             /* Tất cả chế độ */
    Settings,             /* Cài đặt */
    Notifications,        /* Thông báo */
    Audio,                /* Âm thanh */
    Power,                /* Nguồn */
    SettingsDisplay,      /* Cài đặt: Hiển thị */
    SettingsSound,        /* Cài đặt: Âm thanh */
    SettingsDock,         /* Cài đặt: Dock */
    SettingsConnection,   /* Cài đặt: Kết nối */
    SettingsDevice,       /* Cài đặt: Thiết bị */
};
