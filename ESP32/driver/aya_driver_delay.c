#include "aya_driver_delay.h"
void delay_xms(unsigned int xms)
{
    vTaskDelay(pdMS_TO_TICKS(xms));
}

void delay_us(unsigned int us)
{
    vTaskDelay(pdMS_TO_TICKS(us/1000));
}
