#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/i2c-dev.h>

#define I2C_BUS "/dev/i2c-7"
#define OLED_ADDR 0x3C

int fd_oled;
#include "font8x8.h"
// 发送命令
void oled_command(uint8_t cmd) {
    uint8_t buf[2] = {0x00, cmd};
    if (write(fd_oled, buf, 2) != 2) {
        perror("Command failed");
    }
}

// 发送数据
void oled_data(uint8_t data) {
    uint8_t buf[2] = {0x40, data};
    if (write(fd_oled, buf, 2) != 2) {
        perror("Data failed");
    }
}

// 设置光标位置 (Page: 0-7, Column: 0-127)
void oled_set_pos(uint8_t page, uint8_t col) {
    col += 2; // CH1116 的 2 像素偏移关键点
    oled_command(0xB0 + page);               // 设置页地址
    oled_command(0x10 | ((col & 0xF0) >> 4)); // 设置列地址高 4 位
    oled_command(0x00 | (col & 0x0F));        // 设置列地址低 4 位
}

// 清屏
void oled_clear() {
    for (uint8_t i = 0; i < 8; i++) {
        oled_set_pos(i, 0);
        for (uint8_t j = 0; j < 128; j++) {
            oled_data(0x00);
        }
    }
}

// 初始化 CH1116
void oled_init() {
    oled_command(0xAE); // 关闭显示
    oled_command(0xA1); // 段重定向设置 (左右反转，根据布线可能需要调整)
    oled_command(0xC8); // COM 扫描方向 (上下反转)
    oled_command(0xA8); // 设置多路复用率
    oled_command(0x3F); // 1/64 duty
    oled_command(0xD3); // 设置显示偏移
    oled_command(0x00);
    oled_command(0x40); // 设置显示起始行
    oled_command(0x81); // 对比度设置
    oled_command(0x7F); // 亮度 0-FF
    oled_command(0xA6); // 正常显示 (A7 为反显)
    oled_command(0xAF); // 开启显示
    oled_clear();
}
/**
 * 在指定行列显示一个 8x8 字符
 * @param row 0-7 (对应 OLED 的 Page)
 * @param col 0-15 (把 128 像素水平分为 16 份)
 */
void oled_show_char_8x8(uint8_t row, uint8_t col, char c) {
    if (c < 32 || c > 126) c = ' ';
    
    uint8_t index = c - 32;
    // 计算实际的像素列坐标：每单位 col 占 8 像素
    // 记得保留 CH1116 的 +2 偏移
    uint8_t x_pos = col * 8; 
    
    oled_set_pos(row, x_pos);
    
    // 连续写入 8 字节数据
    for (int i = 0; i < 8; i++) {
        oled_data(font8x8[index][i]);
    }
}

/**
 * 显示一行字符串
 */
void oled_show_string_8x8(uint8_t row, uint8_t col, char *str) {
    while (*str && col < 16) {
        oled_show_char_8x8(row, col, *str);
        col++;
        str++;
    }
}



#define I2C_BUS_AHT "/dev/i2c-2"
#define AHT10_ADDR 0x38

// AHT10 指令
#define AHT10_CMD_INIT     0xE1  // 初始化
#define AHT10_CMD_MEASURE  0xAC  // 触发测量
#define AHT10_CMD_SOFTRESET 0xBA // 软复位

int fd_aht;

void aht10_init() {
    uint8_t buf[3];
    // AHT10 初始化序列：发送 0xE1, 0x08, 0x00
    buf[0] = AHT10_CMD_INIT;
    buf[1] = 0x08;
    buf[2] = 0x00;
    write(fd_aht, buf, 3);
    usleep(40000); // 等待初始化完成
}

void read_aht10(float *temp, float *humi) {
    uint8_t buf[6];
    
    // 1. 发送触发测量命令：0xAC, 0x33, 0x00
    buf[0] = AHT10_CMD_MEASURE;
    buf[1] = 0x33;
    buf[2] = 0x00;
    write(fd_aht, buf, 3);
    
    // 2. 等待测量完成 (AHT10 至少需要 75ms)
    usleep(80000);

    // 3. 读取 6 字节的数据
    // byte 0: 状态位 (bit 7 为 0 表示空闲)
    // byte 1-2, byte 3 高 4 位: 湿度 (20bit)
    // byte 3 低 4 位, byte 4-5: 温度 (20bit)
    if (read(fd_aht, buf, 6) != 6) {
        perror("读取 AHT10 失败");
        return;
    }

    // 4. 数据转换
    uint32_t raw_humi = ((uint32_t)buf[1] << 12) | ((uint32_t)buf[2] << 4) | (buf[3] >> 4);
    uint32_t raw_temp = ((uint32_t)(buf[3] & 0x0F) << 16) | ((uint32_t)buf[4] << 8) | buf[5];

    // 根据数据手册公式转换
    // 湿度 %RH = (Srh / 2^20) * 100
    *humi = (float)raw_humi * 100 / 1048576;
    // 温度 ℃ = (St / 2^20) * 200 - 50
    *temp = (float)raw_temp * 200 / 1048576 - 50;
}


// 绘制一个简单的 8x8 像素方块测试
void draw_test_pattern() {
    oled_set_pos(2, 60); // 在第 2 页，约中间位置
    for(int i=0; i<8; i++) {
        oled_data(0xFF); // 连续写入 8 个垂直字节（全黑方块）
    }
}


int main() {
    if ((fd_oled = open(I2C_BUS, O_RDWR)) < 0) {
        perror("Failed to open i2c bus");
        return 1;
    }

    if (ioctl(fd_oled, I2C_SLAVE, OLED_ADDR) < 0) {
        perror("Failed to acquire bus access/talk to slave");
        return 1;
    }

    printf("Initializing CH1116...\n");
    oled_init();
    
    printf("Drawing test pattern...\n");
    //draw_test_pattern();
    // 在第一行开头显示
    oled_show_string_8x8(0, 0, "Hello World 123");

    // 在第三行显示系统信息
   
    float temperature, humidity;

    if ((fd_aht = open(I2C_BUS_AHT, O_RDWR)) < 0) {
        perror("无法打开 I2C 总线");
        return 1;
    }

    if (ioctl(fd_aht, I2C_SLAVE, AHT10_ADDR) < 0) {
        perror("无法连接到 AHT10");
        return 1;
    }

    aht10_init();
    printf("AHT10 初始化完成，开始读取数据...\n\n");

    while(1) {
        read_aht10(&temperature, &humidity);
        char str[32];
        sprintf(str,"temp=%.2f c ",temperature);
        oled_show_string_8x8(1, 0, str);
        sprintf(str,"humd=%.2f %% ",humidity);
        oled_show_string_8x8(2, 0, str);
        //printf("\r温度: %.2f °C | 湿度: %.2f %%    ", temperature, humidity);
        //fflush(stdout); // 实时刷新输出
        sleep(2);       // 每 2 秒读取一次
    }

    close(fd_aht);


    //printf("Done. Check the screen.\n");
    close(fd_oled);
    return 0;
}
