#include "PcStatsSettings.h"

#include <QSettings>

namespace {

const QString Group = "pcStats";
const QString CpuKey = "cpu";
const QString GpuKey = "gpu";
const QString MemoryKey = "memory";
const QString NetworkKey = "network";
const QString DisksKey = "disks";
const QString AdapterKey = "adapter";
const QString IntervalKey = "interval";

// Registry không phân biệt được danh sách rỗng với chưa lưu, nên lưu thành một chuỗi
const QString DiskSeparator = ",";

bool isValidInterval(int seconds)
{
    switch (seconds) {
    case 1:
    case 2:
    case 5:
        return true;
    default:
        return false;
    }
}

} // namespace

PcStatsSettings PcStatsSettings::load()
{
    QSettings store;
    store.beginGroup(Group);

    PcStatsSettings settings;
    settings.isCpuOn = store.value(CpuKey, true).toBool();
    settings.isGpuOn = store.value(GpuKey, true).toBool();
    settings.isMemoryOn = store.value(MemoryKey, true).toBool();
    settings.isNetworkOn = store.value(NetworkKey, true).toBool();
    settings.adapterId = store.value(AdapterKey).toString();
    if (store.contains(DisksKey)) {
        settings.disks = store.value(DisksKey).toString().split(DiskSeparator, Qt::SkipEmptyParts);
    }

    const int interval = store.value(IntervalKey).toInt();
    if (isValidInterval(interval)) settings.intervalSeconds = interval;
    return settings;
}

void PcStatsSettings::save() const
{
    QSettings store;
    store.beginGroup(Group);
    store.setValue(CpuKey, isCpuOn);
    store.setValue(GpuKey, isGpuOn);
    store.setValue(MemoryKey, isMemoryOn);
    store.setValue(NetworkKey, isNetworkOn);
    store.setValue(AdapterKey, adapterId);
    store.setValue(IntervalKey, intervalSeconds);
    if (disks) store.setValue(DisksKey, disks->join(DiskSeparator));
}

QStringList PcStatsSettings::selectDisks(const QStringList &available) const
{
    QStringList selected;
    for (const QString &disk : available) {
        if (!disks || disks->contains(disk)) selected.append(disk);
    }
    return selected.mid(0, MaxDisks);
}
