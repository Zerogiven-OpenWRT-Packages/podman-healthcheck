/**
 * @file main.c
 * @brief Main entry point - Podman Health Check Daemon
 * @author CSoellinger
 * @date 2025
 * @license Apache License v2
 */

#include "include/config.h"
#include "include/container.h"
#include "include/health_exec.h"
#include "include/health_state.h"
#include "include/http_client.h"
#include "include/logger.h"
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <unistd.h>

/* Global flags for signal handling */
static volatile sig_atomic_t g_running = 1;
static volatile sig_atomic_t g_reload = 0;

/* Convert nanoseconds to seconds */
static int64_t ns_to_sec(int64_t ns)
{
    return ns / 1000000000LL;
}

/**
 * @brief Signal handler for SIGTERM/SIGINT
 */
static void handle_shutdown(int sig)
{
    (void)sig;
    g_running = 0;
}

/**
 * @brief Signal handler for SIGHUP (reload)
 */
static void handle_reload(int sig)
{
    (void)sig;
    g_reload = 1;
}

/**
 * @brief Setup signal handlers
 */
static void setup_signals(void)
{
    struct sigaction sa;

    /* SIGTERM/SIGINT - graceful shutdown */
    sa.sa_handler = handle_shutdown;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    sigaction(SIGTERM, &sa, NULL);
    sigaction(SIGINT, &sa, NULL);

    /* SIGHUP - reload config */
    sa.sa_handler = handle_reload;
    sigaction(SIGHUP, &sa, NULL);

    /* Ignore SIGPIPE */
    sa.sa_handler = SIG_IGN;
    sigaction(SIGPIPE, &sa, NULL);
}

/**
 * @brief Process health check for a container
 *
 * @param socket_path Podman socket path
 * @param container Container to check
 */
static void process_health_check(const char *socket_path, container_t *container)
{
    char output[512] = {0};
    time_t now = time(NULL);

    /* Run health check */
    health_result_t result = health_exec_check(socket_path, container,
                                               output, sizeof(output));

    /* Update last check time */
    container->last_check = now;

    /* Schedule next check based on phase */
    int64_t interval;
    if (container->phase == HEALTH_PHASE_STARTUP &&
        container->config.startup_cmd &&
        container->config.startup_interval > 0) {
        interval = container->config.startup_interval;
    } else {
        interval = container->config.health_interval;
    }
    container->next_check = now + ns_to_sec(interval);

    /* Check for state transition */
    bool is_healthy = (result == HEALTH_RESULT_SUCCESS);
    bool became_unhealthy = container->was_healthy && !is_healthy &&
                            container->consecutive_failures >= container->config.health_retries;

    if (became_unhealthy && !container->action_triggered) {
        /* Transition to unhealthy - log it (Podman handles the action) */
        log_warn("Container '%s' became unhealthy (failures=%d)",
                 container->name, container->consecutive_failures);

        container->was_healthy = false;
        container->action_triggered = true;
    } else if (is_healthy && !container->was_healthy) {
        /* Recovered - reset state */
        log_info("Container '%s' recovered", container->name);
        container->was_healthy = true;
        container->action_triggered = false;
    }
}

/**
 * @brief Main daemon loop
 *
 * @param config Daemon configuration
 * @param containers Container list
 * @return 0 on success, -1 on failure
 */
static int daemon_loop(daemon_config_t *config, container_list_t *containers)
{
    time_t last_discovery = time(NULL);

    log_info("Daemon starting main loop");

    while (g_running) {
        time_t now = time(NULL);

        /* Check for reload signal */
        if (g_reload) {
            log_info("Reloading configuration (SIGHUP received)");

            /* Reload UCI config */
            daemon_config_t new_config;
            config_init_defaults(&new_config);
            config_load_uci(&new_config);
            config_apply_env(&new_config);

            /* Update config values */
            free(config->socket_path);
            config->socket_path = new_config.socket_path;
            new_config.socket_path = NULL;
            config->discovery_interval = new_config.discovery_interval;
            config->loop_interval = new_config.loop_interval;
            config->log_level = new_config.log_level;
            config->enabled = new_config.enabled;

            config_free(&new_config);

            /* Update log level */
            logger_set_level(config->log_level);

            /* Force rediscovery */
            last_discovery = 0;
            g_reload = 0;

            log_info("Configuration reloaded");
        }

        /* Periodic container rediscovery */
        if (now - last_discovery >= config->discovery_interval) {
            container_discover(config->socket_path, containers);
            last_discovery = now;
        }

        /* Find minimum wait time and process due checks */
        time_t min_wait = config->discovery_interval;
        container_node_t *node = containers->head;

        while (node) {
            container_t *c = node->container;
            if (c && c->has_health_check) {
                /* Check if due */
                if (now >= c->next_check) {
                    process_health_check(config->socket_path, c);
                    now = time(NULL); /* Update now after check */
                }

                /* Calculate wait time */
                time_t wait = c->next_check - now;
                if (wait > 0 && wait < min_wait) {
                    min_wait = wait;
                }
            }
            node = node->next;
        }

        /* Ensure minimum sleep of loop_interval */
        if (min_wait < config->loop_interval) {
            min_wait = config->loop_interval;
        }

        /* Cap at discovery interval */
        if (min_wait > config->discovery_interval) {
            min_wait = config->discovery_interval;
        }

        /* Sleep using select() for precision */
        if (min_wait > 0) {
            struct timeval tv;
            tv.tv_sec = min_wait;
            tv.tv_usec = 0;

            select(0, NULL, NULL, NULL, &tv);
        }
    }

    return 0;
}

/**
 * @brief Main function
 *
 * @param argc Argument count
 * @param argv Argument vector
 * @return int Exit code
 */
int main(int argc, char **argv)
{
    daemon_config_t config;
    container_list_t containers;
    int health_count;

    (void)argc;
    (void)argv;

    /* Load configuration */
    config_init_defaults(&config);
    config_load_uci(&config);
    config_apply_env(&config);

    /* Check if enabled */
    if (!config.enabled) {
        printf("Daemon is disabled in configuration\n");
        config_free(&config);
        return EXIT_SUCCESS;
    }

    /* Setup signal handlers */
    setup_signals();

    /* Initialize logger */
    if (logger_init(&config) != 0) {
        fprintf(stderr, "Failed to initialize logger\n");
        config_free(&config);
        return EXIT_FAILURE;
    }

    log_info("Podman Health Check Daemon starting (PID %d)", getpid());
    log_info("Socket: %s", config.socket_path);
    log_info("Discovery interval: %d seconds", config.discovery_interval);

    /* Initialize HTTP client */
    if (http_client_init() != 0) {
        log_error("Failed to initialize HTTP client");
        logger_cleanup();
        config_free(&config);
        return EXIT_FAILURE;
    }

    /* Initial container discovery */
    container_list_init(&containers);

    health_count = container_discover(config.socket_path, &containers);
    if (health_count < 0) {
        log_error("Initial container discovery failed");
        http_client_cleanup();
        logger_cleanup();
        config_free(&config);
        return EXIT_FAILURE;
    }

    log_info("Initial discovery: %d containers with health checks", health_count);

    /* Run main daemon loop */
    daemon_loop(&config, &containers);

    /* Shutdown */
    log_info("Podman Health Check Daemon shutting down");

    /* Cleanup */
    container_list_free(&containers);
    http_client_cleanup();
    logger_cleanup();
    config_free(&config);

    return EXIT_SUCCESS;
}
