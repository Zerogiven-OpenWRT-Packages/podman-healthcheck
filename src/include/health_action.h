/**
 * @file health_action.h
 * @brief Health action string conversion
 * @author CSoellinger
 * @date 2025
 * @license Apache License v2
 */

#ifndef HEALTH_ACTION_H
#define HEALTH_ACTION_H

#include "container.h"

/**
 * @brief Get action name as string
 *
 * @param action Health action
 * @return Action name string
 */
const char *health_action_string(health_action_t action);

#endif /* HEALTH_ACTION_H */
