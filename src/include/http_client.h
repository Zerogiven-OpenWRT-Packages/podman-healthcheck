/**
 * @file http_client.h
 * @brief HTTP client for Podman API via Unix socket
 * @author CSoellinger
 * @date 2025
 * @license Apache License v2
 */

#ifndef HTTP_CLIENT_H
#define HTTP_CLIENT_H

#include <stddef.h>

/**
 * @brief HTTP response structure
 */
typedef struct {
    char *data;         // Response body
    size_t size;        // Response size
    long http_code;     // HTTP status code
} http_response_t;

/**
 * @brief Initialize HTTP client
 *
 * Must be called before any HTTP operations.
 * Initializes libcurl globally.
 *
 * @return 0 on success, -1 on failure
 */
int http_client_init(void);

/**
 * @brief Cleanup HTTP client
 *
 * Should be called at program exit.
 * Cleans up libcurl resources.
 */
void http_client_cleanup(void);

/**
 * @brief Perform HTTP GET request via Unix socket
 *
 * @param socket_path Path to Unix socket (e.g., /run/podman/podman.sock)
 * @param endpoint API endpoint (e.g., /libpod/_ping)
 * @param response Response structure (caller must free with http_response_free)
 * @return 0 on success, -1 on failure
 */
int http_get_unix(const char *socket_path, const char *endpoint, http_response_t *response);

/**
 * @brief Perform HTTP POST request via Unix socket
 *
 * @param socket_path Path to Unix socket
 * @param endpoint API endpoint
 * @param post_data POST data (can be NULL for empty POST)
 * @param response Response structure (caller must free with http_response_free)
 * @return 0 on success, -1 on failure
 */
int http_post_unix(const char *socket_path, const char *endpoint, const char *post_data,
                   http_response_t *response);

/**
 * @brief Perform HTTP POST request via Unix socket with custom timeout
 *
 * @param socket_path Path to Unix socket
 * @param endpoint API endpoint
 * @param post_data POST data (can be NULL for empty POST)
 * @param response Response structure (caller must free with http_response_free)
 * @param timeout_ms Timeout in milliseconds
 * @return 0 on success, -1 on failure, -2 on timeout
 */
int http_post_unix_timeout(const char *socket_path, const char *endpoint, const char *post_data,
                           http_response_t *response, long timeout_ms);

/**
 * @brief Free HTTP response data
 *
 * @param response Response structure to free
 */
void http_response_free(http_response_t *response);

#endif /* HTTP_CLIENT_H */
