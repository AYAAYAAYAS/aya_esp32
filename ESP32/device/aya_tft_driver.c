#include "aya_tft_driver.h"

#ifdef RTOS_USE
extern SemaphoreHandle_t lcd_mutex;
#endif
static const char *TAG = "lcd";

int16_t _width, _height, rotation_flag;

static void LCD_Reset(void)
{
    TFT_RST_0;
    delay_xms(100);
    TFT_RST_1;
    delay_xms(50);
}

void tft_backlight_set(bool on)
{
    gpio_set_level(TFT_BLk_PIN_SPI, on ? 0 : 1);
}

void tft_set_window(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
    if (rotation_flag == 1)
    {
        x0 += TFT_X_OFFSET;
        x1 += TFT_X_OFFSET;
        y0 += TFT_Y_OFFSET;
        y1 += TFT_Y_OFFSET;
    }
    else if(rotation_flag == 3)
    {
        x0 += TFT_Y_OFFSET;
        x1 += TFT_Y_OFFSET;
        y0 += TFT_X_OFFSET;
        y1 += TFT_X_OFFSET;
    }
    tft_send_cmd(0x2A); 
    tft_send_data(x0 >> 8);
    tft_send_data(x0 & 0xFF);
    tft_send_data(x1 >> 8);
    tft_send_data(x1 & 0xFF);
    tft_send_cmd(0x2B); 
    tft_send_data(y0 >> 8);
    tft_send_data(y0 & 0xFF);
    tft_send_data(y1 >> 8);
    tft_send_data(y1 & 0xFF);
    tft_send_cmd(0x2C); 
}

void LCD_fill(uint16_t color)
{
    tft_set_window(0, 0, _width - 1, _height - 1);
    uint16_t buf[_width * 8]; 
    for (int i = 0; i < _width * 8; i++)
        buf[i] = color;

    int remaining_rows = _height;
    while (remaining_rows > 0)
    {
        int rows_to_send = remaining_rows > 8 ? 8 : remaining_rows;
        LCD_SEND_DATA(buf, rows_to_send * _width);
        remaining_rows -= rows_to_send;
    }
}
void LCD_Rotation(u8 rotation)
{
    switch (rotation)
    {
    case 0:
    case 1:
        _width = ST7789_2_25_WIDTH;
        _height = ST7789_2_25_HEIGHT;
        rotation_flag = 1;
        break;
    case 2:
    case 3:
        _width = ST7789_2_25_HEIGHT;
        _height = ST7789_2_25_WIDTH;
        rotation_flag = 3;
        break;
    default:
        break;
    }
}
void LCD_Clear(uint16_t color)
{
    fillRect(0, 0, _width, _height, color);
}

void LCD_Draw_Pixel(uint16_t x, uint16_t y, uint16_t color)
{
    if (x >= _width || y >= _height)
        return;
    tft_set_window(x, y, x, y);
    tft_send_data(color >> 8);
    tft_send_data(color & 0xFF);
}

void LCD_Draw_Line(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color)
{
    int xerr = 0, yerr = 0, delta_x = x1 - x0, delta_y = y1 - y0;
    int incx = (delta_x > 0) ? 1 : (delta_x == 0) ? 0
                                                  : -1;
    int incy = (delta_y > 0) ? 1 : (delta_y == 0) ? 0
                                                  : -1;
    delta_x = abs(delta_x);
    delta_y = abs(delta_y);
    int distance = (delta_x > delta_y) ? delta_x : delta_y;
    int uRow = x0, uCol = y0;

    for (int t = 0; t <= distance; t++)
    {
        LCD_Draw_Pixel(uRow, uCol, color);
        xerr += delta_x;
        yerr += delta_y;
        if (xerr > distance)
        {
            xerr -= distance;
            uRow += incx;
        }
        if (yerr > distance)
        {
            yerr -= distance;
            uCol += incy;
        }
    }
}

void drawFastVLine(uint16_t x, uint16_t y, uint16_t h, uint16_t color)
{
    if (x >= _width || y >= _height)
        return;
    if ((y + h - 1) >= _height)
        h = _height - y;

    tft_set_window(x, y, x, y + h - 1);
    uint8_t hi = color >> 8;
    uint8_t lo = color & 0xFF;

    for (uint16_t i = 0; i < h; i++)
    {
        tft_send_data(hi);
        tft_send_data(lo);
    }
}

void drawFastHLine(uint16_t x, uint16_t y, uint16_t w, uint16_t color)
{
    if (x >= _width || y >= _height)
        return;
    if ((x + w - 1) >= _width)
        w = _width - x;

    tft_set_window(x, y, x + w - 1, y);
    uint8_t hi = color >> 8;
    uint8_t lo = color & 0xFF;

    for (uint16_t i = 0; i < w; i++)
    {
        tft_send_data(hi);
        tft_send_data(lo);
    }
}


void fillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    if (x >= _width || y >= _height)
        return;
    if ((x + w - 1) >= _width)
        w = _width - x;
    if ((y + h - 1) >= _height)
        h = _height - y;

    tft_set_window(x, y, x + w - 1, y + h - 1);
    uint8_t hi = color >> 8;
    uint8_t lo = color & 0xFF;

    for (uint32_t i = 0; i < (uint32_t)w * h; i++)
    {
        tft_send_data(hi);
        tft_send_data(lo);
    }
}


