/**
 * @file temp_task.h
 * @author your name (you@domain.com)
 * @brief 
 * @version 0.1
 * @date 2026-03-20
 * 
 * @copyright Copyright (c) 2026
 * 
 */

 #ifndef TEMP_TASK_H
 #define TEMP_TASK_H 

 #include <stdint.h>

 #define NUM_OF_TEMP_SENSORS 1

 typedef struct {
    uint8_t id;
    float temperature; 
 } temp_queue_obj_t; 

 /**
  * @brief 
  * 
  */
 uint8_t temp_task_init();
 
 /**
  * @brief 
  * 
  */
 void temp_task_run(); 

 #endif //TEMP_TASK_H
