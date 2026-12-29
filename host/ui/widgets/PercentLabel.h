#pragma once

#include "TextLabel.h"

class Slider;

/**
 * Nhãn phần trăm đi kèm một thanh trượt, tự đổi theo giá trị của thanh trượt.
 */
class PercentLabel : public TextLabel
{
    Q_OBJECT

public:
    /**
     * Tạo nhãn.
     *
     * @param slider  Thanh trượt cần hiện giá trị
     */
    explicit PercentLabel(const Slider *slider, QWidget *parent = nullptr);

private:
    void showPercent(int percent);
};
