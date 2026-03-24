/**
 * @file ina_task.h
 * @author your name (you@domain.com)
 * @brief 
 * @version 0.1
 * @date 2026-03-24
 * 
 * @copyright Copyright (c) 2026
 * 
 */
 #ifndef INA_TASK_H
 #define INA_TASK_H 

 #define NUM_OF_INA745BIRELR_SENSORS 2

 typedef struct {
    uint8_t id; 
    float busvoltage; 
    float current; 
    float power; 
 } ina_queue_obj_t; 

 /**
  * @brief 
  * 
  * @param temp_addr 
  * @return uint8_t 
  */
 uint8_t ina745birelr_init(uint8_t *temp_addr); 

 /**
  * @brief 
  * 
  * @param arg 
  */
 void ina745birelr_task(void *arg); 

 #endif // INA_TASK_H