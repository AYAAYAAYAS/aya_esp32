#ifndef __KEY_H
#define __KEY_H

#include "main.h"

/* 选择平台 */
// #define STM32_USE_HAL_DRIVER
// #define TI_USE
#define ESP32_USE

#define LONGPRESSMS 1200
#define PRESSMS 20
#define DOUBLEPRESSMS 250

typedef enum
{
  B1_KEY = 0,
  B2_KEY,
  B3_KEY,
  B4_KEY,
  KEY_COUNT
} KEY_ID;

typedef enum
{
  key_release = 0,
  key_press,
  key_longpress,
  key_doubleclick
} Key_StateTypedef;

typedef struct
{

#ifdef TI_USE
  GPIO_Regs *gpio;
  uint32_t pins;
#endif

#ifdef STM32_USE_HAL_DRIVER
  GPIO_TypeDef *GPIOx;
  uint16_t GPIO_Pin;
#endif

#ifdef ESP32_USE
  gpio_num_t gpio_num;
#endif

  uint8_t Down;
  uint32_t press_tick;
  uint32_t release_tick;
  Key_StateTypedef key_state;
  uint8_t click_cnt;

} KEY_HandleTypedef;

extern KEY_HandleTypedef keyhandle[KEY_COUNT];

void KEY_Init(KEY_HandleTypedef *hkey,
#ifdef STM32_USE_HAL_DRIVER
              GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin
#endif
#ifdef TI_USE
              GPIO_Regs *gpio,
              uint32_t pins
#endif
#ifdef ESP32_USE
                  gpio_num_t gpio_num
#endif
);

void KEY_Get(KEY_HandleTypedef *hkey);
int KEY_FLAG_Get(void);

#ifdef RTOS_USE
void KeyQueue_Init(void);
void KeyQueue_Get(void);

extern int key;
extern int key_lock;
#endif // RTOS_USE

#endif //__KEY_H