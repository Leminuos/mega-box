#pragma once

#include <QWidget>

struct tagMSG;

/**
 * Cửa sổ thay thanh tiêu đề của Windows bằng một widget của app.
 *
 * Vẫn giữ khung của Windows nên bóng đổ và phím tắt cửa sổ hoạt động như bình thường. Dùng cho cửa
 * sổ có cỡ cố định, không kéo mép được.
 */
class FramelessWindow : public QWidget
{
    Q_OBJECT

public:
    explicit FramelessWindow(QWidget *parent = nullptr);

protected:
    /**
     * Chọn widget dùng làm thanh tiêu đề.
     *
     * Kéo chỗ không có nút để di chuyển cửa sổ. Widget phải nằm sát mép trên của cửa sổ.
     *
     * @param titleBar  Widget con của cửa sổ
     */
    void setTitleBar(QWidget *titleBar);

    bool nativeEvent(const QByteArray &eventType, void *message, qintptr *result) override;

private:
    qintptr hitTest(const tagMSG &message) const;
    bool isTitleBarArea(const QPoint &position) const;

    QWidget *m_titleBar = nullptr;
};