uint16_t color565(uint8_t r, uint8_t g, uint8_t b)
{
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

uint32_t mypow(uint8_t m, uint8_t n)
{
    uint32_t res = 1;
    while (n--)
        res *= m;
    return res;
}
void LCD_Draw_Rectangle(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color)
{
    LCD_Draw_Line(x1, y1, x2, y1, color);
    LCD_Draw_Line(x1, y1, x1, y2, color);
    LCD_Draw_Line(x1, y2, x2, y2, color);
    LCD_Draw_Line(x2, y1, x2, y2, color);
}

void LCD_ShowChar(int16_t x, int16_t y, unsigned char c, uint16_t color, uint16_t bg, uint8_t size)
{
    if ((x >= _width) || (y >= _height)) return;

    for (int8_t i = 0; i < 6; i++)
    {
        uint8_t line;
        if (i == 5)
            line = 0x0;
        else
            line = pgm_read_byte(ascii_font_5x7 + (c * 5) + i);

        for (int8_t j = 0; j < 8; j++)
        {
            uint16_t draw_color = (line & 0x01) ? color : bg;

            fillRect(
                x + (i * size),
                y + (j * size),
                size,
                size,
                draw_color
            );
            line >>= 1;
        }
    }
}

void LCD_ShowString(uint16_t x, uint16_t y, const char *str, uint16_t fc, uint16_t bc, uint8_t size)
{
    // #ifdef RTOS_USE
    // xSemaphoreTake(lcd_mutex, portMAX_DELAY);
    // #endif
    uint8_t x_pos = x;
    if (str == NULL)
        return;

    while (*str != '\0')
    {
        if (x_pos + size > _width)
            break;  
        LCD_ShowChar(x_pos, y, *str, fc, bc, size);
        x_pos += size*6;
        str++;
    }
    // #ifdef RTOS_USE
    // xSemaphoreGive(lcd_mutex);
    // #endif
}


void LCD_ShowInt(uint16_t x, uint16_t y, int num, uint16_t fc, uint16_t bc, u8 size)
{
    char buf[16];
    sprintf(buf, "%d", num);
    LCD_ShowString(x, y, buf, fc, bc, size);
}

void LCD_ShowFloat(uint16_t x, uint16_t y, float num, uint8_t decimals, uint16_t fc, uint16_t bc, u8 size)
{
    char buf[20];
    char format[10];
    sprintf(format, "%%.%df", decimals);
    sprintf(buf, format, num);
    LCD_ShowString(x, y, buf, fc, bc, size);
}

void LCD_Init(void)
{
    SPI_Init();
    LCD_Reset();
    LCD_Rotation(3);
    tft_send_cmd(0xB2);
    tft_send_data(0x0C);
    tft_send_data(0x0C);
    tft_send_data(0x00);
    tft_send_data(0x33);
    tft_send_data(0x33);

    tft_send_cmd(0xB0);
    tft_send_data(0x00);
    tft_send_data(0xE0);

    tft_send_cmd(0x36);
    if (rotation_flag == 1)
        tft_send_data(0x00);
    else if (rotation_flag == 3)
        tft_send_data(0x60);
    else
        tft_send_data(0x00);

    tft_send_cmd(0x3A);
    tft_send_data(0x05);

    tft_send_cmd(0xB7);
    tft_send_data(0x45);

    tft_send_cmd(0xBB);
    tft_send_data(0x1D);

    tft_send_cmd(0xC0);
    tft_send_data(0x2C);

    tft_send_cmd(0xC2);
    tft_send_data(0x01);

    tft_send_cmd(0xC3);
    tft_send_data(0x19);

    tft_send_cmd(0xC4);
    tft_send_data(0x20);

    tft_send_cmd(0xC6);
    tft_send_data(0x0F);

    tft_send_cmd(0xD0);
    tft_send_data(0xA4);
    tft_send_data(0xA1);

    tft_send_cmd(0xD6);
    tft_send_data(0xA1);

    tft_send_cmd(0xE0);
    tft_send_data(0xD0);
    tft_send_data(0x10);
    tft_send_data(0x21);
    tft_send_data(0x14);
    tft_send_data(0x15);
    tft_send_data(0x2D);
    tft_send_data(0x41);
    tft_send_data(0x44);
    tft_send_data(0x4F);
    tft_send_data(0x28);
    tft_send_data(0x0E);
    tft_send_data(0x0C);
    tft_send_data(0x1D);
    tft_send_data(0x1F);

    tft_send_cmd(0xE1);
    tft_send_data(0xD0);
    tft_send_data(0x0F);
    tft_send_data(0x1B);
    tft_send_data(0x0D);
    tft_send_data(0x0D);
    tft_send_data(0x26);
    tft_send_data(0x42);
    tft_send_data(0x54);
    tft_send_data(0x50);
    tft_send_data(0x3E);
    tft_send_data(0x1A);
    tft_send_data(0x18);
    tft_send_data(0x22);
    tft_send_data(0x25);

    tft_send_cmd(0x11);
    delay_xms(120);
    tft_send_cmd(0x29);
    ESP_LOGI(TAG, "ST7789 initialized successfully");
    tft_backlight_set(true);
    LCD_Clear(RED);
}

void LCD_demo(void)
{

    LCD_ShowChar(10, 0, 'N', WHITE, RED, 1);
    LCD_ShowChar(10, 10, 'S', WHITE, RED, 1);
    LCD_ShowString(0, 10, "aas", WHITE, RED, 1);
    LCD_ShowInt(40, 10, 12345, 0x001F, RED, 1);

    // LCD_ShowFloat(40, 10, 3.14159, 2, 0x07E0, RED, 1);
}
