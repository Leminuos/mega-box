#pragma once

#include <stdint.h>

#include "lvgl.h"

/**
 * @brief Tạo logo Mega Box, mọi chi tiết phóng theo cỡ.
 *
 * @param[in] parent  Đối tượng chứa logo
 * @param[in] size    Cạnh logo, pixel
 *
 * @return Logo vừa tạo
 */
lv_obj_t *logo_create(lv_obj_t *parent, int32_t size);
