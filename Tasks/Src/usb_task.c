#include "usb_task.h"
#include "cmsis_os2.h"
#include "debug_log.h"
#include "main.h"
#include "usb_device.h"
#include "usbd_cdc_if.h"

osMessageQueueId_t usb_queue;
osMessageQueueId_t usb_rx_queue;
extern osEventFlagsId_t system_event_flags;

uint8_t usb_task_init() {

    usb_queue = osMessageQueueNew(100, sizeof(usb_queue_obj_t), NULL);

    if (usb_queue == NULL) {
        LOG_ERR("source=%s;reason=%s", USB_TASK_NAME, "Could not create Queue!");
        return 1;
    }

    usb_rx_queue = osMessageQueueNew(100, sizeof(usb_queue_obj_t), NULL);

    if (usb_rx_queue == NULL) {
        LOG_ERR("source=%s;reason=%s", USB_TASK_NAME, "Could not create RX_queue!");
        return 1;
    }

    return 0;
};

// Removed the logs from the while loop to remove the infinite loop this could cause;
void usb_task_run(void *argument) {
    LOG_TASK("started;name=%s", USB_TASK_NAME);

    if (usb_task_init() != 0) {
        LOG_ERR("source=%s;reason=%s", USB_TASK_NAME, "init failed!");
        return;
    };

    LOG_TASK("init_ok;name=%s", USB_TASK_NAME);

    usb_queue_obj_t payload;
    usb_queue_obj_t rx_payload;
    while (1) {

        // TX
        if (osMessageQueueGet(usb_queue, (void *)&payload, NULL, 0) == osOK) {
            if (CDC_Transmit_FS((uint8_t *)payload.buffer, payload.len) != USBD_OK) {
                // TODO: What do we do if USB-Fails? (bzw. UART in the next gen)
                // LOG_ERR("source=%s;reason=%s", USB_TASK_NAME, "cdc_transmit_failed");
            }
        }

        // RX
        if (osMessageQueueGet(usb_rx_queue, &rx_payload, NULL, 0) == osOK) {

            // TODO: we could improve this here, to make the system runtime configurable here; not
            // necessary in my opinion

            // typical structure here:
            // CMD;power;action=pchg_on/off\n
            // CMD;power;action=main_on/off\n
            // CMD;power;action=dchg_on/off\n
            // parse this structure; + 23

            if (rx_payload.len < 24) {
                continue;
            }

            if (rx_payload.buffer[0] != 'C' || rx_payload.buffer[1] != 'M' ||
                rx_payload.buffer[2] != 'D' || rx_payload.buffer[3] != ';') {
                continue;
            }

            // now we assume for that prototype and without further complicating stuff, that
            // everything will be as defined above; the same length and good enough for a very
            // simple parser
            if (rx_payload.buffer[17] == 'p') {

                if (rx_payload.buffer[23] == 'n') {
                    osEventFlagsSet(system_event_flags, FLAG_PRECHARGE_REQUEST);
                } else {
                    osEventFlagsClear(system_event_flags, FLAG_PRECHARGE_REQUEST);
                };

            } else if (rx_payload.buffer[17] == 'm') {

                if (rx_payload.buffer[23] == 'n') {
                    osEventFlagsSet(system_event_flags, FLAG_MOTOR_ENABLE);
                } else {
                    osEventFlagsClear(system_event_flags, FLAG_MOTOR_ENABLE);
                };

            } else if (rx_payload.buffer[17] == 'd') {

                if (rx_payload.buffer[23] == 'n') {
                    osEventFlagsSet(system_event_flags, FLAG_DISCHARGE);
                } else {
                    osEventFlagsClear(system_event_flags, FLAG_DISCHARGE);
                };

            } else {
                continue;
            }
        }

        // TODO: Scheduling
        osDelay(1);
    };
};