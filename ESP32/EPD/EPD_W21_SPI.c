#include "EPD_W21_SPI.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "EINK";
static spi_device_handle_t spi_handle;   // 静态句柄，不暴露

void delay_xms(unsigned int xms)
{
    vTaskDelay(pdMS_TO_TICKS(xms));
}

void EPD_W21_SPI_Init(void)
{
    // 1. 配置基本 GPIO
    gpio_set_direction(PIN_NUM_DC, GPIO_MODE_OUTPUT);
    gpio_set_direction(PIN_NUM_RST, GPIO_MODE_OUTPUT);
    gpio_set_direction(PIN_NUM_BUSY, GPIO_MODE_INPUT);
    gpio_set_direction(PIN_NUM_CS, GPIO_MODE_OUTPUT);
    gpio_set_level(PIN_NUM_CS, 1);   // CS 默认高电平

    // 2. 初始化 SPI 总线
    spi_bus_config_t buscfg = {
        .mosi_io_num = PIN_NUM_MOSI,
        .miso_io_num = -1,
        .sclk_io_num = PIN_NUM_CLK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 4096
    };
    spi_device_interface_config_t devcfg = {
        .mode = 0,
        .clock_speed_hz = 4 * 1000 * 1000,
        .spics_io_num = PIN_NUM_CS,
        .queue_size = 7,
        .flags = SPI_DEVICE_HALFDUPLEX
    };
    ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &buscfg, SPI_DMA_CH_AUTO));
    ESP_ERROR_CHECK(spi_bus_add_device(SPI2_HOST, &devcfg, &spi_handle));

    ESP_LOGI(TAG, "SPI initialized");
}

static void spi_write_byte(uint8_t data)
{
    spi_transaction_t trans = {
        .length = 8,
        .tx_buffer = &data
    };
    spi_device_transmit(spi_handle, &trans);
}

void EPD_W21_WriteCMD(unsigned char cmd)
{
    gpio_set_level(PIN_NUM_DC, 0);
    spi_write_byte(cmd);
}

void EPD_W21_WriteDATA(unsigned char data)
{
    gpio_set_level(PIN_NUM_DC, 1);
    spi_write_byte(data);
}

uint8_t isEPD_W21_BUSY(void)
{
    return gpio_get_level(PIN_NUM_BUSY);
}