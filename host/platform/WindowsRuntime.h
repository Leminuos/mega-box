#pragma once

#include <windows.h>
#include <asyncinfo.h>
#include <inspectable.h>
#include <roapi.h>
#include <winstring.h>
#include <wrl/client.h>

#include <QDeadlineTimer>
#include <QString>

#include <chrono>

/**
 * Phần dùng chung để gọi Windows Runtime, vì MinGW không có header của các API này.
 */
namespace WindowsRuntime {

using Microsoft::WRL::ComPtr;

inline constexpr std::chrono::seconds ReplyTimeout{1};
inline constexpr DWORD ReplyCheckMs = 2;
inline constexpr qint64 TicksPerMs = 10'000;   /* Windows tính thời gian theo đơn vị 100 ns */
inline const HRESULT ReplyTimeoutError = HRESULT_FROM_WIN32(ERROR_TIMEOUT);

/* Hàm không dùng tới chỉ giữ chỗ để các hàm sau nằm đúng vị trí */
#define UNUSED_METHOD(name) virtual HRESULT STDMETHODCALLTYPE name() = 0

template <typename T>
struct AsyncOperation : IInspectable {
    UNUSED_METHOD(put_Completed);
    UNUSED_METHOD(get_Completed);
    virtual HRESULT STDMETHODCALLTYPE GetResults(T *result) = 0;
};

/**
 * Chờ một việc chạy xong rồi lấy kết quả. Chặn luồng đang gọi.
 *
 * @param operation  Việc đang chạy
 * @param result     Nơi nhận kết quả
 * @return ReplyTimeoutError khi chờ quá lâu, mã lỗi khác khi việc đó thất bại
 */
template <typename T>
HRESULT waitFor(AsyncOperation<T> *operation, T *result)
{
    ComPtr<IAsyncInfo> info;
    const HRESULT queried = operation->QueryInterface(
        __uuidof(IAsyncInfo),
        reinterpret_cast<void **>(info.GetAddressOf())
    );
    if (FAILED(queried)) return queried;

    const QDeadlineTimer deadline(ReplyTimeout);
    AsyncStatus status = Started;
    while (SUCCEEDED(info->get_Status(&status)) && status == Started) {
        if (deadline.hasExpired()) {
            info->Cancel();
            return ReplyTimeoutError;
        }
        Sleep(ReplyCheckMs);
    }
    return operation->GetResults(result);
}

/**
 * Đọc một thuộc tính kiểu chữ.
 *
 * @param object  Đối tượng cần đọc
 * @param getter  Hàm get_ của thuộc tính
 * @return Nội dung đã bỏ khoảng trắng ở hai đầu, rỗng khi không đọc được
 */
template <typename T>
QString readText(T *object, HRESULT (STDMETHODCALLTYPE T::*getter)(HSTRING *))
{
    HSTRING text = nullptr;
    if (FAILED((object->*getter)(&text))) return {};

    UINT32 length = 0;
    const wchar_t *characters = WindowsGetStringRawBuffer(text, &length);
    const QString result = QString::fromWCharArray(characters, int(length)).trimmed();
    WindowsDeleteString(text);
    return result;
}

/**
 * Lấy phần tĩnh của một class.
 *
 * @param className  Tên đầy đủ của class
 * @param id         IID của interface tĩnh
 * @return Rỗng khi Windows không có class này
 */
template <typename T>
ComPtr<T> activationFactory(const QString &className, const IID &id)
{
    HSTRING name = nullptr;
    WindowsCreateString(
        reinterpret_cast<const wchar_t *>(className.utf16()),
        UINT32(className.size()),
        &name
    );
    ComPtr<T> factory;
    RoGetActivationFactory(name, id, reinterpret_cast<void **>(factory.GetAddressOf()));
    WindowsDeleteString(name);
    return factory;
}

} // namespace WindowsRuntime
