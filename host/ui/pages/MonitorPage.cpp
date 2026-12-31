#include "MonitorPage.h"

#include <QHBoxLayout>
#include <QLocale>
#include <QVBoxLayout>

#include <algorithm>
#include <array>

#include "../Theme.h"
#include "../widgets/CheckBox.h"
#include "../widgets/ComboBox.h"
#include "../widgets/Divider.h"
#include "../widgets/IconBadge.h"
#include "../widgets/SegmentedControl.h"
#include "../widgets/Switch.h"
#include "../widgets/TextLabel.h"

namespace {

constexpr int ContentWidth = 680;
constexpr int TitleGap = 4;
constexpr int RowHeight = 60;
constexpr int RowGap = 14;
constexpr int SectionGap = 28;
constexpr int DiskGap = 18;
constexpr int AdapterBoxWidth = 240;
constexpr int MbpsPerGbps = 1000;
constexpr double BytesPerKb = 1024.0;
constexpr double BytesPerMb = 1024.0 * BytesPerKb;
constexpr double BytesPerGb = 1024.0 * BytesPerMb;
constexpr double MaxKbValue = 1000.0;

const QString UnknownValue = "–";

// Chu kỳ ứng với từng lựa chọn, giây
constexpr std::array Intervals{1, 2, 5};
const QStringList IntervalOptions{"1 giây", "2 giây", "5 giây"};

QHBoxLayout *createMetricRow(
    const QString &icon,
    const QColor &color,
    const QString &name,
    TextLabel *value,
    Switch *switchButton
)
{
    auto *row = new QHBoxLayout;
    row->setSpacing(RowGap);
    row->addStrut(RowHeight);
    row->addWidget(new IconBadge(icon, color));
    row->addWidget(new TextLabel(name, Theme::TextStyle::BodyBold));
    row->addStretch();
    row->addWidget(value);
    row->addWidget(switchButton);
    return row;
}

QHBoxLayout *createOptionRow(const QString &name)
{
    auto *row = new QHBoxLayout;
    row->setSpacing(RowGap);
    row->addStrut(RowHeight);
    row->addWidget(new TextLabel(name, Theme::TextStyle::BodyBold));
    row->addStretch();
    return row;
}

QString adapterText(const SystemStats::NetworkAdapter &adapter)
{
    if (adapter.linkMbps == 0) return adapter.name;
    if (adapter.linkMbps < MbpsPerGbps) {
        return QString("%1, %2 Mbps").arg(adapter.name).arg(adapter.linkMbps);
    }

    QLocale locale(QLocale::Vietnamese);
    const double gbps = qRound(10.0 * adapter.linkMbps / MbpsPerGbps) / 10.0;
    return QString("%1, %2 Gbps").arg(adapter.name, locale.toString(gbps));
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
      m_networkValue(new TextLabel(UnknownValue, Theme::TextStyle::BodyBold)),
      m_cpuSwitch(new Switch("Hiện CPU trên box")),
      m_gpuSwitch(new Switch("Hiện GPU trên box")),
      m_memorySwitch(new Switch("Hiện bộ nhớ trên box")),
      m_networkSwitch(new Switch("Hiện mạng trên box")),
      m_diskLayout(new QHBoxLayout),
      m_adapterBox(new ComboBox("Card mạng", {})),
      m_intervalControl(new SegmentedControl("Tần suất cập nhật", IntervalOptions))
{
    auto *content = new QWidget;
    content->setFixedWidth(ContentWidth);
    contentLayout()->addWidget(content);
    contentLayout()->addStretch();

    auto *layout = new QVBoxLayout(content);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    addMetrics(layout);
    layout->addSpacing(SectionGap);
    addDataOptions(layout);
    setSettings({});
}

void MonitorPage::setStats(const PcStats &stats)
{
    m_cpuValue->setText(cpuText(stats.cpuLoad));
    m_gpuValue->setText(gpuText(stats.gpu));
    m_memoryValue->setText(memoryText(stats.memory));
    m_networkValue->setText(networkText(stats.network));
}

void MonitorPage::setSettings(const PcStatsSettings &settings)
{
    m_settings = settings;
    m_cpuSwitch->setChecked(settings.isCpuOn);
    m_gpuSwitch->setChecked(settings.isGpuOn);
    m_memorySwitch->setChecked(settings.isMemoryOn);
    m_networkSwitch->setChecked(settings.isNetworkOn);

    const auto interval = std::find(Intervals.begin(), Intervals.end(), settings.intervalSeconds);
    m_intervalControl->setCurrentIndex(int(interval - Intervals.begin()));
}

void MonitorPage::setDevices(
    const QStringList &disks,
    const QList<SystemStats::NetworkAdapter> &adapters
)
{
    m_disks = disks;
    m_adapters = adapters;
    showDisks();
    showAdapters();
}

void MonitorPage::showEvent(QShowEvent *event)
{
    Page::showEvent(event);
    emit opened();
}

void MonitorPage::addMetrics(QVBoxLayout *layout)
{
    for (Switch *button : {m_cpuSwitch, m_gpuSwitch, m_memorySwitch, m_networkSwitch})
        connect(button, &Switch::clicked, this, &MonitorPage::changeMetrics);

    layout->addWidget(new TextLabel("Thông số", Theme::TextStyle::SectionTitle));
    layout->addSpacing(TitleGap);
    layout->addLayout(
        createMetricRow("monitor_cpu", Theme::Cpu, "CPU", m_cpuValue, m_cpuSwitch)
    );
    layout->addWidget(new Divider(Qt::Horizontal));
    layout->addLayout(
        createMetricRow("monitor_gpu", Theme::Gpu, "GPU", m_gpuValue, m_gpuSwitch)
    );
    layout->addWidget(new Divider(Qt::Horizontal));
    layout->addLayout(
        createMetricRow("monitor_memory", Theme::Memory, "Bộ nhớ", m_memoryValue, m_memorySwitch)
    );
    layout->addWidget(new Divider(Qt::Horizontal));
    layout->addLayout(
        createMetricRow("monitor_network", Theme::Network, "Mạng", m_networkValue, m_networkSwitch)
    );
}

void MonitorPage::addDataOptions(QVBoxLayout *layout)
{
    m_diskLayout->setSpacing(DiskGap);
    QHBoxLayout *diskRow = createOptionRow("Ổ đĩa");
    diskRow->addLayout(m_diskLayout);

    m_adapterBox->setFixedWidth(AdapterBoxWidth);
    connect(m_adapterBox, &ComboBox::activated, this, &MonitorPage::changeAdapter);
    QHBoxLayout *adapterRow = createOptionRow(m_adapterBox->accessibleName());
    adapterRow->addWidget(m_adapterBox);

    connect(
        m_intervalControl,
        &SegmentedControl::currentIndexChanged,
        this,
        &MonitorPage::changeInterval
    );
    QHBoxLayout *intervalRow = createOptionRow(m_intervalControl->accessibleName());
    intervalRow->addWidget(m_intervalControl);

    layout->addWidget(new TextLabel("Dữ liệu", Theme::TextStyle::SectionTitle));
    layout->addSpacing(TitleGap);
    layout->addLayout(diskRow);
    layout->addWidget(new Divider(Qt::Horizontal));
    layout->addLayout(adapterRow);
    layout->addWidget(new Divider(Qt::Horizontal));
    layout->addLayout(intervalRow);
}

void MonitorPage::changeMetrics()
{
    m_settings.isCpuOn = m_cpuSwitch->isChecked();
    m_settings.isGpuOn = m_gpuSwitch->isChecked();
    m_settings.isMemoryOn = m_memorySwitch->isChecked();
    m_settings.isNetworkOn = m_networkSwitch->isChecked();
    emit settingsEdited(m_settings);
}

void MonitorPage::changeDisks()
{
    QStringList selected;
    for (qsizetype i = 0; i < m_diskBoxes.size(); ++i) {
        if (m_diskBoxes[i]->isChecked()) selected.append(m_disks[i]);
    }
    m_settings.disks = selected;
    updateDiskLimit();
    emit settingsEdited(m_settings);
}

void MonitorPage::changeAdapter(int index)
{
    // Mục đầu là tự động, các card đứng sau
    m_settings.adapterId = index == 0 ? QString() : m_adapters[index - 1].id;
    emit settingsEdited(m_settings);
}

void MonitorPage::changeInterval(int index)
{
    if (m_settings.intervalSeconds == Intervals[index]) return;

    m_settings.intervalSeconds = Intervals[index];
    emit settingsEdited(m_settings);
}

void MonitorPage::showDisks()
{
    qDeleteAll(m_diskBoxes);
    m_diskBoxes.clear();

    const QStringList selected = m_settings.selectDisks(m_disks);
    for (const QString &disk : std::as_const(m_disks)) {
        auto *box = new CheckBox(disk + ":");
        box->setChecked(selected.contains(disk));
        connect(box, &CheckBox::clicked, this, &MonitorPage::changeDisks);
        m_diskLayout->addWidget(box);
        m_diskBoxes.append(box);
    }
    updateDiskLimit();
}

void MonitorPage::updateDiskLimit()
{
    const auto checkedCount = std::count_if(
        m_diskBoxes.cbegin(),
        m_diskBoxes.cend(),
        [](const CheckBox *box) { return box->isChecked(); }
    );
    for (CheckBox *box : std::as_const(m_diskBoxes))
        box->setEnabled(box->isChecked() || checkedCount < PcStatsSettings::MaxDisks);
}

void MonitorPage::showAdapters()
{
    QStringList names{"Tự động"};
    int current = 0;
    for (const SystemStats::NetworkAdapter &adapter : std::as_const(m_adapters)) {
        if (adapter.id == m_settings.adapterId) current = int(names.size());
        names.append(adapterText(adapter));
    }
    m_adapterBox->setItems(names);
    m_adapterBox->setCurrentIndex(current);
}
