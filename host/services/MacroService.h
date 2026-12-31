#pragma once

#include <QFuture>
#include <QObject>

#include "MacroLayout.h"

class Device;
class TransferService;

/**
 * Giữ bộ nút macro: gửi sang box, chạy hành động khi người dùng chạm nút rồi báo kết quả cho box.
 */
class MacroService : public QObject
{
    Q_OBJECT

public:
    /**
     * Tạo dịch vụ, đọc bộ nút đã lưu và bắt đầu nhận nút từ box.
     *
     * @param device     Box gửi nút, phải tồn tại lâu hơn dịch vụ
     * @param transfers  Nơi gửi icon sang box, phải tồn tại lâu hơn dịch vụ
     */
    MacroService(Device *device, TransferService *transfers, QObject *parent = nullptr);

    /**
     * Lấy bộ nút đang dùng.
     *
     * @return Bộ nút áp dụng gần nhất
     */
    const MacroLayout &layout() const;

    /**
     * Đổi bộ nút, lưu trên PC và gửi sang box. Box chưa kết nối thì gửi khi có kết nối.
     *
     * @param layout  Bộ nút mới
     */
    void setLayout(const MacroLayout &layout);

    /**
     * Chạy thử một hành động. Chạy xong thì phát actionTested().
     *
     * @param action  Hành động cần thử
     */
    void testAction(const MacroAction &action);

signals:
    /**
     * Báo bộ nút đang dùng vừa đổi.
     */
    void layoutChanged();

    /**
     * Báo hành động chạy thử đã xong.
     *
     * @param isDone  true nếu chạy được
     */
    void actionTested(bool isDone);

private:
    enum class Result : quint8;

    void updateConnection();
    void sendLayout();
    void sendIcon(quint8 kind, quint32 iconId);
    void runKey(quint16 keyId);
    QFuture<bool> runAction(const MacroAction &action);
    void sendResult(quint16 keyId, Result result);

    Device *m_device;
    TransferService *m_transfers;
    MacroLayout m_layout;
    quint16 m_layoutId = 0;
};
