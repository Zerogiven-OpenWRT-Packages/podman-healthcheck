/**
 * @file container.c
 * @brief Container discovery and health check management implementation
 * @author CSoellinger
 * @date 2025
 * @license Apache License v2
 */

#include "include/container.h"
#include "include/http_client.h"
#include "include/json_parser.h"
#include "include/logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PODMAN_API_VERSION "/v5.0.0"

/* Helper to convert nanoseconds to seconds */
static int64_t ns_to_seconds(int64_t ns)
{
    return ns / 1000000000LL;
}

/* Parse health action string to enum */
static health_action_t parse_health_action(const char *action)
{
    if (!action) {
        return ACTION_NONE;
    }
    if (strcmp(action, "kill") == 0) {
        return ACTION_KILL;
    } else if (strcmp(action, "restart") == 0) {
        return ACTION_RESTART;
    } else if (strcmp(action, "stop") == 0) {
        return ACTION_STOP;
    }
    return ACTION_NONE;
}

/* Initialize empty container list */
void container_list_init(container_list_t *list)
{
    if (!list) {
        return;
    }
    list->head = NULL;
    list->count = 0;
}

/* Free container list and all containers */
void container_list_free(container_list_t *list)
{
    if (!list) {
        return;
    }

    container_node_t *node = list->head;
    while (node) {
        container_node_t *next = node->next;
        container_free(node->container);
        free(node);
        node = next;
    }

    list->head = NULL;
    list->count = 0;
}

/* Find container by ID, returns NULL if not found */
container_t *container_list_find(container_list_t *list, const char *id)
{
    if (!list || !id) {
        return NULL;
    }

    container_node_t *node = list->head;
    while (node) {
        if (node->container && node->container->id &&
            strcmp(node->container->id, id) == 0) {
            return node->container;
        }
        node = node->next;
    }
    return NULL;
}

/* Add container to list, returns 0 on success */
int container_list_add(container_list_t *list, container_t *container)
{
    if (!list || !container) {
        return -1;
    }

    container_node_t *node = malloc(sizeof(container_node_t));
    if (!node) {
        return -1;
    }

    node->container = container;
    node->next = list->head;
    list->head = node;
    list->count++;

    return 0;
}

/* Remove container from list by ID */
int container_list_remove(container_list_t *list, const char *id)
{
    if (!list || !id) {
        return -1;
    }

    container_node_t *prev = NULL;
    container_node_t *node = list->head;

    while (node) {
        if (node->container && node->container->id &&
            strcmp(node->container->id, id) == 0) {
            if (prev) {
                prev->next = node->next;
            } else {
                list->head = node->next;
            }
            container_free(node->container);
            free(node);
            list->count--;
            return 0;
        }
        prev = node;
        node = node->next;
    }

    return -1;
}

/* Create new container structure */
container_t *container_create(const char *id, const char *name)
{
    if (!id || !name) {
        return NULL;
    }

    container_t *container = calloc(1, sizeof(container_t));
    if (!container) {
        return NULL;
    }

    container->id = strdup(id);
    container->name = strdup(name);

    if (!container->id || !container->name) {
        container_free(container);
        return NULL;
    }

    return container;
}

/* Free container and its resources */
void container_free(container_t *container)
{
    if (!container) {
        return;
    }

    free(container->id);
    free(container->name);
    free(container->config.health_cmd);
    free(container->config.startup_cmd);
    free(container);
}

/**
 * @brief Parse health check configuration from container JSON
 *
 * @param config_obj JSON object containing health check config
 * @param config Health config structure to populate
 * @return true if container has health check, false otherwise
 */
