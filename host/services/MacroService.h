#pragma once

#include <QFuture>
#include <QObject>
#include <QTimer>

#include "MacroProfiles.h"

class Device;
class TransferService;

/**
 * Giữ các hồ sơ macro: chọn hồ sơ theo app đang mở rồi gửi sang box, chạy hành động khi người dùng
 * chạm nút rồi báo kết quả cho box.
 */
class MacroService : public QObject
{
    Q_OBJECT

public:
    static constexpr int NoPin = 0;   /* Không giữ hồ sơ nào, tự đổi theo app đang mở */

    /**
     * Tạo dịch vụ, đọc các hồ sơ đã lưu và bắt đầu nhận nút từ box.
     *
     * @param device     Box gửi nút, phải tồn tại lâu hơn dịch vụ
     * @param transfers  Nơi gửi icon sang box, phải tồn tại lâu hơn dịch vụ
     */
    MacroService(Device *device, TransferService *transfers, QObject *parent = nullptr);

    /**
     * Lấy các hồ sơ.
     *
     * @return Các hồ sơ áp dụng gần nhất
     */
    const MacroProfiles &profiles() const;

    /**
     * Đổi các hồ sơ, lưu trên PC và gửi sang box. Box chưa kết nối thì gửi khi có kết nối.
     *
     * @param profiles  Các hồ sơ mới
     */
    void setProfiles(const MacroProfiles &profiles);

    /**
     * Lấy hồ sơ box đang dùng.
     *
     * @return Mã hồ sơ
     */
    int activeProfileId() const;

    /**
     * Lấy hồ sơ người dùng muốn giữ.
     *
     * @return Mã hồ sơ, NoPin khi đang tự đổi theo app
     */
    int pinnedProfileId() const;

    /**
     * Giữ một hồ sơ, không đổi theo app nữa.
     *
     * @param id  Mã hồ sơ, NoPin để quay lại tự đổi theo app
     */
    void setPinnedProfile(int id);

    /**
     * Chạy thử một hành động. Chạy xong thì phát actionTested().
     *
     * @param action  Hành động cần thử
     */
    void testAction(const MacroAction &action);

signals:
    /**
     * Báo nội dung các hồ sơ vừa đổi.
     */
    void profilesChanged();

    /**
     * Báo hồ sơ đang dùng hoặc hồ sơ được giữ vừa đổi.
     */
    void activeProfileChanged();

    /**
     * Báo hành động chạy thử đã xong.
     *
     * @param isDone  true nếu chạy được
     */
    void actionTested(bool isDone);

private:
    enum class Result : quint8;

    void updateConnection();
    void checkForegroundApp();
    bool updateActiveProfile();
    void sendProfiles();
    void sendProfile(int id);
    void sendIcon(quint8 kind, quint32 iconId);
    void runKey(quint16 keyId);
    QFuture<bool> runAction(const MacroAction &action);
    void sendResult(quint16 keyId, Result result);

    Device *m_device;
    TransferService *m_transfers;
    MacroProfiles m_profiles;
    int m_pinnedId;
    int m_activeId = MacroProfiles::DefaultId;
    QString m_seenApp;      /* App thấy ở lần xem gần nhất, có thể chỉ lướt qua */
    QString m_currentApp;   /* App dùng để chọn hồ sơ */
    QTimer m_appTimer;
    quint16 m_layoutId = 0;
};
