#pragma once

#include <QByteArray>
#include <QList>

#include <optional>

/**
 * Đo độ trễ và tỉ lệ mất gói tới internet bằng cách ping 1.1.1.1. Không làm đứng luồng đang gọi.
 */
class PingMonitor
{
public:
    PingMonitor();
    ~PingMonitor();

    PingMonitor(const PingMonitor &) = delete;
    PingMonitor &operator=(const PingMonitor &) = delete;

    /**
     * Lấy kết quả lần ping trước rồi gửi lần mới. Gọi đều đặn, cách nhau ít nhất 1 giây.
     */
    void update();

    /**
     * Bỏ mọi kết quả đã có, dùng khi ngừng đo.
     */
    void reset();

    /**
     * Lấy độ trễ của lần ping gần nhất.
     *
     * @return Độ trễ, ms. Trống khi chưa đo hoặc gói bị mất
     */
    std::optional<int> latency() const;

    /**
     * Lấy tỉ lệ mất gói của 60 lần ping gần nhất.
     *
     * @return Tỉ lệ, 0 đến 100. Trống khi chưa đo
     */
    std::optional<int> loss() const;

private:
    void send();
    void addResult(std::optional<int> latency);
    std::optional<int> readReply();

    void *m_icmp = nullptr;
    void *m_replied = nullptr;                 /* Event báo đã có trả lời hoặc hết giờ chờ */
    QByteArray m_reply;                        /* Windows ghi vào đây khi đang chờ trả lời */
    QList<std::optional<int>> m_results;       /* Cũ nhất đứng đầu, trống là mất gói */
    bool m_isWaiting = false;
    bool m_isStale = false;                    /* Lần ping đang chờ được gửi trước khi reset() */
};
