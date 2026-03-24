#include "debug_log.h"
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

#if DEBUG_LOG_USE_USB_CDC
#include "usbd_cdc_if.h"
#endif

#if DEBUG_LOG_ENABLE

void debug_log_write(const char *level, const char *fmt, ...)
{
    char buffer[DEBUG_LOG_BUFFER_SIZE];
    int prefix_len;
    int msg_len;
    int total_len;

    va_list args;
    va_start(args, fmt);

    prefix_len = snprintf(buffer, sizeof(buffer), "[%s] ", level);
    if (prefix_len < 0 || prefix_len >= (int)sizeof(buffer)) {
        va_end(args);
        return;
    }

    msg_len = vsnprintf(&buffer[prefix_len], sizeof(buffer) - prefix_len, fmt, args);
    va_end(args);

    if (msg_len < 0) {
        return;
    }

    total_len = prefix_len + msg_len;

    if (total_len >= (int)sizeof(buffer)) {
        total_len = sizeof(buffer) - 1;
    }

    if (total_len + 2 < (int)sizeof(buffer)) {
        buffer[total_len++] = '\r';
        buffer[total_len++] = '\n';
        buffer[total_len] = '\0';
    }

#if DEBUG_LOG_USE_USB_CDC
    /*
        Would be actually better here to store the thing into a queue/Ringbuffer and then 
        have a dedicated usb tasks which just reads this buffer and transmits it via cdc; 
        but this could also then be made later on. 
    */
    (void)CDC_Transmit_FS((uint8_t *)buffer, (uint16_t)total_len);
#endif

#if DEBUG_LOG_USE_SWO
    // TODO: Verify if this would work; otherwise change it; 
    printf("%s", buffer);
#endif
}

#endif // DEBUG_LOG_ENABLE