#include "stm32f1xx_hal.h"

#include "user_task.h"
#include "stdint.h"
#include "stdio.h"

#include "FreeRTOS.h"
#include "task.h"


extern UART_HandleTypeDef huart1;	

void func2(void)
{
	uint8_t arr[50 * 4] = {0};
	(void)arr;
}
void func1(void)
{
	uint8_t arr[50 * 4] = {0};
	(void)arr;
	func2();
}

void vPrintTaskInfo(uint8_t *pucName)
{
	TaskHandle_t TaskHandle;
	TaskStatus_t TaskStatus;

	uint8_t aucTaskName[16];

	TaskHandle = xTaskGetHandle((const char *)pucName);

	vTaskGetInfo((TaskHandle_t )TaskHandle,
			     (TaskStatus_t* )&TaskStatus,
			     (BaseType_t )pdTRUE,
			     (eTaskState )eInvalid);

	printf("任务名称                      : %s\r\n", TaskStatus.pcTaskName);
	printf("任务编号                      : %d\r\n", (int)TaskStatus.xTaskNumber);
	printf("任务状态                      : %d\r\n", TaskStatus.eCurrentState);
	printf("任务当前优先级                : %d\r\n", (int)TaskStatus.uxCurrentPriority);
	printf("任务基优先级                  : %d\r\n", (int)TaskStatus.uxBasePriority);
	printf("任务栈基地址                  : %#x\r\n", (int)TaskStatus.pxStackBase);
	printf("任务栈历史最高水位与栈顶距离  : %d\r\n", TaskStatus.usStackHighWaterMark);
	printf("\r\n");
}

int fputc(int ch, FILE *f)
{
//	HAL_UART_Transmit(&huart1, (uint8_t *)&ch, 1, 10);

	while(huart1.Instance->SR & UART_FLAG_TXE == 0)
	{
		;
	}
	huart1.Instance->DR = *(uint8_t *)&ch;
	return ch;
}
