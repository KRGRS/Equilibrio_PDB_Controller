/**
 * @file debug_log_cfg.h
 * @author your name (you@domain.com)
 * @brief 
 * @version 0.1
 * @date 2026-03-21
 * 
 * @copyright Copyright (c) 2026
 * 
 */
#ifndef DEBUG_LOG_CFG_H
#define DEBUG_LOG_CFG_H

// Global enable
#define DEBUG_LOG_ENABLE 1

// Log levels
#define DEBUG_LOG_LEVEL_NONE   0
#define DEBUG_LOG_LEVEL_ERROR  1
#define DEBUG_LOG_LEVEL_WARN   2
#define DEBUG_LOG_LEVEL_INFO   3
#define DEBUG_LOG_LEVEL_DEBUG  4

#if DEBUG_LOG_ENABLE

// Set active log level
#define DEBUG_LOG_LEVEL DEBUG_LOG_LEVEL_DEBUG

// Backend selection
// Backend selection (only one should be enabled at a time)
#define DEBUG_LOG_USE_USB_CDC 0
#define DEBUG_LOG_USE_SWO     1
// Semihosting (no extra target pin required; works via the debug probe)
#define DEBUG_LOG_USE_SEMIHOST 1

// buffer size 
#define DEBUG_LOG_BUFFER_SIZE 128

// additional configs 
#define DEBUG_LOG_USE_TIMESTAMP 0
#define DEBUG_LOG_USE_FILELINE 0

#else
// If logging disabled

#define DEBUG_LOG_LEVEL DEBUG_LOG_LEVEL_NONE

#endif

#endif // DEBUG_LOG_CFG_H