static bool parse_health_config(json_object *config_obj, health_config_t *config)
{
    if (!config_obj || !config) {
        return false;
    }

    json_object *healthcheck = json_get_object(config_obj, "Healthcheck");
    if (!healthcheck) {
        return false;
    }

    /* Get health check command */
    json_object *test_array = json_get_array(healthcheck, "Test");
    if (!test_array || json_array_length(test_array) == 0) {
        return false;
    }

    /* Build command string from Test array */
    /* First element is typically "CMD" or "CMD-SHELL", skip it */
    size_t len = json_array_length(test_array);
    if (len <= 1) {
        return false;
    }

    /* Check first element */
    const char *first = json_object_get_string(json_object_array_get_idx(test_array, 0));
    size_t start_idx = 0;

    if (first && (strcmp(first, "CMD") == 0 || strcmp(first, "CMD-SHELL") == 0)) {
        start_idx = 1;
    }

    /* Calculate total command length */
    size_t total_len = 0;
    for (size_t i = start_idx; i < len; i++) {
        json_object *elem = json_object_array_get_idx(test_array, i);
        const char *str = json_object_get_string(elem);
        if (str) {
            total_len += strlen(str) + 1; /* +1 for space or null */
        }
    }

    if (total_len == 0) {
        return false;
    }

    config->health_cmd = malloc(total_len);
    if (!config->health_cmd) {
        return false;
    }

    config->health_cmd[0] = '\0';
    for (size_t i = start_idx; i < len; i++) {
        json_object *elem = json_object_array_get_idx(test_array, i);
        const char *str = json_object_get_string(elem);
        if (str) {
            if (i > start_idx) {
                strcat(config->health_cmd, " ");
            }
            strcat(config->health_cmd, str);
        }
    }

    /* Get timing parameters */
    config->health_interval = json_get_int64(healthcheck, "Interval", 30000000000LL);
    config->health_timeout = json_get_int64(healthcheck, "Timeout", 30000000000LL);
    config->health_retries = json_get_int(healthcheck, "Retries", 3);
    config->health_start_period = json_get_int64(healthcheck, "StartPeriod", 0);

    /* Get on-failure action (at Config level, not inside Healthcheck) */
    const char *on_failure = json_get_string(config_obj, "HealthcheckOnFailureAction", "none");
    config->health_on_failure = parse_health_action(on_failure);

    /* Get startup health check if present */
    const char *startup_cmd = json_get_string(healthcheck, "StartupHealthCmd", NULL);
    if (startup_cmd && strlen(startup_cmd) > 0) {
        config->startup_cmd = strdup(startup_cmd);
        config->startup_interval = json_get_int64(healthcheck, "StartupInterval", config->health_interval);
        config->startup_timeout = json_get_int64(healthcheck, "StartupTimeout", config->health_timeout);
        config->startup_retries = json_get_int(healthcheck, "StartupRetries", config->health_retries);
        config->startup_success = json_get_int(healthcheck, "StartupSuccess", 1);
    }

    return true;
}

