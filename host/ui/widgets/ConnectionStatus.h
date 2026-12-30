#pragma once

#include <QColor>
#include <QWidget>

#include "../../device/Device.h"

/**
 * Thẻ cho biết trạng thái kết nối với box, nằm ở đáy menu.
 */
class ConnectionStatus : public QWidget
{
    Q_OBJECT

public:
    explicit ConnectionStatus(QWidget *parent = nullptr);

    /**
     * Đổi trạng thái đang hiện. Đã từng kết nối rồi mới mất thì hiện "Mất kết nối".
     *
     * @param state     Trạng thái mới
     * @param portName  Cổng đang dùng, rỗng khi chưa kết nối
     */
    void setConnection(Device::State state, const QString &portName);

    /**
     * Chuyển giữa dạng đầy đủ và dạng chỉ có icon.
     *
     * Ở dạng chỉ có icon, nội dung hiện khi rê chuột.
     *
     * @param isCompact  true để chỉ hiện icon
     */
    void setCompact(bool isCompact);

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    void updateToolTip();
    void drawBackground(QPainter &painter) const;
    void drawIcon(QPainter &painter) const;
    void drawText(QPainter &painter) const;

    QString m_icon;
    QColor m_iconColor;
    int m_badgeRadius = 0;
    QString m_title;
    QString m_detail;
    bool m_wasConnected = false;
    bool m_isCompact = false;
};
