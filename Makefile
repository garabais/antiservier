CC = gcc
CFLAGS = -Wall -Wextra -O2 -Iinclude -pthread
AR = ar
ARFLAGS = rcs

BUILD_DIR ?= build
SRC_DIR = src
EXAMPLES_DIR = examples

TARGET_LIB = $(BUILD_DIR)/libweb.a
TARGET_EXAMPLE = $(BUILD_DIR)/example

# Find source files
SRCS = $(wildcard $(SRC_DIR)/*.c)
OBJS = $(SRCS:$(SRC_DIR)/%.c=$(BUILD_DIR)/%.o)

EXAMPLE_SRCS = $(wildcard examples/c_simple/*.c)
EXAMPLE_OBJS = $(EXAMPLE_SRCS:examples/c_simple/%.c=$(BUILD_DIR)/%.o)

all: $(TARGET_EXAMPLE)

$(TARGET_LIB): $(OBJS)
	@mkdir -p $(dir $@)
	$(AR) $(ARFLAGS) $@ $^

$(TARGET_EXAMPLE): $(EXAMPLE_OBJS) $(TARGET_LIB)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -o $@ $^

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/%.o: examples/c_simple/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@


clean:
	rm -rf $(BUILD_DIR)

.PHONY: all clean

