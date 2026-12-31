#include "SystemStats.h"

#include <windows.h>

#include <QRegularExpression>

namespace {

// Các khai báo lấy theo nvml.h của NVIDIA, tránh phải cài CUDA để build
using NvmlDevice = void *;

struct NvmlUtilization {
    unsigned int gpu;
    unsigned int memory;
};

struct NvmlMemory {
    unsigned long long total;
    unsigned long long free;
    unsigned long long used;
};

constexpr int NvmlSuccess = 0;
constexpr int NvmlTemperatureGpu = 0;

class Nvml
{
public:
    Nvml()
    {
        const HMODULE library = LoadLibraryExW(L"nvml.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
        if (!library) return;

        const auto init = load<int (*)()>(library, "nvmlInit_v2");
        const auto getDevice = load<int (*)(unsigned int, NvmlDevice *)>(
            library,
            "nvmlDeviceGetHandleByIndex_v2"
        );
        m_getUtilization = load<GetUtilization>(library, "nvmlDeviceGetUtilizationRates");
        m_getTemperature = load<GetTemperature>(library, "nvmlDeviceGetTemperature");
        m_getPower = load<GetPower>(library, "nvmlDeviceGetPowerUsage");
        m_getMemory = load<GetMemory>(library, "nvmlDeviceGetMemoryInfo");
        m_getName = load<GetName>(library, "nvmlDeviceGetName");
        const bool canOpen = init && getDevice;
        const bool canReadLoad = m_getUtilization && m_getTemperature && m_getPower;
        const bool canReadInfo = m_getMemory && m_getName;
        if (!canOpen || !canReadLoad || !canReadInfo) return;
        if (init() != NvmlSuccess) return;

        m_hasDevice = getDevice(0, &m_device) == NvmlSuccess;
    }

    std::optional<SystemStats::GpuUsage> readUsage() const
    {
        if (!m_hasDevice) return std::nullopt;

        NvmlUtilization utilization{};
        if (m_getUtilization(m_device, &utilization) != NvmlSuccess) return std::nullopt;

        SystemStats::GpuUsage usage;
        usage.load = int(utilization.gpu);
        unsigned int temperature = 0;
        if (m_getTemperature(m_device, NvmlTemperatureGpu, &temperature) == NvmlSuccess)
            usage.temperature = int(temperature);
        unsigned int milliwatts = 0;
        if (m_getPower(m_device, &milliwatts) == NvmlSuccess)
            usage.powerWatts = qRound(milliwatts / 1000.0);
        usage.usedVramBytes = readMemory().used;
        return usage;
    }

    SystemStats::GpuInfo readInfo() const
    {
        SystemStats::GpuInfo info;
        if (!m_hasDevice) return info;

        char name[96] = {};
        if (m_getName(m_device, name, sizeof(name)) == NvmlSuccess)
            info.name = shortenName(QString::fromUtf8(name));
        info.vramBytes = readMemory().total;
        return info;
    }

private:
    using GetUtilization = int (*)(NvmlDevice, NvmlUtilization *);
    using GetTemperature = int (*)(NvmlDevice, int, unsigned int *);
    using GetPower = int (*)(NvmlDevice, unsigned int *);
    using GetMemory = int (*)(NvmlDevice, NvmlMemory *);
    using GetName = int (*)(NvmlDevice, char *, unsigned int);

    template <typename Function>
    static Function load(HMODULE library, const char *name)
    {
        return reinterpret_cast<Function>(
            reinterpret_cast<void *>(GetProcAddress(library, name))
        );
    }

    // Ví dụ "NVIDIA GeForce RTX 4060 Laptop GPU" còn "RTX 4060 Laptop"
    static QString shortenName(QString name)
    {
        static const QRegularExpression noise(R"(\b(NVIDIA|GeForce|GPU)\b)");
        return name.remove(noise).simplified();
    }

    NvmlMemory readMemory() const
    {
        NvmlMemory memory{};
        if (m_getMemory(m_device, &memory) != NvmlSuccess) return {};
        return memory;
    }

    GetUtilization m_getUtilization = nullptr;
    GetTemperature m_getTemperature = nullptr;
    GetPower m_getPower = nullptr;
    GetMemory m_getMemory = nullptr;
    GetName m_getName = nullptr;
    NvmlDevice m_device = nullptr;
    bool m_hasDevice = false;
};

} // namespace

static const Nvml &nvml()
{
    static const Nvml instance;
    return instance;
}

SystemStats::GpuInfo SystemStats::readGpuInfo()
{
    return nvml().readInfo();
}

std::optional<SystemStats::GpuUsage> SystemStats::readGpuUsage()
{
    return nvml().readUsage();
}
