/*
 * message_task.h
 *
 *  Created on: 18.05.2026
 *      Author: pasci
 */

#ifndef EQUILIBRIO_PDB_CONTROLLER_TASKS_INC_MESSAGE_TASK_H_
#define EQUILIBRIO_PDB_CONTROLLER_TASKS_INC_MESSAGE_TASK_H_

#include "usb_task.h"
#include "cmsis_os2.h"
#include "debug_log.h"
#include "main.h"
#include "string.h"

uint8_t message_task_init();

void message_task_run(void *argument);


#endif /* EQUILIBRIO_PDB_CONTROLLER_TASKS_INC_MESSAGE_TASK_H_ */
