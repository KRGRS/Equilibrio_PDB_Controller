#include "ina_task.h"
#include "cmsis_os2.h"
#include "debug_log.h"
#include "ina745birelr.h"
#include "main.h"
#include "stm32f4xx_hal_i2c.h"
#include "utils.h"
#include <stdint.h>

extern I2C_HandleTypeDef hi2c1;
extern osMutexId_t i2c_mutex;
extern osMessageQueueId_t ina_queue;

uint8_t ina745birelr_init(uint8_t *temp_addr) {

    ina745birelr_cfg_t cfg;

    // gen config
    cfg.conf.rstacc = 0x01;  // reset accumulation register
    cfg.conf.convdly = 0x32; // 100ms wait time until first conversion

    // adc config
    cfg.adc_conf.mode = 0xF;   // continuous temperature, current, and bus voltage
    cfg.adc_conf.vbusct = 0x5; // 1052 uS
    cfg.adc_conf.vsenct = 0x5; // 1052 uS
    cfg.adc_conf.tct = 0x5;    // 1052 uS
    cfg.adc_conf.avg = 0x2;    // 16-samples get averaged

    // diag alert conf
    cfg.alert_conf.alatch = 0x1;    // Latched
    cfg.alert_conf.cnvr = 0x0;      // disables conversion ready flag on ALERT Pin
    cfg.alert_conf.slowalert = 0x1; // ALERT values on averaged values
    cfg.alert_conf.apol = 0x00;     // active-low, open-drain

    // TODO: Configure Sensor as we want it.
    cfg.col = 0x00;
    cfg.cul = 0x00;

    cfg.bovl = 0x00;
    cfg.buvl = 0x00;

    cfg.temp_limit = 0x00;
    cfg.pwr_limit = 0x00;

    // wait forever since the config must happen!
    if (osMutexAcquire(i2c_mutex, osWaitForever) != osOK) {
        LOG_ERR("source=%s;reason=%s", INA_TASK_NAME, "Mutex Acquisiton failed!");
        return 1;
    }

    for (uint8_t i = 0; i < NUM_OF_INA745BIRELR_SENSORS; i++) {

        uint16_t who_am_i;
        if (ina745birelr_who_am_i(&hi2c1, temp_addr[i], &who_am_i) != 0) {
            LOG_ERR("source=%s;reason=%s;addr=0x%02X", INA_TASK_NAME, "Version check failed!",
                    temp_addr);

            if (osMutexRelease(i2c_mutex) != osOK) {
                LOG_ERR("source=%s;reason=%s", INA_TASK_NAME, "Mutex release failed!");
                return 1;
            }

            return 1;
        }

        if (ina745birelr_config(&hi2c1, temp_addr[i], &cfg) != 0) {
            LOG_ERR("source=%s;reason=%s;addr=0x%02X", INA_TASK_NAME, "Config failed!", temp_addr);

            if (osMutexRelease(i2c_mutex) != osOK) {
                LOG_ERR("source=%s;reason=%s", INA_TASK_NAME, "Mutex release failed!");
                return 1;
            }

            return 1;
        }

        // TODO implement the sensor dump for the log;
    }

    if (osMutexRelease(i2c_mutex) != osOK) {
        LOG_ERR("source=%s;reason=%s", INA_TASK_NAME, "Mutex release failed!");
        return 1;
    }

    return 0;
};

void ina745birelr_task(void *arg) {

    LOG_TASK("started;name=%s", INA_TASK_NAME);

    uint8_t *tmp_addr = (uint8_t *)arg;
    uint8_t ret = ina745birelr_init(tmp_addr);

    if (ret != 0) {
        LOG_ERR("source=%s;reason=%s", INA_TASK_NAME, "Init failed!");
        return;
    }

    LOG_TASK("init_ok;name=%s", INA_TASK_NAME);

    uint16_t flags;
    float busvoltage[NUM_OF_INA745BIRELR_SENSORS], current[NUM_OF_INA745BIRELR_SENSORS],
        power[NUM_OF_INA745BIRELR_SENSORS];
    ina_queue_obj_t payload;
    while (1) {

        if (osMutexAcquire(i2c_mutex, osWaitForever) != osOK) {
            LOG_ERR("source=%s;reason=%s", INA_TASK_NAME, "Mutex Acquisiton failed!");
            return;
        }

        for (uint8_t i = 0; i < NUM_OF_INA745BIRELR_SENSORS; i++) {

            // read the flags to see if conversion finished
            if (i2c_read_reg16(&hi2c1, tmp_addr[i], INA745BIRELR_DIAG_ALRT, &flags) != 0) {
                LOG_ERR("source=%s;reason=%s;addr=0x%02X", INA_TASK_NAME, "diag_alert read failed!",
                        tmp_addr[i]);
                continue;
            }

            // check if the cnvrf flag is active
            if (flags & 0x1) {
                // read measurements
                if (ina745birelr_read_bus_voltage(&hi2c1, tmp_addr[i], busvoltage) != 0) {
                    LOG_ERR("source=%s;reason=%s;addr=0x%02X", INA_TASK_NAME,
                            "Voltage Bus reading failed!", tmp_addr[i]);
                }

                if (ina745birelr_read_current(&hi2c1, tmp_addr[i], current) != 0) {
                    LOG_ERR("source=%s;reason=%s;addr=0x%02X", INA_TASK_NAME,
                            "Current reading failed!", tmp_addr[i]);
                }

                if (ina745birelr_read_power(&hi2c1, tmp_addr[i], power) != 0) {
                    LOG_ERR("source=%s;reason=%s;addr=0x%02X", INA_TASK_NAME,
                            "Power reading failed!", tmp_addr[i]);
                }
            }
        }

        // Release mutex
        if (osMutexRelease(i2c_mutex) != osOK) {
            LOG_ERR("source=%s;reason=%s", INA_TASK_NAME, "Mutex release failed!");
            return;
        }

        for (uint8_t i = 0; i < NUM_OF_INA745BIRELR_SENSORS; i++) {
            // pack message
            payload.busvoltage = busvoltage[i];
            payload.current = current[i];
            payload.id = tmp_addr[i];
            payload.power = power[i];

            // put into queue;
            // TODO: Not in this task; messages only get pushed into the queue but nothing further
            // happens with them we need to think of some way for publishing it.
            if (osMessageQueuePut(ina_queue, &payload, 0U, 100) != osOK) {
                LOG_ERR("source=%s;reason=%s;addr=0x%02X", INA_TASK_NAME,
                        "Failed to put something into the queue!", tmp_addr[i]);
                continue;
            };
        }

        // TODO: validate periodicity etc.
        osDelay(100); // wait 100ms
    }
};