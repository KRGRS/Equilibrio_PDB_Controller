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
#define LOG_ERROR(...) debug_log_write("ERROR", __VA_ARGS__)
#else
#define LOG_ERROR(...) ((void)0)
#endif

#if DEBUG_LOG_LEVEL >= DEBUG_LOG_LEVEL_WARN
#define LOG_WARN(...) debug_log_write("WARN", __VA_ARGS__)
#else
#define LOG_WARN(...) ((void)0)
#endif

#if DEBUG_LOG_LEVEL >= DEBUG_LOG_LEVEL_INFO
#define LOG_INFO(...) debug_log_write("INFO", __VA_ARGS__)
#else
#define LOG_INFO(...) ((void)0)
#endif

#if DEBUG_LOG_LEVEL >= DEBUG_LOG_LEVEL_DEBUG
#define LOG_DEBUG(...) debug_log_write("DEBUG", __VA_ARGS__)
#else
#define LOG_DEBUG(...) ((void)0)
#endif

#endif // DEBUG_LOG_H