/* Discover containers with health checks via Podman API */
int container_discover(const char *socket_path, container_list_t *list)
{
    if (!socket_path || !list) {
        return -1;
    }

    http_response_t response;
    int ret;
    int health_count = 0;

    /* Get list of running containers only */
    ret = http_get_unix(socket_path,
                        PODMAN_API_VERSION "/libpod/containers/json?all=false",
                        &response);
    if (ret != 0 || response.http_code != 200) {
        log_error("Failed to get container list (HTTP %ld)", response.http_code);
        return -1;
    }

    json_object *containers = json_parse_string(response.data);
    http_response_free(&response);

    if (!containers || !json_object_is_type(containers, json_type_array)) {
        log_error("Failed to parse container list JSON");
        if (containers) {
            json_object_put(containers);
        }
        return -1;
    }

    size_t container_count = json_array_length(containers);

    /* Track which containers we've seen */
    bool *seen = calloc(list->count + 1, sizeof(bool));
    char **seen_ids = calloc(list->count + 1, sizeof(char *));
    size_t seen_count = 0;

    /* Build list of current container IDs */
    container_node_t *node = list->head;
    while (node) {
        if (node->container && node->container->id) {
            seen_ids[seen_count++] = node->container->id;
        }
        node = node->next;
    }

    /* Process each container */
    for (size_t i = 0; i < container_count; i++) {
        json_object *container_json = json_object_array_get_idx(containers, i);
        if (!container_json) {
            continue;
        }

        const char *id = json_get_string(container_json, "Id", NULL);
        if (!id) {
            continue;
        }

        /* Check if we already have this container */
        container_t *existing = container_list_find(list, id);
        if (existing) {
            /* Mark as seen */
            for (size_t j = 0; j < seen_count; j++) {
                if (seen_ids[j] && strcmp(seen_ids[j], id) == 0) {
                    seen[j] = true;
                    break;
                }
            }
            if (existing->has_health_check) {
                health_count++;
            }
            continue;
        }

        /* Get container name and StartedAt from list */
        json_object *names_array = json_get_array(container_json, "Names");
        const char *name = "unknown";
        if (names_array && json_array_length(names_array) > 0) {
            json_object *name_obj = json_object_array_get_idx(names_array, 0);
            if (name_obj) {
                name = json_object_get_string(name_obj);
            }
        }

        /* Get StartedAt from list response (unix timestamp) */
        time_t started_at = (time_t)json_get_int64(container_json, "StartedAt", time(NULL));

        /* Get detailed container info for health check config */
        char endpoint[256];
        snprintf(endpoint, sizeof(endpoint),
                 PODMAN_API_VERSION "/libpod/containers/%s/json", id);

        ret = http_get_unix(socket_path, endpoint, &response);
        if (ret != 0 || response.http_code != 200) {
            log_warn("Failed to get details for container %s", name);
            continue;
        }

        json_object *details = json_parse_string(response.data);
        http_response_free(&response);

        if (!details) {
            log_warn("Failed to parse details for container %s", name);
            continue;
        }

        /* Check for health check configuration */
        json_object *config_obj = json_get_object(details, "Config");
        health_config_t health_config;
        memset(&health_config, 0, sizeof(health_config));

        bool has_health = parse_health_config(config_obj, &health_config);

        if (has_health) {
            /* Skip containers with disabled health check (interval=0) */
            if (health_config.health_interval == 0) {
                log_debug("Skipping container '%s' - health check disabled (interval=0)", name);
                free(health_config.health_cmd);
                free(health_config.startup_cmd);
                json_object_put(details);
                continue;
            }

            /* Create and add container */
            container_t *container = container_create(id, name);
            if (container) {
                container->config = health_config;
                container->has_health_check = true;
                container->phase = health_config.startup_cmd ?
                                   HEALTH_PHASE_STARTUP : HEALTH_PHASE_NORMAL;

                /* Use started time from list response */
                container->started_at = started_at;

                /* Schedule first check after start period */
                container->next_check = started_at + ns_to_seconds(container->config.health_start_period);

                /* If start period already passed, schedule for now */
                time_t now = time(NULL);
                if (container->next_check < now) {
                    container->next_check = now;
                }

                /* Initialize state tracking */
                container->was_healthy = true;
                container->action_triggered = false;

                container_list_add(list, container);
                health_count++;

                log_info("Discovered container '%s' with health check", name);
            } else {
                /* Free health config if container creation failed */
                free(health_config.health_cmd);
                free(health_config.startup_cmd);
            }
        }

        json_object_put(details);
    }

    /* Remove containers that no longer exist */
    for (size_t i = 0; i < seen_count; i++) {
        if (!seen[i] && seen_ids[i]) {
            container_t *removed = container_list_find(list, seen_ids[i]);
            if (removed) {
                log_info("Container '%s' no longer exists, removing", removed->name);
                container_list_remove(list, seen_ids[i]);
            }
        }
    }

    free(seen);
    free(seen_ids);
    json_object_put(containers);

    return health_count;
}
