#pragma once

#include <QWidget>

#include "../../device/Device.h"

class BoxPreview;
class QStackedLayout;
class StatusLabel;
class TextLabel;

/**
 * Hướng dẫn kết nối box, hiện thay cho nội dung trang khi chưa dùng được box.
 */
class ConnectionGuide : public QWidget
{
    Q_OBJECT

public:
    explicit ConnectionGuide(QWidget *parent = nullptr);

    /**
     * Đổi nội dung theo lý do chưa kết nối được.
     *
     * @param state     Trạng thái kết nối, khác Connecting và Connected
     * @param portName  Cổng đang gặp lỗi, rỗng khi không thấy box
     */
    void setConnection(Device::State state, const QString &portName);

    /**
     * Đổi độ phóng của khung xem trước màn box.
     *
     * @param scale  1.0 là 320x240 px
     */
    void setPreviewScale(qreal scale);

signals:
    /**
     * Báo người dùng muốn thử kết nối ngay.
     */
    void retryRequested();

    /**
     * Báo người dùng muốn mở mục Chẩn đoán.
     */
    void diagnosticsRequested();

private:
    QWidget *createStepsSection();
    QWidget *createErrorSection();
    void showSteps();
    void showError(
        const QString &reason,
        const QString &title,
        const QString &help,
        const QString &previewDetail
    );

    BoxPreview *m_preview;
    StatusLabel *m_errorLabel;
    TextLabel *m_errorTitle;
    TextLabel *m_errorHelp;
    QStackedLayout *m_sections;
};
