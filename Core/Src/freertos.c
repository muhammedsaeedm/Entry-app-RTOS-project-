#include "FreeRTOS.h"
#include "task.h"
#include "main.h"

void vApplicationStackOverflowHook(xTaskHandle xTask, signed char *pcTaskName);
void vApplicationMallocFailedHook(void);

void vApplicationStackOverflowHook(xTaskHandle xTask, signed char *pcTaskName)
{
   (void)xTask;
   (void)pcTaskName;
   taskDISABLE_INTERRUPTS();
   for (;;) {
     HAL_GPIO_TogglePin(LD2_GPIO_Port, LD2_Pin);
     for (volatile uint32_t i = 0U; i < 400000U; i++) {
       __NOP();
     }
   }
}

void vApplicationMallocFailedHook(void)
{
   taskDISABLE_INTERRUPTS();
   for (;;) {
     HAL_GPIO_TogglePin(LD2_GPIO_Port, LD2_Pin);
     for (volatile uint32_t i = 0U; i < 150000U; i++) {
       __NOP();
     }
   }
}
