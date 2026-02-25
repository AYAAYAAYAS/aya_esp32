#include "aya_driver_spi.h"

static const char *TAG = "SPI";

#if USE_SOFT_SPI

void SPI_Init(void)
{
    gpio_set_direction(TFT_SCL_PIN_SPI, GPIO_MODE_OUTPUT);
    gpio_set_direction(TFT_SDA_PIN_SPI, GPIO_MODE_OUTPUT);
    gpio_set_direction(TFT_DC_PIN_SPI, GPIO_MODE_OUTPUT);
    gpio_set_direction(TFT_RST_PIN_SPI, GPIO_MODE_OUTPUT);
    gpio_set_direction(TFT_BLk_PIN_SPI, GPIO_MODE_OUTPUT);
    gpio_set_direction(TFT_CS_PIN_SPI, GPIO_MODE_OUTPUT);
    gpio_set_level(TFT_CS_PIN_SPI, 1);
    gpio_set_level(TFT_SCL_PIN_SPI, 0);
    gpio_set_level(TFT_SDA_PIN_SPI, 0);
}

static void spi_write_byte(uint8_t data)
{
    u8 i;
    TFT_CS_0;
    for (i = 0; i < 8; i++)
    {
        TFT_SCLK_0;
        if (data & 0x80)
            TFT_MOSI_1;
        else
            TFT_MOSI_0;
        TFT_SCLK_1;
        data <<= 1;
    }
    TFT_CS_1;
}

static void tft_send_cmd(uint8_t cmd)
{
    TFT_DC_0;
    spi_write_byte(cmd);
}

static void tft_send_data(uint8_t data)
{
    TFT_DC_1;
    spi_write_byte(data);
}

#else
static spi_device_handle_t spi_handle;

void SPI_Init(void)
{
    gpio_set_direction(TFT_DC_PIN_SPI, GPIO_MODE_OUTPUT);
    gpio_set_direction(TFT_RST_PIN_SPI, GPIO_MODE_OUTPUT);
    gpio_set_direction(TFT_BLk_PIN_SPI, GPIO_MODE_OUTPUT);
    gpio_set_direction(TFT_CS_PIN_SPI, GPIO_MODE_OUTPUT);

    spi_bus_config_t buscfg = {
        .mosi_io_num = TFT_SDA_PIN_SPI,
        .miso_io_num = -1,
        .sclk_io_num = TFT_SCL_PIN_SPI,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 4096};

    spi_device_interface_config_t devcfg = {
        .mode = 3,
        .clock_speed_hz = TFT_SPI_SPEED,
        .spics_io_num = TFT_CS_PIN_SPI,
        .queue_size = 7,
        .flags = SPI_DEVICE_HALFDUPLEX};

    ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &buscfg, SPI_DMA_CH_AUTO));
    ESP_ERROR_CHECK(spi_bus_add_device(SPI2_HOST, &devcfg, &spi_handle));

    ESP_LOGI(TAG, "Hardware SPI initialized");
}

void spi_write_byte(uint8_t data)
{
    spi_transaction_t trans = {
        .length = 8,
        .tx_buffer = &data,
        .rx_buffer = NULL};
    spi_device_polling_transmit(spi_handle, &trans);
}

void tft_send_cmd(uint8_t cmd)
{
    TFT_DC_0;
    spi_write_byte(cmd);
}

void tft_send_data(uint8_t data)
{
    TFT_DC_1;
    spi_write_byte(data);
}

void LCD_SEND_DATA(uint16_t *data, uint16_t len)
{
    uint8_t buf[320 * 2]; 
    for (int i = 0; i < len; i++)
    {
        buf[2 * i] = data[i] >> 8;
        buf[2 * i + 1] = data[i] & 0xFF;
    }
    TFT_DC_1; 
    spi_transaction_t t;
    memset(&t, 0, sizeof(t));
    t.length = len * 16;
    t.tx_buffer = buf;
    spi_device_polling_transmit(spi_handle, &t);
}

#endif