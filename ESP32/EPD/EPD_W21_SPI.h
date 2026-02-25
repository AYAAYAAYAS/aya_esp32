#ifndef __EPD_W21_SPI_H
#define __EPD_W21_SPI_H

#include <stdint.h>
#include "driver/spi_master.h"
#include "driver/gpio.h"
// 引脚定义（最好放在头文件中，以便其他地方使用）
#define PIN_NUM_MOSI GPIO_NUM_6
#define PIN_NUM_CLK  GPIO_NUM_4
#define PIN_NUM_CS   GPIO_NUM_7
#define PIN_NUM_DC   GPIO_NUM_3
#define PIN_NUM_RST  GPIO_NUM_2
#define PIN_NUM_BUSY GPIO_NUM_10

// 复位操作宏
#define EPD_W21_RST_1  gpio_set_level(PIN_NUM_RST, 1)
#define EPD_W21_RST_0  gpio_set_level(PIN_NUM_RST, 0)

// 函数声明
void delay_xms(unsigned int xms);
void EPD_W21_SPI_Init(void);
void EPD_W21_WriteCMD(unsigned char command);
void EPD_W21_WriteDATA(unsigned char datas);
uint8_t isEPD_W21_BUSY(void);   // 读取 BUSY 状态

#endif