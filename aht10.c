#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/i2c-dev.h>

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

int main() {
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
        printf("\r温度: %.2f °C | 湿度: %.2f %%    ", temperature, humidity);
        fflush(stdout); // 实时刷新输出
        sleep(2);       // 每 2 秒读取一次
    }

    close(fd_aht);
    return 0;
}