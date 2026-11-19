# AI-GENERATED (Claude)
CC       = gcc
# No -Werror on purpose: a newer compiler must not turn a new warning into a failed build.
CFLAGS   = -std=c17 -Wall -Wextra
SRC_DIR ?= .
BUILD    = obj
TARGET   = ifj26

SRCS = $(wildcard $(SRC_DIR)/*.c)
OBJS = $(SRCS:$(SRC_DIR)/%.c=$(BUILD)/%.o)
DEPS = $(OBJS:.o=.d)

.PHONY: all build clean format format-check

all: build
build: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

# -MMD -MP: write .d files so that changing a header rebuilds the .c files that include it
$(BUILD)/%.o: $(SRC_DIR)/%.c | $(BUILD)
	$(CC) $(CFLAGS) -I$(SRC_DIR) -MMD -MP -c -o $@ $<

$(BUILD):
	mkdir -p $(BUILD)

# Development only (not needed for grading). Team style is WebKit.
#   make format        reformat all sources in place
#   make format-check  list files that are not formatted, exit nonzero if any
FORMAT_FILES = $(wildcard $(SRC_DIR)/*.c $(SRC_DIR)/*.h)

format:
	clang-format --style=WebKit -i $(FORMAT_FILES)

format-check:
	clang-format --style=WebKit --dry-run -Werror $(FORMAT_FILES)

clean:
	rm -rf $(BUILD) $(TARGET)

-include $(DEPS)