#include "SystemStats.h"

#include <windows.h>

namespace {

// Các khai báo lấy theo nvml.h của NVIDIA, tránh phải cài CUDA để build
using NvmlDevice = void *;

struct NvmlUtilization {
    unsigned int gpu;
    unsigned int memory;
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
        if (!init || !getDevice || !m_getUtilization || !m_getTemperature) return;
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
        return usage;
    }

private:
    using GetUtilization = int (*)(NvmlDevice, NvmlUtilization *);
    using GetTemperature = int (*)(NvmlDevice, int, unsigned int *);

    template <typename Function>
    static Function load(HMODULE library, const char *name)
    {
        return reinterpret_cast<Function>(
            reinterpret_cast<void *>(GetProcAddress(library, name))
        );
    }

    GetUtilization m_getUtilization = nullptr;
    GetTemperature m_getTemperature = nullptr;
    NvmlDevice m_device = nullptr;
    bool m_hasDevice = false;
};

} // namespace

std::optional<SystemStats::GpuUsage> SystemStats::readGpuUsage()
{
    static const Nvml nvml;
    return nvml.readUsage();
}
