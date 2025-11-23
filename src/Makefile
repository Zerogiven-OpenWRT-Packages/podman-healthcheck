# This Makefile is called by the main OpenWRT Makefile

TARGET = podman-healthcheck
SOURCES = main.c http_client.c json_parser.c config.c logger.c container.c health_state.c health_exec.c health_action.c
HEADERS = include/http_client.h include/json_parser.h include/config.h include/logger.h include/container.h include/health_state.h include/health_exec.h include/health_action.h

# Add include directory to compiler flags
CFLAGS += -Iinclude

# Default target
all: $(TARGET)

$(TARGET): $(SOURCES) $(HEADERS)
	$(CC) $(CFLAGS) -o $@ $(SOURCES) $(LDFLAGS) $(LIB) -lm

clean:
	rm -f $(TARGET)

.PHONY: all clean
