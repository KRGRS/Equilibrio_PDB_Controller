/**
 * @file usb_task.h
 * @author your name (you@domain.com)
 * @brief 
 * @version 0.1
 * @date 2026-03-25
 * 
 * @copyright Copyright (c) 2026
 * 
 */
 #ifndef USB_TASK_H
 #define USB_TASK_H

 #include <stdint.h>
 #include "cmsis_os2.h"

 #define MAX_BUFFER_SIZE 128

 typedef struct {
    uint8_t buffer[MAX_BUFFER_SIZE];
    uint16_t len; 
 } usb_queue_obj_t; 

 /**
  * @brief 
  * 
  */
 void usb_task_run(void *argument); 

 #endif // USB_TASK_H
