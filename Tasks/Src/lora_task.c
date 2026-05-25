#include "lora_task.h"
#include "cmsis_os2.h"
#include "debug_log.h"
#include "main.h"
#include "sx127x_hw.h"
#include "sx127x_mod.h"
#include "sx127x_radio.h"
#include <string.h>
#include <stdarg.h>
#include <stdio.h>

extern SPI_HandleTypeDef hspi2;
extern osEventFlagsId_t system_event_flags;

// FOR DEBUG ONLY
extern UART_HandleTypeDef huart2;

#define LORA_RX_TIMEOUT_MS 100U
#define LORA_STATS_LOG_PERIOD_MS 1000U
#define LORA_DEADMAN_TIMEOUT_MS 3000U
#define PARSE_ERR_BUCKETS 16U

static sx127x_dev_t lora_dev;

// DEBUG ONLY
static void dbg_uart(const char *s)
{
	HAL_UART_Transmit(&huart2, (uint8_t *)s, strlen(s), 100);
}
static void dbg_uartf(const char *fmt, ...)
{
	char buf[192];

	va_list args;
	va_start(args, fmt);
	int n = vsnprintf(buf, sizeof(buf), fmt, args);
	va_end(args);

	if (n <= 0) {
		return;
	}

	if (n >= (int)sizeof(buf)) {
		n = sizeof(buf) - 1;
	}

	HAL_UART_Transmit(&huart2, (uint8_t *)buf, (uint16_t)n, 100);
}

// Wrappers
static void lora_delay_ms(uint32_t ms)
{
	osDelay(ms);
}

static uint32_t lora_get_tick_ms(void)
{
	uint32_t ticks = osKernelGetTickCount();
	uint32_t freq  = osKernelGetTickFreq();

	return (ticks * 1000U) / freq;
}

uint8_t init_lora_module() {

	// configure hardware interface
	memset(&lora_dev, 0, sizeof(lora_dev));

	lora_dev.hw.hspi = &hspi2;
	lora_dev.hw.nss_port = SPI1_CS2_GPIO_Port;
	lora_dev.hw.nss_pin = SPI1_CS2_Pin;
	lora_dev.hw.rst_port = SPI1_RST2_GPIO_Port;
	lora_dev.hw.rst_pin = SPI1_RST2_Pin;
	lora_dev.hw.irq_port = SPI1_EXTI2_GPIO_Port;
	lora_dev.hw.irq_pin = SPI1_EXTI2_Pin;
	lora_dev.hw.delay_ms = lora_delay_ms;
	lora_dev.hw.get_tick_ms = lora_get_tick_ms;

	/* Same radio config as TX */
	lora_dev.modem.bandwidth = BW_125KHZ;
	lora_dev.modem.coding_rate = CR_4_5;
	lora_dev.modem.implicit_hdr = 0;
	lora_dev.modem.spreading_factor = 7;
	lora_dev.modem.crc_on = 1;
	lora_dev.modem.symb_timeout = 0x3FF;
	lora_dev.modem.low_datarate_optimize = 0;
	lora_dev.modem.agc_auto_on = 1;

	lora_dev.packet.freq_hz = 868000000UL;
	lora_dev.packet.sync_word = 0x12;
	lora_dev.packet.preamble_len = 8;
	lora_dev.packet.payload_len = 0;
	lora_dev.packet.invert_iq = false;

	lora_dev.pa.pa_select = 1;
	lora_dev.pa.max_power = 7;
	lora_dev.pa.output_power = 10;

	lora_dev.ocp.ocp_on = 1;
	lora_dev.ocp.ocp_trim = 0x0B;

	lora_dev.lna.lna_gain = 1;
	lora_dev.lna.lna_boost_lf = 3;
	lora_dev.lna.lna_boost_hf = 3;

	lora_dev.async_tx = false;

	sx127x_status_t st = sx127x_dev_init(&lora_dev);
	if (st != SX127X_OK) {
		LOG_ERR("%s;st=%d", LORA_TASK_NAME, st);
		return 1;
	}

	return 0;
}

