/**
 * @file logger.c
 * @brief Logging wrapper implementation using OpenWRT's ulog
 * @author CSoellinger
 * @date 2025
 * @license Apache License v2
 */

#include "include/logger.h"

/* Initialize logger with ulog */
int logger_init(const daemon_config_t *config)
{
    if (!config) {
        return -1;
    }

    // Map our log level to ulog level
    int ulog_level;
    switch (config->log_level) {
    case LOG_LEVEL_ERROR:
        ulog_level = LOG_ERR;
        break;
    case LOG_LEVEL_WARN:
        ulog_level = LOG_WARNING;
        break;
    case LOG_LEVEL_INFO:
        ulog_level = LOG_INFO;
        break;
    case LOG_LEVEL_DEBUG:
        ulog_level = LOG_DEBUG;
        break;
    default:
        ulog_level = LOG_INFO;
        break;
    }

    // Initialize ulog
    // First param: channels (ULOG_KMSG | ULOG_SYSLOG | ULOG_STDIO)
    // For daemon use, we use ULOG_SYSLOG which integrates with logd
    ulog_open(ULOG_SYSLOG, ulog_level, "podman-healthcheck");

    return 0;
}

/* Cleanup logger */
void logger_cleanup(void)
{
    ulog_close();
}

/* Update log level */
void logger_set_level(log_level_t log_level)
{
    int ulog_level;
    switch (log_level) {
    case LOG_LEVEL_ERROR:
        ulog_level = LOG_ERR;
        break;
    case LOG_LEVEL_WARN:
        ulog_level = LOG_WARNING;
        break;
    case LOG_LEVEL_INFO:
        ulog_level = LOG_INFO;
        break;
    case LOG_LEVEL_DEBUG:
        ulog_level = LOG_DEBUG;
        break;
    default:
        ulog_level = LOG_INFO;
        break;
    }

    ulog_open(ULOG_SYSLOG, ulog_level, "podman-healthcheck");
}
