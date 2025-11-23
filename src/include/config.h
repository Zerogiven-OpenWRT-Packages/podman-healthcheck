/**
 * @file config.h
 * @brief Configuration management for podman-healthcheck daemon
 * @author CSoellinger
 * @date 2025
 * @license Apache License v2
 */

#ifndef CONFIG_H
#define CONFIG_H

#include <stdbool.h>

/**
 * @brief Log levels
 */
typedef enum {
    LOG_LEVEL_ERROR = 0,
    LOG_LEVEL_WARN = 1,
    LOG_LEVEL_INFO = 2,
    LOG_LEVEL_DEBUG = 3
} log_level_t;

/**
 * @brief Daemon configuration structure
 */
typedef struct {
    char *socket_path;          // Podman API Unix socket path
    int discovery_interval;     // Container discovery interval (seconds)
    int loop_interval;          // Main loop minimum sleep interval (seconds)
    log_level_t log_level;      // Logging level
    bool enabled;               // Daemon enabled flag
} daemon_config_t;

/**
 * @brief Initialize configuration with default values
 *
 * @param config Configuration structure to initialize
 */
void config_init_defaults(daemon_config_t *config);

/**
 * @brief Load configuration from UCI
 *
 * Reads configuration from /etc/config/podman-healthcheck
 *
 * @param config Configuration structure to populate
 * @return 0 on success, -1 on failure
 */
int config_load_uci(daemon_config_t *config);

/**
 * @brief Apply environment variable overrides
 *
 * Environment variables override UCI config.
 * Supported variables:
 *   - PODMAN_SOCKET
 *   - DISCOVERY_INTERVAL
 *   - LOOP_INTERVAL
 *   - LOG_LEVEL (error/warn/info/debug)
 *
 * @param config Configuration structure to modify
 */
void config_apply_env(daemon_config_t *config);

/**
 * @brief Free configuration resources
 *
 * @param config Configuration structure to free
 */
void config_free(daemon_config_t *config);

/**
 * @brief Print configuration (for debugging)
 *
 * @param config Configuration to print
 */
void config_print(const daemon_config_t *config);

#endif /* CONFIG_H */
