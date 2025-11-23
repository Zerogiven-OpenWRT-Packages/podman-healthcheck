/**
 * @file logger.h
 * @brief Logging wrapper using OpenWRT's ulog
 * @author CSoellinger
 * @date 2025
 * @license Apache License v2
 */

#ifndef LOGGER_H
#define LOGGER_H

#include "config.h"
#include <libubox/ulog.h>

/**
 * @brief Initialize logging system
 *
 * Sets up ulog with configured log level.
 * OpenWRT's logd handles actual output destinations.
 *
 * @param config Configuration with log level
 * @return 0 on success, -1 on failure
 */
int logger_init(const daemon_config_t *config);

/**
 * @brief Cleanup logging system
 */
void logger_cleanup(void);

/**
 * @brief Update log level
 *
 * @param log_level New log level
 */
void logger_set_level(log_level_t log_level);

/**
 * @brief Log error message
 */
#define log_error(...) ULOG_ERR(__VA_ARGS__)

/**
 * @brief Log warning message
 */
#define log_warn(...) ULOG_WARN(__VA_ARGS__)

/**
 * @brief Log info message
 */
#define log_info(...) ULOG_INFO(__VA_ARGS__)

/**
 * @brief Log debug message
 */
#define log_debug(...) ULOG_NOTE(__VA_ARGS__)

#endif /* LOGGER_H */
