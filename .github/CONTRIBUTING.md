# Contributing to Podman Health Check Daemon

Thank you for your interest in contributing! This document provides guidelines for contributing to the project.

## Table of Contents

- [Getting Started](#getting-started)
- [Development Setup](#development-setup)
- [Code Style](#code-style)
- [Testing](#testing)
- [Submitting Changes](#submitting-changes)
- [Reporting Bugs](#reporting-bugs)
- [Feature Requests](#feature-requests)

## Getting Started

1. Fork the repository
2. Clone your fork: `git clone https://github.com/YOUR_USERNAME/podman-healthcheck.git`
3. Create a feature branch: `git checkout -b feature/your-feature-name`
4. Make your changes
5. Test your changes on OpenWRT
6. Submit a pull request

## Development Setup

### Requirements

- OpenWRT build environment (SDK)
- Podman installed on target device
- Development libraries: libcurl, libjson-c, libuci, libubox

### Building

```sh
# In OpenWRT SDK
make package/podman-healthcheck/compile

# Install on device
opkg install bin/packages/*/podman-healthcheck_*.ipk
```

### Local Development

You can develop and test locally before building for OpenWRT:

```sh
cd src
gcc -Wall -Wextra -o podman-healthcheck *.c \
    -I./include \
    -lcurl -ljson-c -luci -lubox
```

## Code Style

- **Language**: C (C99 or later)
- **Indentation**: 4 spaces (no tabs)
- **Line Length**: 100 characters maximum
- **Braces**: K&R style (opening brace on same line)
- **Comments**: Use `/* */` for multi-line, `//` for single-line
- **Functions**: Short descriptions above each function

### Example

```c
/* Get container by ID from list */
container_t *container_list_find(container_list_t *list, const char *id)
{
    if (!list || !id) {
        return NULL;
    }
    // Implementation...
}
```

### Naming Conventions

- **Functions**: `module_action()` (e.g., `container_list_add()`)
- **Structures**: `name_t` (e.g., `container_t`)
- **Constants**: `UPPER_CASE` (e.g., `LOG_LEVEL_INFO`)
- **Variables**: `snake_case` (e.g., `health_count`)

## Testing

### Manual Testing

Test on an OpenWRT device with Podman installed:

1. Create test containers with various health check configurations
2. Verify daemon discovers containers correctly
3. Check health check execution at correct intervals
4. Test config reload: `uci set podman-healthcheck.config.log_level='debug' && uci commit && /etc/init.d/podman-healthcheck reload`
5. Verify graceful shutdown: `/etc/init.d/podman-healthcheck stop`
6. Check logs: `logread | grep podman-healthcheck`

### Test Scenarios

- Containers with different intervals (5s, 30s, 60s)
- Containers with `--health-start-period`
- Containers with `--health-startup-interval`
- Containers becoming unhealthy (verify Podman triggers on-failure action)
- Container recovery (unhealthy → healthy)
- Adding/removing containers while daemon runs
- Config changes and reload

## Submitting Changes

### Pull Request Process

1. Ensure your code follows the style guidelines
2. Update documentation if needed (README.md, code comments)
3. Test thoroughly on OpenWRT
4. Commit with clear, descriptive messages:
   ```
   Add support for custom health check timeouts

   - Parse timeout from container config
   - Use timeout when calling healthcheck API
   - Update README with timeout documentation
   ```
5. Push to your fork and create a pull request
6. Describe your changes in the PR description
7. Link any related issues

### Commit Messages

- Use present tense ("Add feature" not "Added feature")
- First line: brief summary (50 chars or less)
- Blank line, then detailed description if needed
- Reference issues: "Fixes #123" or "Related to #456"

## Reporting Bugs

Please report bugs via GitHub Issues. Include:

- **Environment**: OpenWRT version, Podman version
- **Description**: What happened vs what you expected
- **Reproduction**: Steps to reproduce the issue
- **Logs**: Output from `logread | grep podman-healthcheck`
- **Configuration**: Your `/etc/config/podman-healthcheck` settings

### Example Bug Report

```
**Environment:**
- OpenWRT 23.05.2
- Podman 5.2.0

**Description:**
Daemon crashes when container is removed while health check is running.

**Reproduction:**
1. Start daemon with container running
2. Run `podman rm -f container-name` during health check
3. Daemon exits with segfault

**Logs:**
[paste relevant logs here]

**Config:**
[paste /etc/config/podman-healthcheck]
```

## Feature Requests

Feature requests are welcome! Please:

1. Check if the feature is already requested in Issues
2. Describe the use case and why it's needed
3. Suggest an implementation approach if possible
4. Be open to discussion about alternatives

### Good Feature Request Example

```
**Feature:** Support for HTTP health check endpoint override

**Use Case:**
Some containers expose health endpoints on non-standard ports. Would like to
override the health check endpoint via UCI config per-container.

**Proposed Implementation:**
Add optional UCI config section:
```uci
config container 'myapp'
    option name 'myapp'
    option health_endpoint 'http://localhost:8080/health'
```

**Alternatives Considered:**
- Using Podman's native health-cmd (current approach)
- Environment variables
```

## License

By contributing, you agree that your contributions will be licensed under the Apache License v2.

## Questions?

Feel free to open a GitHub Issue for questions or discussions.

Thank you for contributing!
