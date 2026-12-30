#include "MonitorPage.h"

#include <QHBoxLayout>
#include <QLocale>
#include <QVBoxLayout>

#include "../Theme.h"
#include "../widgets/Divider.h"
#include "../widgets/IconBadge.h"
#include "../widgets/TextLabel.h"

namespace {

constexpr int ContentWidth = 680;
constexpr int TitleGap = 4;
constexpr int RowHeight = 60;
constexpr int RowGap = 14;
constexpr double BytesPerKb = 1024.0;
constexpr double BytesPerMb = 1024.0 * BytesPerKb;
constexpr double BytesPerGb = 1024.0 * BytesPerMb;
constexpr double MaxKbValue = 1000.0;

const QString UnknownValue = "–";

QHBoxLayout *createRow(
    const QString &icon,
    const QColor &color,
    const QString &name,
    TextLabel *value
)
{
    auto *row = new QHBoxLayout;
    row->setSpacing(RowGap);
    row->addStrut(RowHeight);
    row->addWidget(new IconBadge(icon, color));
    row->addWidget(new TextLabel(name, Theme::TextStyle::BodyBold));
    row->addStretch();
    row->addWidget(value);
    return row;
}

QString cpuText(std::optional<int> load)
{
    if (!load) return UnknownValue;
    return QString("%1%").arg(*load);
}

QString gpuText(const std::optional<SystemStats::GpuUsage> &gpu)
{
    if (!gpu) return UnknownValue;
    if (!gpu->temperature) return QString("%1%").arg(gpu->load);
    return QString("%1% · %2°C").arg(gpu->load).arg(*gpu->temperature);
}

QString memoryText(const std::optional<SystemStats::MemoryUsage> &memory)
{
    if (!memory) return UnknownValue;

    const QLocale locale(QLocale::Vietnamese);
    const QString used = locale.toString(memory->usedBytes / BytesPerGb, 'f', 1);
    const QString total = locale.toString(memory->totalBytes / BytesPerGb, 'f', 1);
    return QString("%1 / %2 GB").arg(used, total);
}

QString speedText(quint64 bytesPerSecond)
{
    const double kb = bytesPerSecond / BytesPerKb;
    if (kb < MaxKbValue) return QString("%1 KB/s").arg(int(kb));

    const QLocale locale(QLocale::Vietnamese);
    return QString("%1 MB/s").arg(locale.toString(bytesPerSecond / BytesPerMb, 'f', 1));
}

QString networkText(const std::optional<NetworkSpeed> &network)
{
    if (!network) return UnknownValue;
    return QString("↓ %1   ↑ %2").arg(speedText(network->down), speedText(network->up));
}

} // namespace

MonitorPage::MonitorPage(QWidget *parent)
    : Page("Theo dõi PC", parent),
      m_cpuValue(new TextLabel(UnknownValue, Theme::TextStyle::BodyBold)),
      m_gpuValue(new TextLabel(UnknownValue, Theme::TextStyle::BodyBold)),
      m_memoryValue(new TextLabel(UnknownValue, Theme::TextStyle::BodyBold)),
      m_networkValue(new TextLabel(UnknownValue, Theme::TextStyle::BodyBold))
{
    auto *content = new QWidget;
    content->setFixedWidth(ContentWidth);
    contentLayout()->addWidget(content);
    contentLayout()->addStretch();

    auto *layout = new QVBoxLayout(content);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(new TextLabel("Thông số", Theme::TextStyle::SectionTitle));
    layout->addSpacing(TitleGap);
    layout->addLayout(createRow("monitor_cpu", Theme::Cpu, "CPU", m_cpuValue));
    layout->addWidget(new Divider(Qt::Horizontal));
    layout->addLayout(createRow("monitor_gpu", Theme::Gpu, "GPU", m_gpuValue));
    layout->addWidget(new Divider(Qt::Horizontal));
    layout->addLayout(createRow("monitor_memory", Theme::Memory, "Bộ nhớ", m_memoryValue));
    layout->addWidget(new Divider(Qt::Horizontal));
    layout->addLayout(createRow("monitor_network", Theme::Network, "Mạng", m_networkValue));
}

void MonitorPage::setStats(const PcStats &stats)
{
    m_cpuValue->setText(cpuText(stats.cpuLoad));
    m_gpuValue->setText(gpuText(stats.gpu));
    m_memoryValue->setText(memoryText(stats.memory));
    m_networkValue->setText(networkText(stats.network));
}
