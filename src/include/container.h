/**
 * @file container.h
 * @brief Container discovery and health check data structures
 * @author CSoellinger
 * @date 2025
 * @license Apache License v2
 */

#ifndef CONTAINER_H
#define CONTAINER_H

#include <stdbool.h>
#include <stdint.h>
#include <time.h>

/**
 * @brief Health check on-failure action
 */
typedef enum {
    ACTION_NONE,
    ACTION_KILL,
    ACTION_RESTART,
    ACTION_STOP
} health_action_t;

/**
 * @brief Health check phase
 */
typedef enum {
    HEALTH_PHASE_STARTUP,   // Using startup health check
    HEALTH_PHASE_NORMAL     // Using normal health check
} health_phase_t;

/**
 * @brief Container health check configuration
 */
typedef struct {
    // Normal health check
    char *health_cmd;               // Health check command
    int64_t health_interval;        // Interval in nanoseconds
    int64_t health_timeout;         // Timeout in nanoseconds
    int health_retries;             // Retries before unhealthy
    int64_t health_start_period;    // Start period in nanoseconds
    health_action_t health_on_failure;  // Action on failure

    // Startup health check (optional)
    char *startup_cmd;              // Startup health check command
    int64_t startup_interval;       // Startup interval in nanoseconds
    int64_t startup_timeout;        // Startup timeout in nanoseconds
    int startup_retries;            // Startup retries
    int startup_success;            // Successes needed to exit startup
} health_config_t;

/**
 * @brief Container health state
 */
typedef struct {
    char *id;                       // Container ID (full 64 char)
    char *name;                     // Container name
    time_t started_at;              // When container started

    // Health check configuration
    health_config_t config;

    // Runtime state
    health_phase_t phase;           // Current phase (startup/normal)
    time_t last_check;              // Last health check time
    time_t next_check;              // Next scheduled check time
    int consecutive_failures;       // Failure count
    int consecutive_successes;      // Success count (for startup)
    bool has_health_check;          // True if container has health check
    bool was_healthy;               // Previous health status (for transition detection)
    bool action_triggered;          // True if action was already triggered
} container_t;

/**
 * @brief Linked list node for containers
 */
typedef struct container_node {
    container_t *container;
    struct container_node *next;
} container_node_t;

/**
 * @brief Container list management
 */
typedef struct {
    container_node_t *head;
    size_t count;
} container_list_t;

/**
 * @brief Initialize container list
 *
 * @param list Container list to initialize
 */
void container_list_init(container_list_t *list);

/**
 * @brief Free container list and all containers
 *
 * @param list Container list to free
 */
void container_list_free(container_list_t *list);

/**
 * @brief Find container by ID
 *
 * @param list Container list
 * @param id Container ID to find
 * @return container_t* Found container or NULL
 */
container_t *container_list_find(container_list_t *list, const char *id);

/**
 * @brief Add container to list
 *
 * @param list Container list
 * @param container Container to add
 * @return 0 on success, -1 on failure
 */
int container_list_add(container_list_t *list, container_t *container);

/**
 * @brief Remove container from list by ID
 *
 * @param list Container list
 * @param id Container ID to remove
 * @return 0 on success, -1 if not found
 */
int container_list_remove(container_list_t *list, const char *id);

/**
 * @brief Create a new container structure
 *
 * @param id Container ID
 * @param name Container name
 * @return container_t* New container or NULL on failure
 */
container_t *container_create(const char *id, const char *name);

/**
 * @brief Free a container structure
 *
 * @param container Container to free
 */
void container_free(container_t *container);

/**
 * @brief Discover containers with health checks from Podman API
 *
 * @param socket_path Podman socket path
 * @param list Container list to update (adds new, removes deleted)
 * @return Number of containers with health checks, or -1 on error
 */
int container_discover(const char *socket_path, container_list_t *list);

#endif /* CONTAINER_H */
