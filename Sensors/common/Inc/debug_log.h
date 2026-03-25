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

void debug_log_write(const char *level, const char *fmt, ...);

#if DEBUG_LOG_LEVEL >= DEBUG_LOG_LEVEL_ERROR
#define LOG_ERR(...) debug_log_write("ERR", __VA_ARGS__)
#else
#define LOG_ERR(...) ((void)0)
#endif

#if DEBUG_LOG_LEVEL >= DEBUG_LOG_LEVEL_WARN
#define LOG_SYS(...) debug_log_write("SYS;", __VA_ARGS__)
#define LOG_TASK(...) debug_log_write("TASK;", __VA_ARGS__)
#define LOG_SENSOR(...) debug_log_write("SENSOR;", __VA_ARGS__)
#else
#define LOG_SYS(...) ((void)0)
#define LOG_TASK(...) ((void)0)
#define LOG_SENSOR(...) ((void)0)
#endif

#if DEBUG_LOG_LEVEL >= DEBUG_LOG_LEVEL_INFO
#define LOG_CFG(...) debug_log_write("CFG;", __VA_ARGS__)
#define LOG_MEAS(...) debug_log_write("MEAS;", __VA_ARGS__)
#else
#define LOG_CFG(...) ((void)0)
#define LOG_MEAS(...) ((void)0)
#endif

#if DEBUG_LOG_LEVEL >= DEBUG_LOG_LEVEL_DEBUG
#define LOG_HR(...) debug_log_write("LOG;msg=", __VA_ARGS__) // human readable logs
#else
#define LOG_HR(...) ((void)0)
#endif

#endif // DEBUG_LOG_H