#include "SystemVolume.h"

#include <windows.h>
#include <endpointvolume.h>
#include <mmdeviceapi.h>
#include <wrl/client.h>

#include <QtGlobal>

using Microsoft::WRL::ComPtr;

namespace {

// Tạo một lần rồi giữ tới khi app thoát, vì tạo lại mỗi lần đọc mất vài ms
IMMDeviceEnumerator *audioDevices()
{
    static IMMDeviceEnumerator *devices = nullptr;
    if (!devices) {
        CoCreateInstance(
            __uuidof(MMDeviceEnumerator),
            nullptr,
            CLSCTX_ALL,
            __uuidof(IMMDeviceEnumerator),
            reinterpret_cast<void **>(&devices)
        );
    }
    return devices;
}

// Lấy lại mỗi lần gọi, vì người dùng có thể vừa đổi sang loa khác
ComPtr<IAudioEndpointVolume> currentSpeaker()
{
    IMMDeviceEnumerator *devices = audioDevices();
    ComPtr<IMMDevice> speaker;
    ComPtr<IAudioEndpointVolume> volume;
    if (!devices) return nullptr;

    HRESULT result =
        devices->GetDefaultAudioEndpoint(eRender, eMultimedia, speaker.GetAddressOf());
    if (SUCCEEDED(result)) {
        result = speaker->Activate(
            __uuidof(IAudioEndpointVolume),
            CLSCTX_ALL,
            nullptr,
            reinterpret_cast<void **>(volume.GetAddressOf())
        );
    }
    return SUCCEEDED(result) ? volume : nullptr;
}

} // namespace

std::optional<SystemVolume::Volume> SystemVolume::read()
{
    const ComPtr<IAudioEndpointVolume> speaker = currentSpeaker();
    float level = 0;
    BOOL isMuted = FALSE;
    if (!speaker) return std::nullopt;
    if (FAILED(speaker->GetMasterVolumeLevelScalar(&level))) return std::nullopt;
    if (FAILED(speaker->GetMute(&isMuted))) return std::nullopt;
    return Volume{qBound(0, qRound(level * 100), 100), isMuted != FALSE};
}

bool SystemVolume::set(const Volume &volume)
{
    const ComPtr<IAudioEndpointVolume> speaker = currentSpeaker();
    if (!speaker) return false;

    const float level = float(volume.percent) / 100;
    return SUCCEEDED(speaker->SetMasterVolumeLevelScalar(level, nullptr))
        && SUCCEEDED(speaker->SetMute(volume.isMuted, nullptr));
}
