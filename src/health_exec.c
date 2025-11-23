/**
 * @file health_exec.c
 * @brief Health check execution via Podman API
 * @author CSoellinger
 * @date 2025
 * @license Apache License v2
 */

#include "include/health_exec.h"
#include "include/http_client.h"
#include "include/json_parser.h"
#include "include/logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PODMAN_API_VERSION "/v5.0.0"

/* Execute health check via Podman API and update container state */
health_result_t health_exec_check(const char *socket_path,
                                  container_t *container,
                                  char *output,
                                  size_t output_size)
{
    http_response_t response;
    char endpoint[512];
    int ret;

    if (!socket_path || !container || !container->has_health_check) {
        return HEALTH_RESULT_FAILURE;
    }

    /* Step 1: Run health check via API */
    snprintf(endpoint, sizeof(endpoint),
             PODMAN_API_VERSION "/libpod/containers/%s/healthcheck",
             container->id);

    ret = http_get_unix(socket_path, endpoint, &response);
    if (ret != 0 || response.http_code != 200) {
        log_error("Failed to run health check for '%s' (HTTP %ld)",
                  container->name, response.http_code);
        http_response_free(&response);
        return HEALTH_RESULT_FAILURE;
    }
    http_response_free(&response);

    /* Step 2: Get actual health state from container inspect */
    snprintf(endpoint, sizeof(endpoint),
             PODMAN_API_VERSION "/libpod/containers/%s/json",
             container->id);

    ret = http_get_unix(socket_path, endpoint, &response);
    if (ret != 0 || response.http_code != 200) {
        log_error("Failed to get container state for '%s' (HTTP %ld)",
                  container->name, response.http_code);
        http_response_free(&response);
        return HEALTH_RESULT_FAILURE;
    }

    json_object *container_json = json_parse_string(response.data);
    http_response_free(&response);

    if (!container_json) {
        log_error("Failed to parse container JSON for '%s'", container->name);
        return HEALTH_RESULT_FAILURE;
    }

    /* Get State.Health */
    json_object *state = json_get_object(container_json, "State");
    json_object *health = state ? json_get_object(state, "Health") : NULL;

    if (!health) {
        log_error("No health state for '%s'", container->name);
        json_object_put(container_json);
        return HEALTH_RESULT_FAILURE;
    }

    /* Get status and failing streak */
    const char *status = json_get_string(health, "Status", "unknown");
    int failing_streak = json_get_int(health, "FailingStreak", 0);

    /* Get last log entry for output */
    if (output && output_size > 0) {
        output[0] = '\0';
        json_object *log_array = json_get_array(health, "Log");
        if (log_array) {
            size_t log_len = json_array_length(log_array);
            if (log_len > 0) {
                json_object *last_log = json_object_array_get_idx(log_array, log_len - 1);
                if (last_log) {
                    const char *log_output = json_get_string(last_log, "Output", "");
                    strncpy(output, log_output, output_size - 1);
                    output[output_size - 1] = '\0';
                    /* Trim trailing newline */
                    size_t len = strlen(output);
                    while (len > 0 && (output[len-1] == '\n' || output[len-1] == '\r')) {
                        output[--len] = '\0';
                    }
                }
            }
        }
    }

    /* Update container's failing streak */
    container->consecutive_failures = failing_streak;

    /* Update container phase based on Podman status */
    if (strcmp(status, "starting") == 0) {
        container->phase = HEALTH_PHASE_STARTUP;
    } else {
        container->phase = HEALTH_PHASE_NORMAL;
    }

    /* Determine result */
    health_result_t result;
    if (strcmp(status, "healthy") == 0) {
        result = HEALTH_RESULT_SUCCESS;
    } else if (strcmp(status, "starting") == 0) {
        /* Still in startup phase - treat as success for now */
        result = HEALTH_RESULT_SUCCESS;
    } else {
        result = HEALTH_RESULT_FAILURE;
        log_debug("Health check failed for '%s' (streak=%d)",
                  container->name, failing_streak);
    }

    json_object_put(container_json);
    return result;
}
