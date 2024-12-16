#include "FreeRTOS.h"
#include "task.h"
#include <stdio.h>

#define mainTASK_PRIORITY ( tskIDLE_PRIORITY + 2)
static int counter = 0;

void vTask1(void *pvParameters) {
    (void) pvParameters;
    while (1) {
        counter++;
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
int main(void) {
    
    xTaskCreate(vTask1, "Task1", configMINIMAL_STACK_SIZE, NULL, mainTASK_PRIORITY, NULL);
    
    vTaskStartScheduler();

    // Infinite loop (should never reach here if scheduler starts successfully)
    while (1) {
    }

    return 0;  // Questo punto non sarà mai raggiunto
}