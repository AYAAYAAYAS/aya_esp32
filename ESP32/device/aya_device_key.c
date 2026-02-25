#include "aya_device_key.h"

KEY_HandleTypedef keyhandle[KEY_COUNT];
int key_value;
int key_lock;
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
)
{

#ifdef STM32_USE_HAL_DRIVER
  hkey->GPIOx = GPIOx;
  hkey->GPIO_Pin = GPIO_Pin;
#endif

#ifdef TI_USE
  hkey->gpio = gpio;
  hkey->pins = pins;
#endif

#ifdef ESP32_USE
  hkey->gpio_num = gpio_num;

  gpio_config_t io_conf = {0};
  io_conf.mode = GPIO_MODE_INPUT;
  io_conf.pin_bit_mask = (1ULL << gpio_num);
  io_conf.pull_up_en = GPIO_PULLUP_ENABLE;
  gpio_config(&io_conf);
#endif

  hkey->key_state = key_release;
  hkey->click_cnt = 0;
  hkey->Down = 0;
  hkey->press_tick = 0;
  hkey->release_tick = 0;
}

/* ========================= 读取GPIO状态 ========================= */

static uint8_t KEY_ReadLevel(KEY_HandleTypedef *hkey)
{

#ifdef STM32_USE_HAL_DRIVER
  return HAL_GPIO_ReadPin(hkey->GPIOx, hkey->GPIO_Pin);
#endif

#ifdef TI_USE
  return DL_GPIO_readPins(hkey->gpio, hkey->pins);
#endif

#ifdef ESP32_USE
  return gpio_get_level(hkey->gpio_num);
#endif
}

/* ========================= 按键扫描 ========================= */

void KEY_Get(KEY_HandleTypedef *hkey)
{
  // uint32_t now = rt_tick_get();
  // uint32_t now = HAL_GetTick();
  uint32_t now = xTaskGetTickCount() * portTICK_PERIOD_MS;
  uint8_t level = KEY_ReadLevel(hkey);

  /* ---------- 单击确认 ---------- */
  if (hkey->click_cnt == 1 &&
      (now - hkey->release_tick) > DOUBLEPRESSMS)
  {
    printf("单击");
    hkey->key_state = key_press;
    hkey->click_cnt = 0;
  }

  /* ---------- 按下 ---------- */
  if (level == 0)
  {
    if (!hkey->Down)
    {
      hkey->Down = 1;
      hkey->press_tick = now;
    }
    else
    {
      if ((now - hkey->press_tick) >= LONGPRESSMS)
      {
        if (hkey->key_state != key_longpress)
        {
          hkey->key_state = key_longpress;
          printf("长按");
          hkey->click_cnt = 0;
        }
      }
    }
  }
  /* ---------- 松开 ---------- */
  else
  {
    if (hkey->Down)
    {
      uint32_t delta = now - hkey->press_tick;

      if (delta >= PRESSMS && delta < LONGPRESSMS)
      {
        if (hkey->click_cnt == 0)
        {
          hkey->click_cnt = 1;
          hkey->release_tick = now;
        }
        else
        {
          if ((now - hkey->release_tick) <= DOUBLEPRESSMS)
          {
            hkey->key_state = key_doubleclick;
            printf("双击");
          }
          hkey->click_cnt = 0;
        }
      }

      hkey->Down = 0;
    }
  }
}

int KEY_FLAG_Get(void)
{
  for (int i = 0; i < KEY_COUNT; i++)
  {
    KEY_Get(&keyhandle[i]);
  }

  for (int i = 0; i < KEY_COUNT; i++)
  {
    if (keyhandle[i].key_state != key_release)
    {
      int value = keyhandle[i].key_state + i * 10;
      keyhandle[i].key_state = key_release;
      return value;
    }
  }

  return 0;
}

#ifdef RTOS_USE
int key;
QueueHandle_t KeyQueue;

void KeyScanTask(void *pvParameters)
{
  int key_event;

  while (1)
  {
    key_event = KEY_FLAG_Get();

    if (key_event != 0)
    {
      xQueueSend(KeyQueue, &key_event, 0);
    }

    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

void KeyQueue_Init(void)
{
  KeyQueue = xQueueCreate(10, sizeof(int));
  xTaskCreate(KeyScanTask,
              "KeyScan",
              4096,
              NULL,
              4,
              NULL);
}


void KeyQueue_Get(void)
{
  if (xQueueReceive(KeyQueue, &key, 0))
  {
    switch (key)
    {
    case 1:
      printf("KEY0 单击\n");
      break;

    case 2:
      printf("KEY0 长按\n");
      break;

    case 3:
      printf("KEY0 双击\n");
      break;

    case 11:
      printf("KEY1 单击\n");
      break;

    case 12:
      printf("KEY1 长按\n");
      break;

    case 13:
      printf("KEY1 双击\n");
      break;
    
    case 21:
      printf("KEY2 单击\n");
      break;

    case 22:
      printf("KEY2 长按\n");
      break;

    case 23:
      printf("KEY2 双击\n");
      break;
    }
  }
}
#endif