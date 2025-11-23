/**
 * @file http_client.c
 * @brief HTTP client implementation using libcurl with Unix socket support
 * @author CSoellinger
 * @date 2025
 * @license Apache License v2
 */

#include "include/http_client.h"
#include <curl/curl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 * @brief Callback for writing received data
 *
 * Called by libcurl when data is received.
 */
static size_t write_callback(void *contents, size_t size, size_t nmemb, void *userp)
{
    size_t realsize = size * nmemb;
    http_response_t *response = (http_response_t *)userp;

    char *ptr = realloc(response->data, response->size + realsize + 1);
    if (ptr == NULL) {
        fprintf(stderr, "ERROR: Out of memory (realloc failed)\n");
        return 0;
    }

    response->data = ptr;
    memcpy(&(response->data[response->size]), contents, realsize);
    response->size += realsize;
    response->data[response->size] = '\0';

    return realsize;
}

/* Initialize HTTP client (libcurl) */
int http_client_init(void)
{
    CURLcode res = curl_global_init(CURL_GLOBAL_DEFAULT);
    if (res != CURLE_OK) {
        fprintf(stderr, "ERROR: curl_global_init() failed: %s\n", curl_easy_strerror(res));
        return -1;
    }
    return 0;
}

/* Cleanup HTTP client resources */
void http_client_cleanup(void)
{
    curl_global_cleanup();
}

/* Perform HTTP GET via Unix socket */
int http_get_unix(const char *socket_path, const char *endpoint, http_response_t *response)
{
    CURL *curl;
    CURLcode res;

    if (!socket_path || !endpoint || !response) {
        fprintf(stderr, "ERROR: Invalid parameters to http_get_unix\n");
        return -1;
    }

    // Initialize response
    response->data = malloc(1);
    response->size = 0;
    response->http_code = 0;

    if (!response->data) {
        fprintf(stderr, "ERROR: Failed to allocate response buffer\n");
        return -1;
    }

    curl = curl_easy_init();
    if (!curl) {
        fprintf(stderr, "ERROR: curl_easy_init() failed\n");
        free(response->data);
        return -1;
    }

    // Build URL for Unix socket: http://localhost<endpoint>
    char url[512];
    snprintf(url, sizeof(url), "http://localhost%s", endpoint);

    // Configure curl
    curl_easy_setopt(curl, CURLOPT_UNIX_SOCKET_PATH, socket_path);
    curl_easy_setopt(curl, CURLOPT_URL, url);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, (void *)response);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 10L);

    // Perform request
    res = curl_easy_perform(curl);
    if (res != CURLE_OK) {
        fprintf(stderr, "ERROR: curl_easy_perform() failed: %s\n", curl_easy_strerror(res));
        curl_easy_cleanup(curl);
        free(response->data);
        return -1;
    }

    // Get HTTP response code
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &response->http_code);

    curl_easy_cleanup(curl);
    return 0;
}

/* Perform HTTP POST via Unix socket */
int http_post_unix(const char *socket_path, const char *endpoint, const char *post_data,
                   http_response_t *response)
{
    CURL *curl;
    CURLcode res;

    if (!socket_path || !endpoint || !response) {
        fprintf(stderr, "ERROR: Invalid parameters to http_post_unix\n");
        return -1;
    }

    // Initialize response
    response->data = malloc(1);
    response->size = 0;
    response->http_code = 0;

    if (!response->data) {
        fprintf(stderr, "ERROR: Failed to allocate response buffer\n");
        return -1;
    }

    curl = curl_easy_init();
    if (!curl) {
        fprintf(stderr, "ERROR: curl_easy_init() failed\n");
        free(response->data);
        return -1;
    }

    // Build URL for Unix socket
    char url[512];
    snprintf(url, sizeof(url), "http://localhost%s", endpoint);

    // Set JSON content type header
    struct curl_slist *headers = NULL;
    headers = curl_slist_append(headers, "Content-Type: application/json");

    // Configure curl
    curl_easy_setopt(curl, CURLOPT_UNIX_SOCKET_PATH, socket_path);
    curl_easy_setopt(curl, CURLOPT_URL, url);
    curl_easy_setopt(curl, CURLOPT_POST, 1L);
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    if (post_data) {
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, post_data);
    } else {
        curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, 0L);
    }
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, (void *)response);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 10L);

    // Perform request
    res = curl_easy_perform(curl);
    curl_slist_free_all(headers);
    if (res != CURLE_OK) {
        fprintf(stderr, "ERROR: curl_easy_perform() failed: %s\n", curl_easy_strerror(res));
        curl_easy_cleanup(curl);
        free(response->data);
        return -1;
    }

    // Get HTTP response code
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &response->http_code);

    curl_easy_cleanup(curl);
    return 0;
}

/* Perform HTTP POST via Unix socket with custom timeout */
int http_post_unix_timeout(const char *socket_path, const char *endpoint, const char *post_data,
                           http_response_t *response, long timeout_ms)
{
    CURL *curl;
    CURLcode res;

    if (!socket_path || !endpoint || !response) {
        fprintf(stderr, "ERROR: Invalid parameters to http_post_unix_timeout\n");
        return -1;
    }

    // Initialize response
    response->data = malloc(1);
    response->size = 0;
    response->http_code = 0;

    if (!response->data) {
        fprintf(stderr, "ERROR: Failed to allocate response buffer\n");
        return -1;
    }

    curl = curl_easy_init();
    if (!curl) {
        fprintf(stderr, "ERROR: curl_easy_init() failed\n");
        free(response->data);
        return -1;
    }

    // Build URL for Unix socket
    char url[512];
    snprintf(url, sizeof(url), "http://localhost%s", endpoint);

    // Set JSON content type header
    struct curl_slist *headers = NULL;
    headers = curl_slist_append(headers, "Content-Type: application/json");

    // Configure curl
    curl_easy_setopt(curl, CURLOPT_UNIX_SOCKET_PATH, socket_path);
    curl_easy_setopt(curl, CURLOPT_URL, url);
    curl_easy_setopt(curl, CURLOPT_POST, 1L);
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    if (post_data) {
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, post_data);
    } else {
        curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, 0L);
    }
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, (void *)response);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT_MS, timeout_ms);

    // Perform request
    res = curl_easy_perform(curl);
    curl_slist_free_all(headers);
    if (res != CURLE_OK) {
        if (res == CURLE_OPERATION_TIMEDOUT) {
            curl_easy_cleanup(curl);
            return -2;  // Timeout
        }
        fprintf(stderr, "ERROR: curl_easy_perform() failed: %s\n", curl_easy_strerror(res));
        curl_easy_cleanup(curl);
        free(response->data);
        return -1;
    }

    // Get HTTP response code
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &response->http_code);

    curl_easy_cleanup(curl);
    return 0;
}

/* Free HTTP response data */
void http_response_free(http_response_t *response)
{
    if (response && response->data) {
        free(response->data);
        response->data = NULL;
        response->size = 0;
        response->http_code = 0;
    }
}
