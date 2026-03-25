#include "temp_task.h"
#include "cmsis_os2.h"
#include "debug_log.h"
#include "main.h"
#include "tmp116naidrv.h"
#include <stdint.h>

// extern variables
extern I2C_HandleTypeDef hi2c1;
extern osMutexId_t i2c_mutex;
extern osMessageQueueId_t temp_queue;

uint8_t temp_task_init(uint8_t *tmp_addr)
{
    // set the config to standart params
    tmp116_naidrv_cfgr_t conf;

    conf.conversion_mode = 0x00; // continuos conversion
    conf.conversion_cycle_bit = 000;
    conf.conversion_averaging_mode = 0x10; // with this conversion cycle bit and averaging mode a
                                           // new reading should be available every 500ms
    conf.alert_select_bit = 0;             // ALERT pin reflects the status of the alert flags
    conf.alert_polarity_bit = 0;           // Alert active high
    conf.thermal_alert = 0;                // ALERT mode
    conf.high_limit = 0x2800;              // 80°C
    conf.low_limit = 0xF380;               // -25°C

    // take the mutex for init all the sensors;
    if (osMutexAcquire(i2c_mutex, 100) != osOK)
    {
        LOG_ERR("source=%s;reason=%s", TEMP_TASK_NAME, "Mutex Acquisiton failed!");
        return 1;
    }

    uint16_t reg;
    for (uint8_t i = 0; i < NUM_OF_TEMP_SENSORS; i++)
    {

        if (tmp116_naidrv_who_am_i(&hi2c1, tmp_addr[i], &reg) != 0)
        {
            LOG_ERR("source=%s;reason=%s;addr=0x%02X", TEMP_TASK_NAME, "Version Check failed!",
                    tmp_addr[i]);

            // return handle if error
            if (osMutexRelease(i2c_mutex) != osOK)
            {
                LOG_ERR("source=%s;reason=%s", TEMP_TASK_NAME, "Mutex release failed!");
                return 1;
            }
            return 1;
        }

        if (reg != 0x000)
        { // place holder value
            // LOG that I2C seems not to work:
            if (osMutexRelease(i2c_mutex) != osOK)
            {
                LOG_ERR("source=%s;reason=%s", TEMP_TASK_NAME, "Mutex release failed!");
                return 1;
            }
            return 1;
        }

        if (tmp116_naidrv_configure(&hi2c1, tmp_addr[i], &conf) != 0)
        {
            LOG_ERR("source=%s;reason=%s;addr=0x%02X", TEMP_TASK_NAME, "Config failed!",
                    tmp_addr[i]);

            // return handle if error
            if (osMutexRelease(i2c_mutex) != osOK)
            {
                LOG_ERR("source=%s;reason=%s", TEMP_TASK_NAME, "Mutex release failed!");
                return 1;
            }

            return 1;
        }
    }

    if (osMutexRelease(i2c_mutex) != osOK)
    {
        LOG_ERR("source=%s;reason=%s", TEMP_TASK_NAME, "Mutex release failed!");
        return 1;
    };

    return 0;
};

void temp_task_run(void *arg)
{
    LOG_TASK("started;name=%s", TEMP_TASK_NAME);

    uint8_t *tmp_addr = (uint8_t *)arg;

    // init the temp task
    uint8_t ret = temp_task_init(tmp_addr);

    if (ret != 0)
    {
        // if one temperature sensor fails at the moment
        // we just kill the task itself (could be made better);
        LOG_ERR("source=%s;reason=%s", TEMP_TASK_NAME, "Init failed!");
        return;
    }

    LOG_TASK("init_ok;name=%s", TEMP_TASK_NAME);

    uint16_t reg;
    float temp[3] = {0, 0, 0};
    temp_queue_obj_t payload;
    while (1)
    {

        if (osMutexAcquire(i2c_mutex, 100) != osOK)
        {
            LOG_ERR("source=%s;reason=%s", TEMP_TASK_NAME, "Mutex Acquisiton failed!");
            osDelay(100);
            continue;
        }

        for (uint8_t i = 0; i < NUM_OF_TEMP_SENSORS; i++)
        {

            // get the flags
            ret = tmp116_naidrv_read_config(&hi2c1, tmp_addr[i], &reg);

            // case 1: data ready flag => read the data and put it into the queue;
            if (reg & TMP116_DATA_READY_BIT)
            {
                ret = tmp116_naidrv_read_temp(&hi2c1, tmp_addr[i], &temp[i]);

                if (ret != 0)
                {
                    LOG_ERR("source=%s;reason=%s;addr=0x%02X", TEMP_TASK_NAME,
                            "Failed Temperature read!", tmp_addr[i]);
                    continue;
                }
            }
        }

        if (osMutexRelease(i2c_mutex) != osOK)
        {
            LOG_ERR("source=%s;reason=%s", TEMP_TASK_NAME, "Mutex release failed!");
            osDelay(100);
            continue;
        }

        // put the data into the queue;
        for (uint8_t i = 0; i < NUM_OF_TEMP_SENSORS; i++)
        {

            payload.id = tmp_addr[i];
            payload.temperature = temp[i];

            if (osMessageQueuePut(temp_queue, &payload, 0U, 100) != osOK)
            {
                LOG_ERR("source=%s;reason=%s;addr=0x%02X", TEMP_TASK_NAME,
                        "Failed to insert queue!", tmp_addr[i]);
                continue;
            }
        };

        osDelay(100); // wait for 100ms
    };
};