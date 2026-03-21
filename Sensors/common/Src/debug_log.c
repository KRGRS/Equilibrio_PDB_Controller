#include "debug_log.h"
#include "debug_log_cfg.h"
#include "main.h"
#include <stdio.h>
#include <stdarg.h>

#if DEBUG_LOG_ENABLE 

extern PCD_HandleTypeDef hpcd_USB_FS;

void debug_log_write(const char *level, const char *fmt, ...){
    va_list args; 
    va_start(args, fmt); 

    char buffer[DEBUG_LOG_BUFFER_SIZE]; 
    int len = snprintf(buffer, sizeof(buffer), "[%s] ", level); 
    if(len > 0 && len < sizeof(buffer)){
        vsnprintf(&buffer[len], sizeof(buffer) - len, fmt, args); 
    }

    #if DEBUG_LOG_USE_USB_CDC

    #endif 

    #if DEBUG_LOG_USE_SWO
        // TODO throughouly 
        printf("Hello World!\r\n"); 
    #endif 



    va_end(args); 
}

#endif // DEBUG_LOG_ENABLE 