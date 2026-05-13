#include "ina_task.h"
#include "cmsis_os2.h"
#include "debug_log.h"
#include "ina745birelr.h"
#include "main.h"
#include "stm32f4xx_hal_i2c.h"
#include "utils.h"
#include <stdint.h>


#define INA745_CURRENT_LSB_A      0.0012f     // 1.2 mA
#define INA745_VBUS_LSB_V         0.003125f   // 3.125 mV
#define INA745_TEMP_LSB_C         0.125f      // 125 m°C
#define INA745_PWR_LIMIT_LSB_W    0.06144f    // 61.44 mW

#define INA745_CURRENT_TO_REG(a)  ((uint16_t)((a) / INA745_CURRENT_LSB_A))
#define INA745_VOLT_TO_REG(v)     ((uint16_t)((v) / INA745_VBUS_LSB_V))
#define INA745_TEMP_TO_REG(c)     ((uint16_t)(((c) / INA745_TEMP_LSB_C)) << 4)
#define INA745_POWER_TO_REG(w)    ((uint16_t)((w) / INA745_PWR_LIMIT_LSB_W))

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

    // TODOCheck: Please adjust values to what makes sense 
    // Fault limits
    cfg.col = INA745_CURRENT_TO_REG(10.0f);   // Alert wenn Strom > 10 A
    cfg.cul = INA745_CURRENT_TO_REG(0.1f);    // Alert wenn Strom < 0.1 A

    cfg.bovl = INA745_VOLT_TO_REG(24.0f);     // Alert wenn Busspannung > 24 V
    cfg.buvl = INA745_VOLT_TO_REG(18.0f);     // Alert wenn Busspannung < 18 V

    cfg.temp_limit = INA745_TEMP_TO_REG(80.0f); // Alert wenn Chip > 80 °C
    cfg.pwr_limit  = INA745_POWER_TO_REG(200.0f); // Alert wenn Leistung > 200 W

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

        // TODO Check: Sensor dump for debug purposes, pls überprüefe öbis richtig verstande han aber denkes scho

        
        //Variable für dä dump weiss nöd öb die a dä richtige Stell sind aber glaubes scho sötted ja nume i dere funktion do si 
        uint16_t config_reg;
        uint16_t adc_config_reg;
        uint16_t diag_alert_reg;
        uint16_t col;
        uint16_t cul;
        uint16_t bovl;
        uint16_t buvl;
        uint16_t temp_limit;
        uint16_t pwr_limit;
        uint16_t manufacturer_id;

        if (i2c_read_reg16(&hi2c1, temp_addr[i], INA745BIRELR_CONFIG, &config_reg) != 0 ||
            i2c_read_reg16(&hi2c1, temp_addr[i], INA745BIRELR_ADC_CONFIG, &adc_config_reg) != 0 ||
            i2c_read_reg16(&hi2c1, temp_addr[i], INA745BIRELR_DIAG_ALRT, &diag_alert_reg) != 0 ||
            i2c_read_reg16(&hi2c1, temp_addr[i], INA745BIRELR_COL, &col) != 0 ||
            i2c_read_reg16(&hi2c1, temp_addr[i], INA745BIRELR_CUL, &cul) != 0 ||
            i2c_read_reg16(&hi2c1, temp_addr[i], INA745BIRELR_BOVL, &bovl) != 0 ||
            i2c_read_reg16(&hi2c1, temp_addr[i], INA745BIRELR_BUVL, &buvl) != 0 ||
            i2c_read_reg16(&hi2c1, temp_addr[i], INA745BIRELR_TEMP_LIMIT, &temp_limit) != 0 ||
            i2c_read_reg16(&hi2c1, temp_addr[i], INA745BIRELR_PWR_LIMIT, &pwr_limit) != 0 ||
            i2c_read_reg16(&hi2c1, temp_addr[i], INA745BIRELR_MANUFACTURER_ID, &manufacturer_id) != 0) {
            LOG_ERR("source=%s;reason=%s;addr=0x%02X",
                    INA_TASK_NAME, "sensor dump failed", temp_addr[i]);
        } else {
            LOG_TASK("source=%s;addr=0x%02X;who_am_i=0x%04X;"
                    "config=0x%04X;adc=0x%04X;diag=0x%04X;"
                    "col=0x%04X;cul=0x%04X;bovl=0x%04X;buvl=0x%04X;"
                    "temp_limit=0x%04X;pwr_limit=0x%04X;manuf=0x%04X",
                    INA_TASK_NAME, temp_addr[i], who_am_i,
                    config_reg, adc_config_reg, diag_alert_reg,
                    col, cul, bovl, buvl, temp_limit, pwr_limit,
                    manufacturer_id);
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

        // TODO Check: validate periodicity etc. pls aluege aber söt glaubs ok so si
        static uint32_t last_tick = 0;
        uint32_t current_tick = osKernelGetTickCount();
        
        if (last_tick != 0) {
            uint32_t elapsed_ms = (current_tick - last_tick) * osKernelGetTickFreq() / 1000;
            
            // Target is 100ms, allow ±10ms tolerance
            if (elapsed_ms < 90 || elapsed_ms > 110) {
                LOG_TASK("source=%s;warning=periodicity_drift;elapsed_ms=%lu;target=100ms",
                         INA_TASK_NAME, elapsed_ms);
            }
        }
        last_tick = current_tick;
        
        osDelay(100); // wait 100ms
    }
};