#include "usb_task.h"
#include "cmsis_os2.h"
#include "debug_log.h"
#include "main.h"
#include "string.h"

extern osMessageQueueId_t usb_tx_queue;
extern osEventFlagsId_t system_event_flags;
extern UART_HandleTypeDef huart2;

#define UART_RX_BUF_SIZE 128

static uint8_t uart_rx_byte;

static volatile uint8_t rx_buf[UART_RX_BUF_SIZE];
static volatile uint16_t rx_head = 0;
static volatile uint16_t rx_tail = 0;

static void uart_rx_push(uint8_t ch){
	uint16_t next = (uint16_t)((rx_head + 1U) % UART_RX_BUF_SIZE);

	if(next != rx_tail){
		rx_buf[rx_head] = ch;
		rx_head = next;
	}

	// buffer full, byte drop;
}

static uint8_t uart_rx_pop(uint8_t *ch){

	if(rx_head == rx_tail){
		return 0;
	}

	*ch = rx_buf[rx_tail];
	rx_tail = (uint16_t)((rx_tail + 1U) % UART_RX_BUF_SIZE);

	return 1;
}

static void parse_uart_command(const char *line)
{
	if (strcmp(line, "CMD;power;action=pchg_on") == 0) {
		osEventFlagsSet(system_event_flags, FLAG_PRECHARGE_REQUEST);

	} else if (strcmp(line, "CMD;power;action=pchg_off") == 0) {
		osEventFlagsClear(system_event_flags, FLAG_PRECHARGE_REQUEST);

	} else if (strcmp(line, "CMD;power;action=main_on") == 0) {
		osEventFlagsSet(system_event_flags, FLAG_MOTOR_ENABLE);

	} else if (strcmp(line, "CMD;power;action=main_off") == 0) {
		osEventFlagsClear(system_event_flags, FLAG_MOTOR_ENABLE);

	} else if (strcmp(line, "CMD;power;action=dchg_on") == 0) {
		osEventFlagsSet(system_event_flags, FLAG_DISCHARGE);

	} else if (strcmp(line, "CMD;power;action=dchg_off") == 0) {
		osEventFlagsClear(system_event_flags, FLAG_DISCHARGE);
	} else {

		usb_queue_obj_t payload;

		size_t len = strlen(line);

		if (len > sizeof(payload.buffer) - 2) {
			len = sizeof(payload.buffer) - 2;
		}

		memcpy(payload.buffer, line, len);
		payload.buffer[len++] = '\r';
		payload.buffer[len++] = '\n';

		payload.len = (uint16_t)len;

		if (osMessageQueuePut(usb_tx_queue, &payload, 0, 0) != osOK) {
			// TODO: Queue full handling; or other error occured;
		}
	}
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
	if (huart->Instance == USART2) {
		uart_rx_push(uart_rx_byte);
		HAL_UART_Receive_IT(&huart2, &uart_rx_byte, 1);
	}
}


void usb_task_run(void *argument) {
	LOG_TASK("started;name=%s", USB_TASK_NAME);

	if (usb_tx_queue == NULL) {
		//LOG_ERR("task_failed;name=%s;USB_TX_QUEUE_NON_EXISTENT", USB_TASK_NAME);
		Error_Handler();
	}

	HAL_UART_Receive_IT(&huart2, &uart_rx_byte, 1);

	LOG_TASK("init_ok;name=%s", USB_TASK_NAME);

	usb_queue_obj_t payload;

	char rx_line[64];
	uint32_t rx_idx = 0;

	while (1) {

		// TX
		if (osMessageQueueGet(usb_tx_queue, (void *)&payload, NULL, 0) == osOK) {
			if(payload.len > 0){
				if(HAL_UART_Transmit(&huart2, (uint8_t *)payload.buffer, payload.len, 100) != HAL_OK){
					// TODO: Gracefully Error Handling...;
				}
			}
		}

		// RX
		uint8_t chr;

		while(uart_rx_pop(&chr)){

			if(chr == '\r'){
				continue;
			}

			if (chr == '\n') {
				rx_line[rx_idx] = '\0';

				if (rx_idx > 0) {
					parse_uart_command(rx_line);
				}

				rx_idx = 0;
			} else {
				if (rx_idx < sizeof(rx_line) - 1) {
					rx_line[rx_idx++] = (char)chr;
				} else {
					// overflow: discard line
					rx_idx = 0;
				}
			}

		}

		// TODO: Scheduling
		osDelay(1);
	};
};