void lora_task_run() {
	LOG_TASK("started;name=%s", LORA_TASK_NAME);
	dbg_uart("LORA task start\r\n");

	if (init_lora_module() != 0) {
		LOG_ERR("source=%s;reason=init_failed", LORA_TASK_NAME);
		osThreadExit();
	}

	dbg_uart("LORA init ok\r\n");
	LOG_TASK("init_ok;%s", LORA_TASK_NAME);

	sx127x_status_t st = sx127x_radio_prepare_rx(&lora_dev.hw, SX127X_MODE_RXCONT);
	if (st != SX127X_OK) {

		char message[] = "Prepare RX failed!\n\r";
		size_t size = strlen(message);

		HAL_UART_Transmit(&huart2,(uint8_t *)message,size,100);

		LOG_ERR("source=%s;reason=failed_prepare_rx;st=%d;nss_pin=%d",
				LORA_TASK_NAME,
				st,
				lora_dev.hw.nss_pin);
		osThreadExit();
	}
	dbg_uart("LORA RX prepared\r\n");


	uint32_t rx_ok_count = 0;
	uint32_t heartbeat_count = 0;
	uint32_t estop_count = 0;
	uint32_t timeout_count = 0;
	uint32_t radio_err_count = 0;
	uint32_t deadman_timeout_count = 0;

	uint32_t parse_err_count[PARSE_ERR_BUCKETS] = {0};

	uint8_t last_bad_len = 0;
	uint8_t last_b0 = 0;
	uint8_t last_b1 = 0;
	uint8_t last_b2 = 0;
	uint8_t last_b3 = 0;
	uint8_t last_b4 = 0;
	uint8_t last_b5 = 0;
	uint8_t last_b6 = 0;

	sx127x_status_t last_radio_err = SX127X_OK;

	uint32_t now = lora_get_tick_ms();
	uint32_t last_log_ms = now;
	uint32_t last_deadman_ms = now;

	uint8_t deadman_latched = false;
	uint8_t estop_latched = false;

	while (1)
	{
		uint8_t buf[64];
		uint8_t len = 0;
		uint8_t type = 0;
		equitrace_lora_payload_t cmd = {0};

		st = sx127x_radio_receive_continuous(
				&lora_dev.hw,
				LORA_RX_TIMEOUT_MS,
				buf,
				&len);

		now = lora_get_tick_ms();

		uint32_t deadman_dt = now - last_deadman_ms;
		uint8_t deadman_alive =
				(!deadman_latched &&
						!estop_latched &&
						(deadman_dt <= LORA_DEADMAN_TIMEOUT_MS)) ? 1U : 0U;

		if (st == SX127X_OK)
		{
			rx_ok_count++;

			/*dbg_uartf("RX ok len=%u hdr=%02X %02X %02X %02X %02X %02X %02X\r\n",
					len,
					len > 0 ? buf[0] : 0,
							len > 1 ? buf[1] : 0,
									len > 2 ? buf[2] : 0,
											len > 3 ? buf[3] : 0,
													len > 4 ? buf[4] : 0,
															len > 5 ? buf[5] : 0,
																	len > 6 ? buf[6] : 0);*/

			equitrace_parse_result_t res =
					equitrace_unpack_lora_frame(buf, len, &type, &cmd);

			if (res == EQUITRACE_PARSE_OK)
			{
				/*dbg_uartf("PARSE ok type=%u flags=0x%02X cnt=%lu ts=%lu\r\n",
						type,
						cmd.flags,
						cmd.counter,
						cmd.timestamp_ms);*/

				switch (type)
				{
				case EQUITRACE_HEARTBEAT:
					heartbeat_count++;

					if ((cmd.flags & FLAG_DEAD_MAN_SWITCH) != 0U)
					{
						last_deadman_ms = now;
					}
					break;

				case EQUITRACE_E_STOP:
					estop_count++;
					estop_latched = 1;

					HAL_GPIO_WritePin(WL_E_STOP_GPIO_Port,
							WL_E_STOP_Pin,
							GPIO_PIN_RESET);

					dbg_uartf("ESTOP received counter=%lu\r\n", cmd.counter);
					break;

				default:
					break;
				}
			}
			else
			{
				uint32_t idx = (uint32_t)res;
				if (idx < PARSE_ERR_BUCKETS)
				{
					parse_err_count[idx]++;
				}

				last_bad_len = len;
				last_b0 = (len > 0U) ? buf[0] : 0U;
				last_b1 = (len > 1U) ? buf[1] : 0U;
				last_b2 = (len > 2U) ? buf[2] : 0U;
				last_b3 = (len > 3U) ? buf[3] : 0U;
				last_b4 = (len > 4U) ? buf[4] : 0U;
				last_b5 = (len > 5U) ? buf[5] : 0U;
				last_b6 = (len > 6U) ? buf[6] : 0U;

				dbg_uartf("PARSE fail res=%d len=%u hdr=%02X %02X %02X %02X %02X %02X %02X\r\n",
						res,
						len,
						last_b0,
						last_b1,
						last_b2,
						last_b3,
						last_b4,
						last_b5,
						last_b6);
			}
		}
		else if (st == SX127X_ERR_TIMEOUT)
		{
			timeout_count++;
		}
		else
		{
			radio_err_count++;
			last_radio_err = st;

			dbg_uartf("RX radio err st=%d\r\n", st);
		}

		if (!deadman_latched &&
				!estop_latched &&
				(now - last_deadman_ms) > LORA_DEADMAN_TIMEOUT_MS)
		{
			deadman_latched = 1;
			deadman_timeout_count++;

			/*HAL_GPIO_WritePin(WL_E_STOP_GPIO_Port,
					WL_E_STOP_Pin,
					GPIO_PIN_RESET);*/

			dbg_uartf("DEADMAN timeout dt=%lu wl=%u\r\n",
					deadman_dt,
					HAL_GPIO_ReadPin(WL_E_STOP_GPIO_Port, WL_E_STOP_Pin));
		}

		if ((now - last_log_ms) >= LORA_STATS_LOG_PERIOD_MS)
		{
			last_log_ms = now;

			dbg_uartf("STAT rx=%lu hb=%lu estop=%lu to=%lu rerr=%lu last_st=%d dto=%lu "
					"dm_alive=%u dm_dt=%lu dm_lat=%u estop_lat=%u wl=%u "
					"perr magic=%lu ver=%lu type=%lu plen=%lu flen=%lu crc=%lu "
					"last_bad_len=%u\r\n",
					rx_ok_count,
					heartbeat_count,
					estop_count,
					timeout_count,
					radio_err_count,
					last_radio_err,
					deadman_timeout_count,

					deadman_alive,
					deadman_dt,
					deadman_latched,
					estop_latched,
					HAL_GPIO_ReadPin(WL_E_STOP_GPIO_Port, WL_E_STOP_Pin),

					parse_err_count[EQUITRACE_PARSE_BAD_MAGIC],
					parse_err_count[EQUITRACE_PARSE_BAD_VERSION],
					parse_err_count[EQUITRACE_PARSE_BAD_TYPE],
					parse_err_count[EQUITRACE_PARSE_BAD_PAYLOAD_LEN],
					parse_err_count[EQUITRACE_PARSE_BAD_FRAME_LEN],
					parse_err_count[EQUITRACE_PARSE_BAD_CRC],
					last_bad_len);

			rx_ok_count = 0;
			heartbeat_count = 0;
			estop_count = 0;
			timeout_count = 0;
			radio_err_count = 0;
			deadman_timeout_count = 0;
			memset(parse_err_count, 0, sizeof(parse_err_count));
		}
	}
};
