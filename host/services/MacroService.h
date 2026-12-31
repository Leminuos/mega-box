#pragma once

#include <QFuture>
#include <QHash>
#include <QObject>

#include "MacroAction.h"

class Device;

/**
 * Chạy hành động của phím macro khi người dùng chạm trên box, rồi báo kết quả cho box.
 */
class MacroService : public QObject
{
    Q_OBJECT

public:
    /**
     * Tạo dịch vụ và bắt đầu nhận phím.
     *
     * @param device  Box gửi phím, phải tồn tại lâu hơn dịch vụ
     */
    explicit MacroService(Device *device, QObject *parent = nullptr);

private:
    enum class Result : quint8;

    void runKey(quint16 keyId);
    QFuture<bool> runAction(const MacroAction &action);
    void sendResult(quint16 keyId, Result result);

    Device *m_device;
    QHash<quint16, MacroAction> m_actions;   /* Theo mã phím */
};
