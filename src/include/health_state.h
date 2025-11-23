/**
 * @file health_state.h
 * @brief Health check state machine
 * @author CSoellinger
 * @date 2025
 * @license Apache License v2
 */

#ifndef HEALTH_STATE_H
#define HEALTH_STATE_H

#include "container.h"
#include <stdbool.h>
#include <time.h>

/**
 * @brief Health check result
 */
typedef enum {
    HEALTH_RESULT_SUCCESS,
    HEALTH_RESULT_FAILURE,
    HEALTH_RESULT_TIMEOUT
} health_result_t;

/**
 * @brief Health status for reporting
 */
typedef enum {
    HEALTH_STATUS_STARTING,
    HEALTH_STATUS_HEALTHY,
    HEALTH_STATUS_UNHEALTHY
} health_status_t;

/**
 * @brief Check if container is due for health check
 *
 * @param container Container to check
 * @param now Current time
 * @return true if health check should be executed
 */
bool health_is_check_due(const container_t *container, time_t now);

/**
 * @brief Get time until next health check for container
 *
 * @param container Container to check
 * @param now Current time
 * @return Seconds until next check, 0 if due now
 */
time_t health_time_until_check(const container_t *container, time_t now);

/**
 * @brief Get minimum time until any container needs check
 *
 * @param list Container list
 * @param now Current time
 * @return Minimum seconds until next check across all containers
 */
time_t health_get_min_wait(const container_list_t *list, time_t now);

/**
 * @brief Update container state after health check result
 *
 * @param container Container to update
 * @param result Health check result
 * @param now Current time
 * @return Action to take (from health_on_failure), or ACTION_NONE
 */
health_action_t health_update_state(container_t *container,
                                    health_result_t result,
                                    time_t now);

/**
 * @brief Get current health status of container
 *
 * @param container Container to check
 * @return Health status
 */
health_status_t health_get_status(const container_t *container);

/**
 * @brief Get health status as string
 *
 * @param status Health status
 * @return Status string
 */
const char *health_status_string(health_status_t status);

/**
 * @brief Get health result as string
 *
 * @param result Health result
 * @return Result string
 */
const char *health_result_string(health_result_t result);

/**
 * @brief Get current health command for container
 *
 * Returns startup command if in startup phase, otherwise normal command
 *
 * @param container Container
 * @return Health command string
 */
const char *health_get_command(const container_t *container);

/**
 * @brief Get current timeout for container
 *
 * Returns startup timeout if in startup phase, otherwise normal timeout
 *
 * @param container Container
 * @return Timeout in seconds
 */
int health_get_timeout(const container_t *container);

/**
 * @brief Reset container health state
 *
 * Called when container is restarted
 *
 * @param container Container to reset
 * @param now Current time
 */
void health_reset_state(container_t *container, time_t now);

#endif /* HEALTH_STATE_H */
