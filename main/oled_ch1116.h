#ifndef OLED_CH1116_H
#define OLED_CH1116_H

#include "driver/i2c_master.h"

typedef struct {
    i2c_master_dev_handle_t i2c_dev;
} oled_dev_t;

// 初始化 OLED 硬件并挂载到总线
esp_err_t oled_init(i2c_master_bus_handle_t bus_handle, oled_dev_t *oled);

// 基础操作
void oled_clear(oled_dev_t *oled);
void oled_show_string_8x8(oled_dev_t *oled, uint8_t row, uint8_t col, char *str);

#endif