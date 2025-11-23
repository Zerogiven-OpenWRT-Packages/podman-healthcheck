/**
 * @file health_action.c
 * @brief Health action string conversion
 * @author CSoellinger
 * @date 2025
 * @license Apache License v2
 */

#include "include/health_action.h"

/* Get action name as string */
const char *health_action_string(health_action_t action)
{
    switch (action) {
        case ACTION_NONE:
            return "none";
        case ACTION_KILL:
            return "kill";
        case ACTION_RESTART:
            return "restart";
        case ACTION_STOP:
            return "stop";
        default:
            return "unknown";
    }
}
