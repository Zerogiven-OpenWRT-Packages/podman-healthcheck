# Podman Health Check Daemon for OpenWRT

A lightweight daemon that executes Podman container health checks on OpenWRT systems where systemd is not available.

## Overview

Podman normally relies on systemd timers for health check execution. This daemon provides the same functionality using OpenWRT's procd service manager and native logging via ulog.

## Requirements

- OpenWRT with Podman installed
- Libraries: libcurl, libjson-c, libuci, libubox

## Installation

```sh
# Build in OpenWRT SDK
make package/podman-healthcheck/compile

# Install on device
opkg install podman-healthcheck_*.ipk

# Enable and start
/etc/init.d/podman-healthcheck enable
/etc/init.d/podman-healthcheck start
```

## Configuration

Edit `/etc/config/podman-healthcheck`:

```
config podman-healthcheck 'config'
    option enabled '1'
    option socket_path '/run/podman/podman.sock'
    option discovery_interval '30'
    option loop_interval '1'
    option log_level 'info'
```

| Option | Default | Description |
|--------|---------|-------------|
| enabled | 1 | Enable/disable daemon |
| socket_path | /run/podman/podman.sock | Podman API socket |
| discovery_interval | 30 | Seconds between container discovery |
| loop_interval | 1 | Minimum sleep between checks |
| log_level | info | error, warn, info, debug |

Environment variables override UCI: `PODMAN_SOCKET`, `DISCOVERY_INTERVAL`, `LOOP_INTERVAL`, `LOG_LEVEL`

## Usage

```sh
/etc/init.d/podman-healthcheck start
/etc/init.d/podman-healthcheck stop
/etc/init.d/podman-healthcheck reload    # Reload config without restart
/etc/init.d/podman-healthcheck status

# View logs
logread | grep podman-healthcheck
logread -f | grep podman-healthcheck    # Follow
```

## How It Works

1. Discovers running containers with health checks via Podman API
2. Schedules checks based on each container's `--health-interval`
3. Respects `--health-start-period` before first check
4. Calls `GET /containers/{id}/healthcheck` to execute checks
5. Podman handles `--health-on-failure` action automatically when unhealthy
6. Uses dynamic sleep to wake only when needed (CPU efficient)

### Health Check Parameters

The daemon handles scheduling:

- `--health-interval` - Time between checks (daemon schedules API calls)
- `--health-start-period` - Initial grace period (daemon delays first check)
- `--health-startup-interval` - Time between checks during startup phase

Other parameters (`--health-cmd`, `--health-timeout`, `--health-retries`, `--health-on-failure`, `--health-startup-cmd`, `--health-startup-timeout`, `--health-startup-retries`, `--health-startup-success`) are handled by Podman internally when the healthcheck API is called.

Containers with `--health-interval=0` (disabled) are ignored.

## Known Issues

### Conmon Warning Messages

When health checks execute, you may see warnings in the logs like:
```
conmon <container_id> <nwarn>: stdio_input read failed Resource temporarily unavailable
```

This is a known issue with Podman's conmon (container monitor) when health checks are triggered via the API. Conmon uses non-blocking I/O and occasionally gets `EAGAIN` errors when reading container stdio. These warnings are harmless and can be safely ignored.

To filter these messages from logs:
```sh
logread | grep podman-healthcheck | grep -v conmon
```

## API Version

Uses Podman API v5.0.0. Tested with Podman 5.2.x.

## License

Apache License v2
