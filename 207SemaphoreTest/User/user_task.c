#include "stm32f1xx_hal.h"

#include "user_task.h"
#include "stdint.h"
#include "stdio.h"

#include "FreeRTOS.h"
#include "task.h"

#include "queue.h"
#include "cmsis_os2.h"
#include "semphr.h"

extern UART_HandleTypeDef huart1;	
extern osMessageQueueId_t ButtonQueueHandle;
extern osMessageQueueId_t TimerQueueHandle;
extern osMessageQueueId_t PrintQueueHandle;
extern osSemaphoreId_t myBinarySem01Handle;
extern osSemaphoreId_t myCountingSem01Handle;

static const uint8_t sc_aucButtonString_Up[] = "按键 [上] 被按下\r\n";
static const uint8_t sc_aucButtonString_Down[] = "按键 [下] 被按下\r\n";
static const uint8_t sc_aucButtonString_Enter[] = "按键 [确认] 被按下\r\n";
static const uint8_t sc_aucButtonString_Cancel[] = "按键 [取消] 被按下\r\n";

void vButtonScan()
{
	uint8_t ucButtonValueCurrent;    //当前键值
	static uint8_t s_ucButtonValueLast;    //上一次键值
	const uint8_t *c_pucSendString;
	// 1. 执行任务前，清空当前键值
	ucButtonValueCurrent = 0;

	// 2. 读取当前键值
	// 2.1 按键 1 被按下，键值 bit0 置 1
	if(HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_1) == GPIO_PIN_RESET)
	{
		ucButtonValueCurrent |= 0x01;

		// 上次按键没有按下， 当前按键已经按下， 则字符串入队
		if((s_ucButtonValueLast & 0x01) == 0)
		{
			c_pucSendString = sc_aucButtonString_Up;
			xQueueSend(PrintQueueHandle, &c_pucSendString, 0);
		}
	}

	// 2.2 按键 2 被按下，键值 bit1 置 1
	if(HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0) == GPIO_PIN_RESET)
	{
		ucButtonValueCurrent |= 0x02;
		if((s_ucButtonValueLast & 0x02) == 0)
		{
			c_pucSendString = sc_aucButtonString_Down;
			xQueueSend(PrintQueueHandle, &c_pucSendString, 0);
		}
	}

	// 2.3 按键 3 被按下，键值 bit2 置 1
	if(HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_15) == GPIO_PIN_RESET)
	{
		ucButtonValueCurrent |= 0x04;

		if((s_ucButtonValueLast & 0x04) == 0)
		{
			c_pucSendString = sc_aucButtonString_Enter;
			xQueueSend(PrintQueueHandle, &c_pucSendString, 0);
		}
	}

	// 2.4 按键 4 被按下，键值 bit3 置 1
	if(HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_14) == GPIO_PIN_RESET)
	{
		ucButtonValueCurrent |= 0x08;
		
		if((s_ucButtonValueLast & 0x08) == 0)
		{
			c_pucSendString = sc_aucButtonString_Cancel;
			xQueueSend(PrintQueueHandle, &c_pucSendString, 0);
		}
	}

	// 3. 如果当前键值与上一次键值不同，则将 【当前键值】 发送到 【按键队列】 中
	if(ucButtonValueCurrent != s_ucButtonValueLast)
	{
		xQueueSend(ButtonQueueHandle, &ucButtonValueCurrent, 0);
	}

	// 轮询按键情况，按键按下则信号量-- , 按键松开则信号量++
	uint8_t ucMask  = 0x01;

	for(uint8_t i = 0; i < 4; i++)
	{
		if(((ucButtonValueCurrent & ucMask) == 0) && ((s_ucButtonValueLast & ucMask) != 0))
		{
			xSemaphoreGive(myCountingSem01Handle);
		}
		else if(((ucButtonValueCurrent & ucMask) != 0) && ((s_ucButtonValueLast & ucMask) == 0))
		{
			xSemaphoreTake(myCountingSem01Handle, 0);
		}

		ucMask <<= 1;
	}

	// 4. 更新上次键值
	s_ucButtonValueLast = ucButtonValueCurrent;

	// 5. 切换任务并延时20ms
	vTaskDelay(20);
}

