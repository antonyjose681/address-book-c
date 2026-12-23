CC       ?= gcc
STD      := -std=c11
WARN     := -Wall -Wextra -Werror -Wpedantic -Wshadow -Wformat=2
INC      := -Iinclude
CFLAGS   ?= -O2
ALL_CFLAGS := $(STD) $(WARN) $(INC) $(CFLAGS)

BUILD_DIR := build
TARGET    := $(BUILD_DIR)/address_book
TEST_BIN  := $(BUILD_DIR)/test_unit

CORE_SRCS := src/address_book.c src/storage.c src/validation.c src/utils.c
APP_SRCS  := $(CORE_SRCS) src/ui.c src/main.c
APP_OBJS  := $(patsubst src/%.c,$(BUILD_DIR)/%.o,$(APP_SRCS))

.PHONY: all debug asan run test test-unit test-cli clean

all: $(TARGET)

$(BUILD_DIR):
	@mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/%.o: src/%.c | $(BUILD_DIR)
	$(CC) $(ALL_CFLAGS) -c $< -o $@

$(TARGET): $(APP_OBJS)
	$(CC) $(ALL_CFLAGS) $^ -o $@

debug: CFLAGS := -g -O0
debug: clean $(TARGET)

$(TEST_BIN): $(CORE_SRCS) tests/test_unit.c | $(BUILD_DIR)
	$(CC) $(STD) $(WARN) $(INC) -g -O1 $^ -o $@

test-unit: $(TEST_BIN)
	./$(TEST_BIN)

test-cli: $(TARGET)
	bash tests/test_cli.sh ./$(TARGET)

test: test-unit test-cli

asan: | $(BUILD_DIR)
	$(CC) $(STD) $(WARN) $(INC) -g -O1 -fsanitize=address,undefined -fno-omit-frame-pointer \
		$(CORE_SRCS) tests/test_unit.c -o $(BUILD_DIR)/test_unit_asan
	./$(BUILD_DIR)/test_unit_asan
	$(CC) $(STD) $(WARN) $(INC) -g -O1 -fsanitize=address,undefined -fno-omit-frame-pointer \
		$(APP_SRCS) -o $(BUILD_DIR)/address_book_asan
	bash tests/test_cli.sh ./$(BUILD_DIR)/address_book_asan

run: $(TARGET)
	./$(TARGET)

clean:
	rm -rf $(BUILD_DIR)
