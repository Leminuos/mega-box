#pragma once

#include <QPointer>
#include <QWidget>

/**
 * Hộp nằm giữa cửa sổ, phủ mờ phần phía sau và giữ focus bên trong. Ban đầu đang ẩn.
 */
class Overlay : public QWidget
{
    Q_OBJECT

public:
    explicit Overlay(QWidget *parent = nullptr);

    /**
     * Đóng hộp, coi như người dùng không chọn gì.
     */
    void cancel();

protected:
    /**
     * Đặt nội dung của hộp. Gọi một lần.
     *
     * @param panel  Nội dung, đã có kích thước
     */
    void setPanel(QWidget *panel);

    /**
     * Hiện hộp.
     *
     * @param firstFocus  Widget trong hộp nhận focus
     */
    void openWithFocus(QWidget *firstFocus);

    void paintEvent(QPaintEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    bool focusNextPrevChild(bool next) override;

private:
    bool canTakeFocus(const QWidget *widget) const;

    QWidget *m_panel = nullptr;
    QPointer<QWidget> m_previousFocus;
};