void vLedExecute()
{
	uint8_t ucButtonValue;

//	// 1. 接收键值， 不阻塞
//	if (xQueueReceive(ButtonQueueHandle, &ucButtonValue, 0))
//	{
//		// 1.1 根据键值点亮和熄灭对应的 LED
//		// 1.1.1 LED 1 操作
//		if((ucButtonValue & 0x01) != 0)
//		{
//			HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_RESET);
//		}
//		else
//		{
//			HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_SET);
//		}

//		// 1.1.2 LED 2 操作
//		if((ucButtonValue & 0x02) != 0)
//		{
//			HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_RESET);
//		}
//		else
//		{
//			HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_SET);
//		}

//		// 1.1.3 LED 3 操作
//		if((ucButtonValue & 0x04) != 0)
//		{
//			HAL_GPIO_WritePin(GPIOA, GPIO_PIN_7, GPIO_PIN_RESET);
//		}
//		else
//		{
//			HAL_GPIO_WritePin(GPIOA, GPIO_PIN_7, GPIO_PIN_SET);
//		}

//		// 1.1.4 LED 4 操作
//		if((ucButtonValue & 0x08) != 0)
//		{
//			HAL_GPIO_WritePin(GPIOA, GPIO_PIN_6, GPIO_PIN_RESET);
//		}
//		else
//		{
//			HAL_GPIO_WritePin(GPIOA, GPIO_PIN_6, GPIO_PIN_SET);
//		}
//	}

	// 获取计数信号量， 点亮和熄灭对应数量的 LED
	switch (uxSemaphoreGetCount(myCountingSem01Handle))
	{
		case 0:
			HAL_GPIO_WritePin(GPIOA, GPIO_PIN_6, GPIO_PIN_SET);
			HAL_GPIO_WritePin(GPIOA, GPIO_PIN_7, GPIO_PIN_SET);
			HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_SET);
			HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_SET);
			break;
		case 1:
			HAL_GPIO_WritePin(GPIOA, GPIO_PIN_6, GPIO_PIN_RESET);
			HAL_GPIO_WritePin(GPIOA, GPIO_PIN_7, GPIO_PIN_SET);
			HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_SET);
			HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_SET);
			break;
		case 2:
			HAL_GPIO_WritePin(GPIOA, GPIO_PIN_6, GPIO_PIN_RESET);
			HAL_GPIO_WritePin(GPIOA, GPIO_PIN_7, GPIO_PIN_RESET);
			HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_SET);
			HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_SET);
			break;
		case 3:
			HAL_GPIO_WritePin(GPIOA, GPIO_PIN_6, GPIO_PIN_RESET);
			HAL_GPIO_WritePin(GPIOA, GPIO_PIN_7, GPIO_PIN_RESET);
			HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_RESET);
			HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_SET);
			break;
		case 4:
			HAL_GPIO_WritePin(GPIOA, GPIO_PIN_6, GPIO_PIN_RESET);
			HAL_GPIO_WritePin(GPIOA, GPIO_PIN_7, GPIO_PIN_RESET);
			HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_RESET);
			HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_RESET);
			break;
		default:
			break;
	}

	// 2. 接收定时器的值，不阻塞
	//if (xQueueReceive(TimerQueueHandle, &ucButtonValue, 0))
	if(xSemaphoreTake(myBinarySem01Handle, 0))
	{
		HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13);
	}
	
	// 3. 切换任务并延时10ms
	vTaskDelay(10);
}


void vPrintButtonString()
{
	uint8_t *p;

	// 1. 接收按键字符串， 收不到就一直阻塞
	xQueueReceive(PrintQueueHandle, &p, portMAX_DELAY);

	// 2/ 打印字符串
	printf("%s", p);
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
