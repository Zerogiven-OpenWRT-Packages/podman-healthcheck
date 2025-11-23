/**
 * @file health_state.c
 * @brief Health check state machine implementation
 * @author CSoellinger
 * @date 2025
 * @license Apache License v2
 */

#include "include/health_state.h"
#include "include/logger.h"
#include <stdint.h>

/* Convert nanoseconds to seconds */
static int64_t ns_to_sec(int64_t ns)
{
    return ns / 1000000000LL;
}

/* Get current interval based on phase */
static int64_t get_current_interval(const container_t *container)
{
    if (container->phase == HEALTH_PHASE_STARTUP &&
        container->config.startup_cmd) {
        return container->config.startup_interval;
    }
    return container->config.health_interval;
}

/* Get current retries based on phase */
static int get_current_retries(const container_t *container)
{
    if (container->phase == HEALTH_PHASE_STARTUP &&
        container->config.startup_cmd) {
        return container->config.startup_retries;
    }
    return container->config.health_retries;
}

/* Check if health check is due for container */
bool health_is_check_due(const container_t *container, time_t now)
{
    if (!container || !container->has_health_check) {
        return false;
    }
    return now >= container->next_check;
}

/* Get seconds until next health check */
time_t health_time_until_check(const container_t *container, time_t now)
{
    if (!container || !container->has_health_check) {
        return INT64_MAX;
    }

    if (now >= container->next_check) {
        return 0;
    }

    return container->next_check - now;
}

/* Get minimum wait time across all containers */
time_t health_get_min_wait(const container_list_t *list, time_t now)
{
    if (!list || list->count == 0) {
        return INT64_MAX;
    }

    time_t min_wait = INT64_MAX;
    container_node_t *node = list->head;

    while (node) {
        if (node->container && node->container->has_health_check) {
            time_t wait = health_time_until_check(node->container, now);
            if (wait < min_wait) {
                min_wait = wait;
            }
        }
        node = node->next;
    }

    return min_wait;
}

/* Update health state after check, returns action to take */
health_action_t health_update_state(container_t *container,
                                    health_result_t result,
                                    time_t now)
{
    if (!container) {
        return ACTION_NONE;
    }

    health_action_t action = ACTION_NONE;
    int64_t interval = get_current_interval(container);

    container->last_check = now;
    container->next_check = now + ns_to_sec(interval);

    if (result == HEALTH_RESULT_SUCCESS) {
        container->consecutive_failures = 0;
        container->consecutive_successes++;

        /* Check for startup phase transition */
        if (container->phase == HEALTH_PHASE_STARTUP) {
            if (container->consecutive_successes >= container->config.startup_success) {
                log_info("Container '%s' passed startup health check, transitioning to normal phase",
                         container->name);
                container->phase = HEALTH_PHASE_NORMAL;
                container->consecutive_successes = 0;
                /* Update interval for normal phase */
                container->next_check = now + ns_to_sec(container->config.health_interval);
            }
        }
    } else {
        /* Failure or timeout */
        container->consecutive_successes = 0;
        container->consecutive_failures++;

        int retries = get_current_retries(container);

        if (container->consecutive_failures >= retries) {
            log_warn("Container '%s' failed %d consecutive health checks",
                     container->name, container->consecutive_failures);

            /* Determine action based on phase */
            if (container->phase == HEALTH_PHASE_NORMAL) {
                action = container->config.health_on_failure;
            }
            /* In startup phase, we don't take action - just keep trying */
        }
    }

    return action;
}

/* Get current health status */
health_status_t health_get_status(const container_t *container)
{
    if (!container) {
        return HEALTH_STATUS_STARTING;
    }

    if (container->phase == HEALTH_PHASE_STARTUP) {
        return HEALTH_STATUS_STARTING;
    }

    int retries = container->config.health_retries;
    if (container->consecutive_failures >= retries) {
        return HEALTH_STATUS_UNHEALTHY;
    }

    return HEALTH_STATUS_HEALTHY;
}

/* Get status as string */
const char *health_status_string(health_status_t status)
{
    switch (status) {
        case HEALTH_STATUS_STARTING:
            return "starting";
        case HEALTH_STATUS_HEALTHY:
            return "healthy";
        case HEALTH_STATUS_UNHEALTHY:
            return "unhealthy";
        default:
            return "unknown";
    }
}

/* Get result as string */
const char *health_result_string(health_result_t result)
{
    switch (result) {
        case HEALTH_RESULT_SUCCESS:
            return "success";
        case HEALTH_RESULT_FAILURE:
            return "failure";
        case HEALTH_RESULT_TIMEOUT:
            return "timeout";
        default:
            return "unknown";
    }
}

/* Get health check command for current phase */
const char *health_get_command(const container_t *container)
{
    if (!container) {
        return NULL;
    }

    if (container->phase == HEALTH_PHASE_STARTUP &&
        container->config.startup_cmd) {
        return container->config.startup_cmd;
    }

    return container->config.health_cmd;
}

/* Get health check timeout in seconds */
int health_get_timeout(const container_t *container)
{
    if (!container) {
        return 30;
    }

    int64_t timeout_ns;
    if (container->phase == HEALTH_PHASE_STARTUP &&
        container->config.startup_cmd) {
        timeout_ns = container->config.startup_timeout;
    } else {
        timeout_ns = container->config.health_timeout;
    }

    return (int)ns_to_sec(timeout_ns);
}

/* Reset container health state */
void health_reset_state(container_t *container, time_t now)
{
    if (!container) {
        return;
    }

    container->consecutive_failures = 0;
    container->consecutive_successes = 0;
    container->last_check = 0;

    /* Start in startup phase if startup command exists */
    if (container->config.startup_cmd) {
        container->phase = HEALTH_PHASE_STARTUP;
    } else {
        container->phase = HEALTH_PHASE_NORMAL;
    }

    /* Schedule first check after start period */
    container->next_check = now;
    if (container->config.health_start_period > 0) {
        container->next_check += ns_to_sec(container->config.health_start_period);
    }
}
