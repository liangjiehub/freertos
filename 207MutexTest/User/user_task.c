#include "stm32f1xx_hal.h"
#include "stdint.h"
#include "stdio.h"
#include "user_task.h"
#include "freertos.h"
#include "task.h"
#include "cmsis_os2.h"
#include "queue.h"
#include "semphr.h"

extern UART_HandleTypeDef huart1;
extern osSemaphoreId_t myBinarySem01Handle;
extern osMutexId_t myMutex01Handle;

/// @brief      高优先级执行
///
/// @note
void vHighExecute()
{
    // 1. 每次进入任务，打印 【0】
    printf("[high] [0]\n\r");
    
    // 2. 每次获取到信号量后，打印 【1】
    xSemaphoreTake(myMutex01Handle, portMAX_DELAY);
    printf("[high] [1]\n\r");
    
    // 3. 使用信号量 0.5 秒
    HAL_Delay(500);
    
    // 4. 每次释放到信号量前，打印 【2】
    printf("[high] [2]\n\r");
    xSemaphoreGive(myMutex01Handle);
    
    // 5. 切换任务并延时 1 秒
    vTaskDelay(1000);
}

/// @brief      中优先级执行
///
/// @note
void vMidExecute()
{
    printf("[mid]\n\r");
    vTaskDelay(1000);
}

/// @brief      低优先级执行
///
/// @note
void vLowExecute()
{
    // 1. 每次进入任务，打印 【0】
    printf("[Low] [0]\n\r");
    
    // 2. 每次获取到信号量后，打印 【1】
    xSemaphoreTake(myMutex01Handle, portMAX_DELAY);
    printf("[Low] [1]\n\r");
    
    // 3. 使用信号量 5 秒
    HAL_Delay(5000);
    
    // 4. 每次释放到信号量前，打印 【2】
    printf("[Low] [2]\n\r");
    xSemaphoreGive(myMutex01Handle);
}

/// @brief      重定向 fputc，printf 打印的内容会从 UART1 发出
///
/// @note       
int fputc(int ch, FILE *f)
{
//    HAL_UART_Transmit(&huart1, (uint8_t*)&ch, 1, 10);
    
    while((huart1.Instance->SR & USART_SR_TXE) == 0)
    {
        ;
    }
    
    huart1.Instance->DR = *(uint8_t*)&ch;

    return ch;
}
