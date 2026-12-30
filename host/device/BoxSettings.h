#pragma once

/**
 * Cài đặt của box, xem SETTINGS trong docs/protocol.md.
 */
struct BoxSettings {
    int brightness = 0;              /* Độ sáng màn hình, 0 đến 100 */
    int speakerVolume = 0;           /* Âm lượng loa, 0 đến 100 */
    int dimAfterSeconds = 30;        /* Thời gian chờ giảm sáng: 15, 30, 60 hoặc 300 */
    bool isAutoDimOn = false;        /* Tự giảm sáng */
    bool isStartupSoundOn = false;   /* Phát âm thanh khởi động */
    bool isTouchSoundOn = false;     /* Phát tiếng khi chạm */
    bool isMuted = false;            /* Tắt mọi âm thanh của box */
    bool isSilent = false;           /* Không phát âm báo khi có thông báo */
    int notificationSound = 0;       /* Mã âm báo khi có thông báo */
    int focusSound = 0;              /* Mã âm báo khi hết phiên Pomodoro */
};
