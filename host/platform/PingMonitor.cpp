#include "PingMonitor.h"

#include <winsock2.h>
#include <iphlpapi.h>
#include <icmpapi.h>

#include <algorithm>

namespace {

constexpr IPAddr Target = 0x01010101;   // 1.1.1.1
constexpr DWORD TimeoutMs = 900;        // Ngắn hơn chu kỳ gọi update() để không dồn hai lần ping
constexpr int MaxResults = 60;
constexpr int IcmpErrorSize = 8;        // Windows cần thêm cho thông báo lỗi ICMP
constexpr int IoStatusSize = 16;        // Windows cần thêm khi chạy không đồng bộ

} // namespace

PingMonitor::PingMonitor()
    : m_reply(sizeof(ICMP_ECHO_REPLY) + IcmpErrorSize + IoStatusSize, 0)
{
    const HANDLE icmp = IcmpCreateFile();
    if (icmp != INVALID_HANDLE_VALUE) m_icmp = icmp;
    m_replied = CreateEventW(nullptr, TRUE, FALSE, nullptr);
}

PingMonitor::~PingMonitor()
{
    // Windows còn ghi vào m_reply cho tới khi event được báo
    if (m_isWaiting) WaitForSingleObject(m_replied, INFINITE);
    if (m_icmp) IcmpCloseHandle(m_icmp);
    if (m_replied) CloseHandle(m_replied);
}

void PingMonitor::update()
{
    if (!m_icmp || !m_replied) return;

    if (m_isWaiting) {
        if (WaitForSingleObject(m_replied, 0) != WAIT_OBJECT_0) return;

        m_isWaiting = false;
        const std::optional<int> latency = readReply();
        if (!m_isStale) addResult(latency);
    }
    send();
}

void PingMonitor::reset()
{
    m_results.clear();
    m_isStale = m_isWaiting;
}

std::optional<int> PingMonitor::latency() const
{
    return m_results.isEmpty() ? std::nullopt : m_results.last();
}

std::optional<int> PingMonitor::loss() const
{
    if (m_results.isEmpty()) return std::nullopt;

    const auto lost = std::count(m_results.cbegin(), m_results.cend(), std::nullopt);
    return qRound(100.0 * double(lost) / double(m_results.size()));
}

void PingMonitor::send()
{
    m_isStale = false;
    ResetEvent(m_replied);
    const DWORD count = IcmpSendEcho2(
        m_icmp,
        m_replied,
        nullptr,
        nullptr,
        Target,
        nullptr,
        0,
        nullptr,
        m_reply.data(),
        DWORD(m_reply.size()),
        TimeoutMs
    );
    m_isWaiting = count == 0 && GetLastError() == ERROR_IO_PENDING;
    if (!m_isWaiting) addResult(std::nullopt);
}

void PingMonitor::addResult(std::optional<int> latency)
{
    m_results.append(latency);
    if (m_results.size() > MaxResults) m_results.removeFirst();
}

std::optional<int> PingMonitor::readReply()
{
    if (IcmpParseReplies(m_reply.data(), DWORD(m_reply.size())) == 0) return std::nullopt;

    const auto reply = reinterpret_cast<const ICMP_ECHO_REPLY *>(m_reply.constData());
    if (reply->Status != IP_SUCCESS) return std::nullopt;
    return int(reply->RoundTripTime);
}
