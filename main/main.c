#include <stdio.h>
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2c_master.h"
#include "aht10.h"
#include "oled_ch1116.h"

// 假设 I2C1 连接 OLED 的引脚
#define I2C1_SCL_IO           GPIO_NUM_18 
#define I2C1_SDA_IO           GPIO_NUM_19

// 假设 I2C0 连接 AHT10 的引脚
#define I2C0_SCL_IO           GPIO_NUM_23
#define I2C0_SDA_IO           GPIO_NUM_22

void app_main(void) {
    // ---- 初始化 I2C 总线 0 (给 AHT10) ----
    i2c_master_bus_config_t bus0_cfg = {
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .i2c_port = I2C_NUM_0,
        .scl_io_num = I2C0_SCL_IO,
        .sda_io_num = I2C0_SDA_IO,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    i2c_master_bus_handle_t bus0_handle;
    ESP_ERROR_CHECK(i2c_new_master_bus(&bus0_cfg, &bus0_handle));

    // ---- 初始化 I2C 总线 1 (给 OLED) ----
    i2c_master_bus_config_t bus1_cfg = {
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .i2c_port = I2C_NUM_1, // 明确使用 I2C1
        .scl_io_num = I2C1_SCL_IO,
        .sda_io_num = I2C1_SDA_IO,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    i2c_master_bus_handle_t bus1_handle;
    ESP_ERROR_CHECK(i2c_new_master_bus(&bus1_cfg, &bus1_handle));

    // ---- 初始化设备句柄 ----
    aht10_dev_t aht_sensor;
    oled_dev_t oled_screen;

    // AHT10 挂在 bus0，OLED 挂在 bus1
    ESP_ERROR_CHECK(aht10_init(bus0_handle, &aht_sensor));
    ESP_ERROR_CHECK(oled_init(bus1_handle, &oled_screen));

    char buf[16];
    while (1) {
        if (aht10_read_measurements(&aht_sensor) == ESP_OK) {
            snprintf(buf, sizeof(buf), "T:%.1f C", aht_sensor.temperature);
            oled_show_string_8x8(&oled_screen, 0, 0, buf);

            snprintf(buf, sizeof(buf), "H:%.1f %%", aht_sensor.humidity);
            oled_show_string_8x8(&oled_screen, 2, 0, buf);
            
            ESP_LOGI("MAIN", "Temp: %.1f, Hum: %.1f", aht_sensor.temperature, aht_sensor.humidity);
        }
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
