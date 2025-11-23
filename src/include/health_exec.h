/**
 * @file health_exec.h
 * @brief Health check execution via Podman API
 * @author CSoellinger
 * @date 2025
 * @license Apache License v2
 */

#ifndef HEALTH_EXEC_H
#define HEALTH_EXEC_H

#include "container.h"
#include "health_state.h"

/**
 * @brief Execute health check for a container
 *
 * Runs the health check via Podman API and updates container state.
 *
 * @param socket_path Podman API socket path
 * @param container Container to check (will be updated with failing streak)
 * @param output Buffer to store command output (can be NULL)
 * @param output_size Size of output buffer
 * @return health_result_t Result of health check
 */
health_result_t health_exec_check(const char *socket_path,
                                  container_t *container,
                                  char *output,
                                  size_t output_size);

#endif /* HEALTH_EXEC_H */
