#include "oled_ch1116.h"
#include "font8x8.h" // 请确保该文件在同级目录且格式正确
#include <string.h>

#define OLED_ADDR 0x3C  // 通常 OLED 为 0x3C

// 内部函数：发送命令 (对应旧代码的 oled_command)
static void oled_send_cmd(oled_dev_t *oled, uint8_t cmd) {
    uint8_t buf[2] = {0x00, cmd};
    i2c_master_transmit(oled->i2c_dev, buf, 2, -1);
}

// 内部函数：发送数据 (对应旧代码的 oled_data)
static void oled_send_data(oled_dev_t *oled, uint8_t data) {
    uint8_t buf[2] = {0x40, data};
    i2c_master_transmit(oled->i2c_dev, buf, 2, -1);
}

// 设置光标 (保留 CH1116 的 +2 偏移)
void oled_set_pos(oled_dev_t *oled, uint8_t page, uint8_t col) {
    col += 2; 
    oled_send_cmd(oled, 0xB0 + page);
    oled_send_cmd(oled, 0x10 | ((col & 0xF0) >> 4));
    oled_send_cmd(oled, 0x00 | (col & 0x0F));
}

void oled_clear(oled_dev_t *oled) {
    for (uint8_t i = 0; i < 8; i++) {
        oled_set_pos(oled, i, 0);
        for (uint8_t j = 0; j < 128; j++) {
            oled_send_data(oled, 0x00);
        }
    }
}

esp_err_t oled_init(i2c_master_bus_handle_t bus_handle, oled_dev_t *oled) {
    i2c_device_config_t dev_cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = OLED_ADDR,
        .scl_speed_hz = 400000, // OLED 通常支持 400KHz 快模
    };
    
    esp_err_t ret = i2c_master_bus_add_device(bus_handle, &dev_cfg, &oled->i2c_dev);
    if (ret != ESP_OK) return ret;

    // CH1116 初始化序列
    oled_send_cmd(oled, 0xAE); // 关闭
    oled_send_cmd(oled, 0xA1); // 段重定向
    oled_send_cmd(oled, 0xC8); // COM方向
    oled_send_cmd(oled, 0xA8); // 复用率
    oled_send_cmd(oled, 0x3F);
    oled_send_cmd(oled, 0xD3); // 偏移
    oled_send_cmd(oled, 0x00);
    oled_send_cmd(oled, 0x40); // 起始行
    oled_send_cmd(oled, 0x81); // 对比度
    oled_send_cmd(oled, 0x7F);
    oled_send_cmd(oled, 0xA6); // 正常显示
    oled_send_cmd(oled, 0xAF); // 开启
    
    oled_clear(oled);
    return ESP_OK;
}

void oled_show_char_8x8(oled_dev_t *oled, uint8_t row, uint8_t col, char c) {
    if (c < 32 || c > 126) c = ' ';
    uint8_t index = c - 32;
    uint8_t x_pos = col * 8; 
    
    oled_set_pos(oled, row, x_pos);
    for (int i = 0; i < 8; i++) {
        oled_send_data(oled, font8x8[index][i]);
    }
}

void oled_show_string_8x8(oled_dev_t *oled, uint8_t row, uint8_t col, char *str) {
    while (*str && col < 16) {
        oled_show_char_8x8(oled, row, col, *str);
        col++;
        str++;
    }
}