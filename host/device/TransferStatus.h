#pragma once

#include <QtTypes>

/**
 * Tiến độ nhận một khối dữ liệu do box báo, xem TRANSFER_STATUS trong docs/protocol.md.
 */
struct TransferStatus {
    /**
     * Trạng thái nhận.
     */
    enum class State : quint8 {
        Receiving = 0,   /* Đang chờ phần tiếp theo */
        Done = 1,        /* Đã nhận và lưu xong */
        Failed = 2,      /* Có lỗi, box đã bỏ khối này */
    };

    quint32 objectId = 0;             /* Mã của khối */
    State state = State::Receiving;   /* Trạng thái nhận */
    int error = 0;                    /* Mã lỗi, 0 nếu không lỗi */
    quint32 nextOffset = 0;           /* Vị trí byte tiếp theo box đang chờ */
};
