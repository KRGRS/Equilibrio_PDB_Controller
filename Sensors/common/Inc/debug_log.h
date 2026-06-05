/**
 * @file debug_log.h
 * @author your name (you@domain.com)
 * @brief 
 * @version 0.1
 * @date 2026-03-21
 * 
 * @copyright Copyright (c) 2026
 * 
 */
#ifndef DEBUG_LOG_H
#define DEBUG_LOG_H

#include "debug_log_cfg.h"
#include "equitrace.h"

void debug_log_write(const equitrace_type_t level, const char *fmt, ...);
int debug_log_send_tband_snapshot(const uint8_t *data, size_t len, uint8_t session_id);

/* Suspend normal log output when true */
extern volatile int debug_log_suspended;

#include <stdint.h>

typedef struct {
	uint32_t dma_dropped_logs;
	uint32_t dma_failed_starts;
	uint32_t dma_transmitted_frames;
	uint32_t uart_error_count;
	uint32_t dma_queue_high_water;
} debug_log_stats_t;

// Fill provided stats struct; returns 0 on success
int debug_log_get_stats(debug_log_stats_t *out);
#if DEBUG_LOG_LEVEL >= DEBUG_LOG_LEVEL_ERROR
#define LOG_ERR(...) debug_log_write(EQUITRACE_ERROR, __VA_ARGS__)
#else
#define LOG_ERR(...) ((void)0)
#endif

#if DEBUG_LOG_LEVEL >= DEBUG_LOG_LEVEL_WARN
#define LOG_TASK(...) debug_log_write(EQUITRACE_TASK_UPDATE, __VA_ARGS__)
#else
#define LOG_SYS(...) ((void)0)
#define LOG_TASK(...) ((void)0)
#define LOG_SENSOR(...) ((void)0)
#endif

#if DEBUG_LOG_LEVEL >= DEBUG_LOG_LEVEL_INFO
#define LOG_CFG(...) debug_log_write(EQUITRACE_CONFIG_SENS, __VA_ARGS__)
#else
#define LOG_CFG(...) ((void)0)
#define LOG_MEAS(...) ((void)0)
#endif

#if DEBUG_LOG_LEVEL >= DEBUG_LOG_LEVEL_DEBUG
#define LOG_HR(...) debug_log_write(EQUITRACE_HUMAN_READABLE, __VA_ARGS__) // human readable logs
#else
#define LOG_HR(...) ((void)0)
#endif

#endif // DEBUG_LOG_H
