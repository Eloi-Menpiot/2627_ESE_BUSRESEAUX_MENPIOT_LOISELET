#include "main.h"
#include <stdio.h>
#include <stdint.h>
#include "echo.h"

extern UART_HandleTypeDef huart2;

static uint8_t rxChar;

void rx_init(void)
{
	setvbuf(stdout, NULL, _IONBF, 0);   // disable printf buffering
	printf("\r\n=== Echo test on UART2 ===\r\n");
	printf("Type something, it will be echoed back:\r\n");
}

void rx_process(void)
{
	if (HAL_UART_Receive(&huart2, &rxChar, 1, 100) == HAL_OK)
	{
		if (rxChar == '\r')             // Enter key
		{
			printf("\r\n");
		}
		else
		{
			printf("%c", rxChar);       // echo through the printf redirection
		}
	}
}
