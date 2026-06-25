CC := clang
CFLAGS := -Wall -Wextra -Wpedantic -std=c11 -Iinclude -O3 -ffast-math -march=native
LDFLAGS := -flto -lSDL3 -lm

TARGET := impulse
BUILD_DIR := build
SRCS := $(wildcard src/*.c)

all: $(TARGET)

$(TARGET): $(SRCS)
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) $^ -o $(BUILD_DIR)/$@ $(LDFLAGS)

run: all
	./$(BUILD_DIR)/$(TARGET)

clean:
	rm -rf $(BUILD_DIR)

.PHONY: clean run
