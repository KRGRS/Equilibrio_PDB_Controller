#include "usb_task.h"
#include "cmsis_os2.h"
#include "debug_log.h"
#include "main.h"
#include "string.h"
#include "equitrace.h"

extern osMessageQueueId_t usb_tx_queue;
extern osEventFlagsId_t system_event_flags;
extern UART_HandleTypeDef huart2;

#define UART_RX_BUF_SIZE 512
#define USB_TX_BURST_LIMIT 16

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

	while (1) {
		uint8_t did_work = 0;

		// TX DEPRECATED we will use DMA and UART directly; since too much packets were dropped;
		/*for (uint32_t i = 0; i < USB_TX_BURST_LIMIT; i++) {
			if (osMessageQueueGet(usb_tx_queue, (void *)&payload, NULL, 0) != osOK) {
				break;
			}

			did_work = 1;

			if (payload.len > 0) {
				if (HAL_UART_Transmit(&huart2,
						(uint8_t *)payload.buffer,
						payload.len,
						100) != HAL_OK) {
					break;
				}
			}
		}*/

		// RX
		uint8_t chr;
		equitrace_command_payload_t cmd;

		while(uart_rx_pop(&chr)){

			did_work = 1;

			if (equitrace_try_parse_command_from_stream(chr, &cmd) == 0) {

				if (cmd.flag_to_set & FLAG_PRECHARGE_REQUEST) {
					osEventFlagsSet(system_event_flags, FLAG_PRECHARGE_REQUEST);
				} else {
					osEventFlagsClear(system_event_flags, FLAG_PRECHARGE_REQUEST);
				}

				if (cmd.flag_to_set & FLAG_MOTOR_ENABLE) {
					osEventFlagsSet(system_event_flags, FLAG_MOTOR_ENABLE);
				} else {
					osEventFlagsClear(system_event_flags, FLAG_MOTOR_ENABLE);
				}

				if (cmd.flag_to_set & FLAG_ESTOP) {
					osEventFlagsSet(system_event_flags, FLAG_ESTOP);
				} else {
					osEventFlagsClear(system_event_flags, FLAG_ESTOP);
				}
			}
		}

		if(!did_work){
			osDelay(1);
		}
	};
};
