#include "cmsis_os2.h"
#include "main.h"
#include "temp_task.h"
#include "tmp116naidrv.h"
#include <stdint.h>

// extern variables 
extern I2C_HandleTypeDef hi2c1;
extern osMutexId_t i2c_mutex; 

uint8_t temp_task_init(uint8_t* tmp_addr){
    // set the config to standart params 
    tmp116_naidrv_cfgr_t conf;
    
    conf.conversion_mode = 0x00; // continuos conversion 
    conf.conversion_cycle_bit = 000;
    conf.conversion_averaging_mode = 0x10; // with this conversion cycle bit and averaging mode a new reading should be available every 500ms 
    conf.alert_select_bit = 0; // ALERT pin reflects the status of the alert flags  
    conf.alert_polarity_bit = 0; // Alert active high   
    conf.thermal_alert = 0; // ALERT mode 
    conf.high_limit = 0x2800; // 80°C 
    conf.low_limit = 0xF380; // -25°C  

    // take the mutex for init all the sensors; 
    if(osMutexAcquire(i2c_mutex, 100) != osOK){
        return 1; 
    }

    for(uint8_t i = 0; i < NUM_OF_TEMP_SENSORS; i++){
        if(tmp116_naidrv_configure(&hi2c1, tmp_addr[i], &conf) != 0){
        
            // return handle if error 
            if(osMutexRelease(i2c_mutex)!= osOK){
                return 1; 
            }
            
            return 1; 
        }
    }

    // here we could add some logging functionality 
    // TODO 

    if(osMutexRelease(i2c_mutex)!= osOK){
        return 1; 
    }; 

    return 0; 
}; 

void temp_task_run(void* arg){

    uint8_t* tmp_addr = (uint8_t *) arg; 

    // init the temp task 
    temp_task_init(tmp_addr); 

    while(1){



        osDelay(100); // wait for 100ms 
    }; 

}; 