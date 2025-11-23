/**
 * @file config.c
 * @brief Configuration management implementation
 * @author CSoellinger
 * @date 2025
 * @license Apache License v2
 */

#include "include/config.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <uci.h>

#define DEFAULT_SOCKET_PATH "/run/podman/podman.sock"
#define DEFAULT_DISCOVERY_INTERVAL 30
#define DEFAULT_LOOP_INTERVAL 1
#define DEFAULT_LOG_LEVEL LOG_LEVEL_INFO

/* Initialize config with default values */
void config_init_defaults(daemon_config_t *config)
{
    if (!config) {
        return;
    }

    memset(config, 0, sizeof(daemon_config_t));

    config->socket_path = strdup(DEFAULT_SOCKET_PATH);
    config->discovery_interval = DEFAULT_DISCOVERY_INTERVAL;
    config->loop_interval = DEFAULT_LOOP_INTERVAL;
    config->log_level = DEFAULT_LOG_LEVEL;
    config->enabled = true;
}

/* Load configuration from UCI */
int config_load_uci(daemon_config_t *config)
{
    struct uci_context *ctx;
    struct uci_package *pkg = NULL;
    struct uci_element *e;
    const char *config_name = "podman-healthcheck";

    if (!config) {
        return -1;
    }

    // Initialize UCI context
    ctx = uci_alloc_context();
    if (!ctx) {
        fprintf(stderr, "ERROR: Failed to allocate UCI context\n");
        return -1;
    }

    // Load package
    if (uci_load(ctx, config_name, &pkg) != UCI_OK) {
        // Config file doesn't exist or is invalid - use defaults
        uci_free_context(ctx);
        return 0; // Not an error - just use defaults
    }

    // Iterate through sections
    uci_foreach_element(&pkg->sections, e)
    {
        struct uci_section *s = uci_to_section(e);

        // Look for the 'config' section
        if (strcmp(s->type, config_name) == 0) {
            struct uci_element *o;

            // Iterate through options
            uci_foreach_element(&s->options, o)
            {
                struct uci_option *opt = uci_to_option(o);
                const char *name = opt->e.name;

                if (opt->type != UCI_TYPE_STRING) {
                    continue;
                }

                const char *value = opt->v.string;

                // Parse options
                if (strcmp(name, "socket_path") == 0) {
                    free(config->socket_path);
                    config->socket_path = strdup(value);
                } else if (strcmp(name, "discovery_interval") == 0) {
                    config->discovery_interval = atoi(value);
                } else if (strcmp(name, "loop_interval") == 0) {
                    config->loop_interval = atoi(value);
                } else if (strcmp(name, "log_level") == 0) {
                    if (strcmp(value, "error") == 0) {
                        config->log_level = LOG_LEVEL_ERROR;
                    } else if (strcmp(value, "warn") == 0) {
                        config->log_level = LOG_LEVEL_WARN;
                    } else if (strcmp(value, "info") == 0) {
                        config->log_level = LOG_LEVEL_INFO;
                    } else if (strcmp(value, "debug") == 0) {
                        config->log_level = LOG_LEVEL_DEBUG;
                    }
                } else if (strcmp(name, "enabled") == 0) {
                    config->enabled = (strcmp(value, "1") == 0 || strcmp(value, "true") == 0);
                }
            }
        }
    }

    uci_unload(ctx, pkg);
    uci_free_context(ctx);
    return 0;
}

/* Apply environment variable overrides */
void config_apply_env(daemon_config_t *config)
{
    const char *env_val;

    if (!config) {
        return;
    }

    // PODMAN_SOCKET
    env_val = getenv("PODMAN_SOCKET");
    if (env_val) {
        free(config->socket_path);
        config->socket_path = strdup(env_val);
    }

    // DISCOVERY_INTERVAL
    env_val = getenv("DISCOVERY_INTERVAL");
    if (env_val) {
        config->discovery_interval = atoi(env_val);
    }

    // LOOP_INTERVAL
    env_val = getenv("LOOP_INTERVAL");
    if (env_val) {
        config->loop_interval = atoi(env_val);
    }

    // LOG_LEVEL
    env_val = getenv("LOG_LEVEL");
    if (env_val) {
        if (strcmp(env_val, "error") == 0) {
            config->log_level = LOG_LEVEL_ERROR;
        } else if (strcmp(env_val, "warn") == 0) {
            config->log_level = LOG_LEVEL_WARN;
        } else if (strcmp(env_val, "info") == 0) {
            config->log_level = LOG_LEVEL_INFO;
        } else if (strcmp(env_val, "debug") == 0) {
            config->log_level = LOG_LEVEL_DEBUG;
        }
    }
}

/* Free config resources */
void config_free(daemon_config_t *config)
{
    if (!config) {
        return;
    }

    free(config->socket_path);
    memset(config, 0, sizeof(daemon_config_t));
}

/* Print config to stdout */
void config_print(const daemon_config_t *config)
{
    if (!config) {
        return;
    }

    const char *log_level_str[] = {"error", "warn", "info", "debug"};

    printf("Configuration:\n");
    printf("  Enabled:             %s\n", config->enabled ? "yes" : "no");
    printf("  Socket Path:         %s\n", config->socket_path ? config->socket_path : "(null)");
    printf("  Discovery Interval:  %d seconds\n", config->discovery_interval);
    printf("  Loop Interval:       %d second(s)\n", config->loop_interval);
    printf("  Log Level:           %s\n", log_level_str[config->log_level]);
    printf("  (Log output handled by OpenWRT logd)\n");
}
