#include "lora_task.h"
#include "cmsis_os2.h"
#include "debug_log.h"
#include "main.h"
#include "sx127x_hw.h"
#include "sx127x_mod.h"
#include "sx127x_radio.h"
#include <string.h>

extern SPI_HandleTypeDef hspi1;
extern osEventFlagsId_t system_event_flags;

static sx127x_dev_t lora_dev;

uint8_t init_lora_module() {
    // configure hardware interface
    memset(&lora_dev, 0, sizeof(lora_dev));
    /* lora_dev.hw.hspi = &hspi1;
    lora_dev.hw.nss_port = 0; 
    lora_dev.hw.nss_pin = 0;
    lora_dev.hw.rst_port = 0;
    lora_dev.hw.rst_pin = 0;
    lora_dev.hw.irq_port = 0;
    lora_dev.hw.irq_pin = 0; */

    // TODO Check: adjust with the new Layout, Apasst uf die pins im jetztige Layout, hoff es stimmt so scho
    //lora_dev.hw.nss_port = CS1_GPIO_Port;      // GPIOA
    //lora_dev.hw.nss_pin = CS1_Pin;             // GPIO_PIN_2
    //lora_dev.hw.rst_port = RST1_GPIO_Port;     // GPIOA
    //lora_dev.hw.rst_pin = RST1_Pin;            // GPIO_PIN_0
    //lora_dev.hw.irq_port = EXTI1_GPIO_Port;    // GPIOA
    //lora_dev.hw.irq_pin = EXTI1_Pin;           // GPIO_PIN_1

    // simple defaults
    lora_dev.packet.freq_hz = 868000000UL;
    lora_dev.packet.sync_word = 0x34;
    lora_dev.packet.preamble_len = 8;
    lora_dev.modem.bandwidth = BW_125KHZ;
    lora_dev.modem.coding_rate = CR_4_5;
    lora_dev.modem.implicit_hdr = 0;
    lora_dev.modem.spreading_factor = 7;
    lora_dev.modem.crc_on = 1;
    lora_dev.modem.symb_timeout = 0x3FF;
    lora_dev.modem.low_datarate_optimize = 0;
    lora_dev.modem.agc_auto_on = 1;
    lora_dev.pa.pa_select = 1;
    lora_dev.pa.max_power = 0;
    lora_dev.pa.output_power = 8;
    lora_dev.ocp.ocp_on = 1;
    lora_dev.ocp.ocp_trim = 0x1B;
    lora_dev.lna.lna_gain = 0; // auto
    lora_dev.async_tx = false;

    sx127x_status_t st = sx127x_dev_init(&lora_dev);
    if (st != SX127X_OK) {
        LOG_ERR("source=%s;reason=%s", LORA_TASK_NAME, "Failed init!");
        return 1;
    }

    sx127x_dumpRegisters(&lora_dev.hw);

    return 0;
}

void lora_task_run() {
    LOG_TASK("started;name=%s", LORA_TASK_NAME);

    if (init_lora_module() != 0) {
        LOG_ERR("source=%s;reason=%s", INA_TASK_NAME);
        return;
    }

    LOG_TASK("init_ok;name=%s", LORA_TASK_NAME);

    sx127x_status_t st = sx127x_radio_prepare_rx(&lora_dev.hw, SX127X_MODE_RXCONT);
    if (st != SX127X_OK) {
        LOG_ERR("source=%s;reason=%s;addr=%d", LORA_TASK_NAME, "failed_prepare_rx",
                lora_dev.hw.nss_pin);
        return;
    }

    uint8_t buf[64];
    uint8_t len = 0;
    uint8_t missed_tries = 0;
    while (1) {
        len = 0;
        st = sx127x_radio_receive_continuous(&lora_dev.hw, 1000, buf, &len);

        if (st == SX127X_OK) {
            // LOG_HR("LORA RX ok len=%u", len);

            if (len < sizeof(buf)) {
                buf[len] = '\0';
                LOG_HR("LORA RX msg: %s", (char *)buf);
            }
        } else if (st == SX127X_ERR_TIMEOUT) {

            if (++missed_tries >= 3) {
                if (osEventFlagsSet(system_event_flags, FLAG_DEAD_MAN_SWITCH | FLAG_ESTOP) == 0) {
                    LOG_ERR("source=%s;reason=%d", LORA_TASK_NAME,
                            "Could not set the Event Flags!");
                }

                missed_tries = 0;
            }

        } else {
            LOG_ERR("source=%s;reason=%d", LORA_TASK_NAME, st);
        }
        // TODO unclear: Scheduling misses completely. Muss dieser fall abgefangen werden oder ist es ein fehler der korrigiert werden muss?
        
    }
};
