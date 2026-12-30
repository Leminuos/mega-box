#pragma once

#include <QList>
#include <QWidget>

#include "../device/Device.h"

class ConnectionStatus;
class NavButton;
class QButtonGroup;
class QVBoxLayout;

/**
 * Menu bên trái của cửa sổ, có trạng thái kết nối với box ở đáy.
 */
class Sidebar : public QWidget
{
    Q_OBJECT

public:
    explicit Sidebar(QWidget *parent = nullptr);

    /**
     * Thêm một mục vào cuối menu. Mục đầu tiên được chọn sẵn.
     *
     * @param icon   Tên file trong assets/icons, không có đuôi .svg
     * @param title  Tên mục
     */
    void addItem(const QString &icon, const QString &title);

    /**
     * Chọn một mục như khi người dùng bấm vào.
     *
     * @param index  Thứ tự của mục theo lúc thêm, từ 0
     */
    void selectItem(int index);

    /**
     * Thêm khoảng trống co giãn, đẩy các mục thêm sau xuống đáy menu.
     */
    void addStretch();

    /**
     * Chuyển giữa menu đầy đủ và menu chỉ có icon.
     *
     * @param isCompact  true để chỉ hiện icon
     */
    void setCompact(bool isCompact);

    /**
     * Đổi trạng thái kết nối đang hiện ở đáy menu.
     *
     * @param state     Trạng thái mới
     * @param portName  Cổng của box, rỗng khi không thấy box
     */
    void setConnection(Device::State state, const QString &portName);

signals:
    /**
     * Báo người dùng đã chọn một mục.
     *
     * @param index  Thứ tự của mục theo lúc thêm, từ 0
     */
    void itemSelected(int index);

private:
    QVBoxLayout *m_itemLayout;
    ConnectionStatus *m_connectionStatus;
    QButtonGroup *m_group;
    QList<NavButton *> m_buttons;
};
