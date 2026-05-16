#include "stm32f1xx_hal.h"

#include "user_task.h"
#include "stdint.h"
#include "stdio.h"

#include "FreeRTOS.h"
#include "task.h"


extern UART_HandleTypeDef huart1;	

void vTask01()
{
	printf("A");
	portYIELD();  // 切换到其他任务 
}

void vTask02()	
{
	printf("B");
}
			
void vTask03()
{
	printf("C");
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
