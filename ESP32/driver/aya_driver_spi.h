#ifndef AYA_DRIVER_SPI_H
#define AYA_DRIVER_SPI_H

#include "driver/spi_master.h"
#include "driver/gpio.h"
#include "main.h"

#define USE_SOFT_SPI (0)

#if USE_SOFT_SPI
#define TFT_SOFT_SPI_DELAY  (0)
#define TFT_SCL_PIN_SPI              (GPIO_NUM_4 )
#define TFT_SDA_PIN_SPI              (GPIO_NUM_6 )
#else 
#define TFT_SPI_SPEED                (20*1000*1000)              // 硬件 SPI 速率
#define TFT_SPI                      (SPI2)                      // 硬件 SPI 号
#define TFT_SCL_PIN_SPI              (GPIO_NUM_4 )               // 硬件 SPI SCK 引脚
#define TFT_SDA_PIN_SPI              (GPIO_NUM_6 )               // 硬件 SPI MOSI 引脚
#define TFT_MOSI_PIN_SPI             (-1 )                       // 硬件 SPI MISO 引脚  
#endif // USE_SOFT_SPI

#define TFT_RST_PIN_SPI              (GPIO_NUM_2)                                 // (SPI串口)液晶复位引脚定义
#define TFT_DC_PIN_SPI               (GPIO_NUM_8)                                 // (SPI串口)液晶命令位引脚定义
#define TFT_CS_PIN_SPI               (GPIO_NUM_9)                                 // (SPI串口)液晶片选引脚定义
#define TFT_BLk_PIN_SPI              (GPIO_NUM_10)                                // (SPI串口)液晶背光引脚定义

#define TFT_RST_1  gpio_set_level(TFT_RST_PIN_SPI, 1)
#define TFT_RST_0  gpio_set_level(TFT_RST_PIN_SPI, 0)

#define TFT_DC_1   gpio_set_level(TFT_DC_PIN_SPI, 1)
#define TFT_DC_0   gpio_set_level(TFT_DC_PIN_SPI, 0)

#define TFT_CS_1   gpio_set_level(TFT_CS_PIN_SPI, 1)
#define TFT_CS_0   gpio_set_level(TFT_CS_PIN_SPI, 0)

#define TFT_SCLK_1   gpio_set_level(TFT_SCL_PIN_SPI, 1)
#define TFT_SCLK_0   gpio_set_level(TFT_SCL_PIN_SPI, 0)

#define TFT_MOSI_1   gpio_set_level(TFT_SDA_PIN_SPI, 1)
#define TFT_MOSI_0   gpio_set_level(TFT_SDA_PIN_SPI, 0)

#define TFT_BLK_1    gpio_set_level(TFT_BLk_PIN_SPI, 1)
#define TFT_BLK_0    gpio_set_level(TFT_BLk_PIN_SPI, 0)

void SPI_Init(void);
void spi_write_byte(uint8_t data);
void tft_send_cmd(uint8_t cmd);
void tft_send_data(uint8_t data);
void LCD_SEND_DATA(uint16_t *data, uint16_t len);
#endif // AYA_DRIVER_SPI_H
