/*
 * message_task.c
 *
 *  Created on: 18.05.2026
 *      Author: pasci
 */
#include "message_task.h"
#include "debug_log.h"
#include "ina_task.h"
#include "temp_task.h"

extern osMessageQueueId_t ina_queue;
extern osMessageQueueId_t temp_queue;

uint8_t message_task_init(){
	if(ina_queue == NULL){
		LOG_ERR("source=%s;reason=%s", MESSAGE_TASK_NAME, "Ina Queue not existent!");
		return 1;
	}

	if(temp_queue == NULL){
		LOG_ERR("source=%s;reason=%s", MESSAGE_TASK_NAME, "Temp Queue not existent!");
		return 1;
	}

	return 0;
};

void message_task_run(void *argument){
	LOG_TASK("started;name=%s", MESSAGE_TASK_NAME);

	if(message_task_init() != 0){
		LOG_ERR("source=%s;reason=%s", MESSAGE_TASK_NAME, "Init failed!");
		osThreadExit();
	};

	ina_queue_obj_t ina_payload;
	temp_queue_obj_t temp_payload;

	while(1){

		// get the ina data otherwise we'll skip it
		while (osMessageQueueGet(ina_queue, (void *)&ina_payload, NULL, 0) == osOK) {

			// Unfortunately we have to convert it back to int32 so that we can log them right.
			int32_t bus_mV = (int32_t)(ina_payload.busvoltage * 1000.0f);
			int32_t cur_mA = (int32_t)(ina_payload.current * 1000.0f);
			int32_t pwr_mW = (int32_t)(ina_payload.power * 1000.0f);

			LOG_MEAS("ina;id=%u;bus_mV=%ld;current_mA=%ld;power_mW=%ld",
					ina_payload.id,
					bus_mV,
					cur_mA,
					pwr_mW);
		};

		// get the temp data;
		while (osMessageQueueGet(temp_queue, (void *)&temp_payload, NULL, 0) == osOK) {

			// same as above;
			int32_t temp_c_x100 = (int32_t)(temp_payload.temperature * 100.0f);

			LOG_MEAS("temp;id=%u;temperature_c_x100=%ld",
					temp_payload.id,
					temp_c_x100);
		};


		osDelay(10);
	}

	// we should never be here;
	return;
}
