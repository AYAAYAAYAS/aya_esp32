#ifndef _TFT_DRIVER_H_
#define _TFT_DRIVER_H_


#include "main.h"

// #define TFT_COLUMN_OFFSET 12 // NV3007
// #define TFT_WIDTH  (142)
// #define TFT_HEIGHT (428)

#define ST7789_2_25_WIDTH   76   
#define ST7789_2_25_HEIGHT  284  
#define TFT_X_OFFSET 0x52   
#define TFT_Y_OFFSET 0x12

#define WHITE         	 0xFFFF
#define BLACK         	 0x0000	  
#define BLUE           	 0x001F  
#define BRED             0XF81F
#define GRED 			 0XFFE0
#define GBLUE			 0X07FF
#define RED           	 0xF800
#define MAGENTA       	 0xF81F
#define GREEN         	 0x07E0
#define CYAN          	 0x7FFF
#define YELLOW        	 0xFFE0
#define BROWN 			 0XBC40 
#define BRRED 			 0XFC07 
#define GRAY  			 0X8430 
#define DARKBLUE      	 0X01CF	
#define LIGHTBLUE      	 0X7D7C	
#define GRAYBLUE       	 0X5458 
#define LIGHTGREEN     	 0X841F 
#define LGRAY 			 0XC618 
#define LGRAYBLUE        0XA651 
#define LBBLUE           0X2B12 


typedef enum
{
    TFT_5X7_FONT                     = 0, // 5x7      字体
    TFT_6X8_FONT                     = 1, // 6x8      字体
    TFT_8X16_FONT                    = 2, // 8x16     字体
    TFT_12X24_FONT                   = 3, // 12x24    字体 
    TFT_16X32_FONT                   = 4, // 16x32    字体 
}TFT_font_size_enum;

typedef enum
{
    TFT_NV3007A                          = 0, 
    TFT_ST7789                           = 1,   
}TFT_IC_TYPE;    

#define pgm_read_byte(addr) (*(const unsigned char *)(addr))
#define TFT_DEFAULT_PENCOLOR         (RED   )                        // 默认的画笔颜色
#define TFT_DEFAULT_BGCOLOR          (WHITE )                        // 默认的背景颜色
#define TFT_DEFAULT_DISPLAY_FONT     (TFT_8X16_FONT)                      // 默认的字体模式
#define TFT_DEFAULT_DISPLAY_IC       (TFT_ST7789)                      // 默认的IC类型    

#define ST7789_MADCTL_MX  0x40  // 水平镜像
#define ST7789_MADCTL_MY  0x80  // 垂直镜像
#define ST7789_MADCTL_MV  0x20  // 行列交换
#define ST7789_MADCTL_RGB 0x00  // RGB 顺序
void LCD_Init                       (void);
void tft_backlight_set              (bool on);
void LCD_fill                       (uint16_t color);  
void LCD_Clear                      (uint16_t color);

void LCD_ShowChar                   (int16_t x, int16_t y, unsigned char c,uint16_t color, uint16_t bg, uint8_t size);
void LCD_ShowString                 (uint16_t x,uint16_t y,const char *str, uint16_t fc,uint16_t bc,uint8_t size);
void LCD_ShowFloat                  (uint16_t x, uint16_t y, float num, uint8_t decimals, uint16_t fc, uint16_t bc, u8 size);
void LCD_ShowInt                    (uint16_t x, uint16_t y, int num, uint16_t fc, uint16_t bc, u8 size);   

void tft_set_window                 (uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1);
void LCD_Draw_Pixel                 (uint16_t x, uint16_t y, uint16_t color);
void LCD_Draw_Line                  (uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color);
void LCD_Draw_Rectangle             (uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2,uint16_t color);


void tft_ShowPicture                (uint16_t x,uint16_t y,uint16_t length,uint16_t width,const uint8_t pic[]);
void tft_draw_image_bitmap          (uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint8_t *data);
void tft_show_chinese_16x16         (uint16_t x, uint16_t y, uint16_t color, uint8_t index);   
void fillScreen                     (uint16_t color);
void LCD_demo                       (void);
void fillRect                       (uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
void drawFastHLine                  (uint16_t x, uint16_t y, uint16_t w, uint16_t color);
void drawFastVLine                  (uint16_t x, uint16_t y, uint16_t h, uint16_t color);

#endif // _TFT_DRIVER_H_
