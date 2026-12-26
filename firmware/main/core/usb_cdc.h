#pragma once

#include <stddef.h>
#include <stdint.h>

#include "esp_err.h"

typedef void (*usb_cdc_rx_cb_t)(const uint8_t *data, size_t len);

esp_err_t usb_cdc_init(usb_cdc_rx_cb_t on_rx);

esp_err_t usb_cdc_write(const uint8_t *data, size_t len);
