CC ?= gcc
CFLAGS ?= -std=c99 -Wall -Wextra -Werror -pedantic -Iinclude -MMD -MP

BUILD_DIR ?= build

PORT ?= cortex_m

# Select port source directory dynamically based on PORT (cortex_m or host_sim)
ifeq ($(PORT),cortex_m)
PORT_DIR = src/port/cortex_m
else ifeq ($(PORT),host_sim)
PORT_DIR = src/port/host_sim
else
$(error PORT desconocido: $(PORT). Use PORT=cortex_m o PORT=host_sim)
endif

PORT_SRC = $(wildcard $(PORT_DIR)/*.c)
PORT_OBJ = $(BUILD_DIR)/$(notdir $(PORT_SRC:.c=.o))

OBJS_KERNEL = $(BUILD_DIR)/rtos_task.o $(BUILD_DIR)/rtos_sched.o $(BUILD_DIR)/rtos_sync.o $(PORT_OBJ)

TEST_BIN_1 = $(BUILD_DIR)/test_mt1
TEST_BIN_2 = $(BUILD_DIR)/test_mt2
TEST_BIN_3 = $(BUILD_DIR)/test_mt3
TEST_BIN_4 = $(BUILD_DIR)/test_mt4
TEST_BIN_5 = $(BUILD_DIR)/test_mt5
TEST_BIN_6 = $(BUILD_DIR)/test_mt6
TEST_BIN_7 = $(BUILD_DIR)/test_mt7
TEST_BIN_8 = $(BUILD_DIR)/test_mt8

OBJS_TEST_1 = $(BUILD_DIR)/test_mt1.o
OBJS_TEST_2 = $(BUILD_DIR)/test_mt2.o
OBJS_TEST_3 = $(BUILD_DIR)/test_mt3.o
OBJS_TEST_4 = $(BUILD_DIR)/test_mt4.o
OBJS_TEST_5 = $(BUILD_DIR)/test_mt5.o
OBJS_TEST_6 = $(BUILD_DIR)/test_mt6.o
OBJS_TEST_7 = $(BUILD_DIR)/test_mt7.o
OBJS_TEST_8 = $(BUILD_DIR)/test_mt8.o

# Auto-generated header dependency files (.d) emitted via -MMD -MP
DEPS = $(OBJS_KERNEL:.o=.d) $(OBJS_TEST_1:.o=.d) $(OBJS_TEST_2:.o=.d) $(OBJS_TEST_3:.o=.d) $(OBJS_TEST_4:.o=.d) $(OBJS_TEST_5:.o=.d) $(OBJS_TEST_6:.o=.d) $(OBJS_TEST_7:.o=.d) $(OBJS_TEST_8:.o=.d)

.PHONY: all test clean

all: $(TEST_BIN_1) $(TEST_BIN_2) $(TEST_BIN_3) $(TEST_BIN_4) $(TEST_BIN_5) $(TEST_BIN_6) $(TEST_BIN_7) $(TEST_BIN_8)

# Include generated .d files if present so header edits trigger rebuilds
-include $(DEPS)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/%.o: src/kernel/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/%.o: $(PORT_DIR)/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/%.o: tests/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(TEST_BIN_1): $(OBJS_TEST_1) | $(BUILD_DIR)
	$(CC) $(CFLAGS) $^ -o $@

$(TEST_BIN_2): $(OBJS_TEST_2) $(BUILD_DIR)/rtos_task.o | $(BUILD_DIR)
	$(CC) $(CFLAGS) $^ -o $@

$(TEST_BIN_3): $(OBJS_TEST_3) $(OBJS_KERNEL) | $(BUILD_DIR)
	$(CC) $(CFLAGS) $^ -o $@

$(TEST_BIN_4): $(OBJS_TEST_4) $(OBJS_KERNEL) | $(BUILD_DIR)
	$(CC) $(CFLAGS) $^ -o $@

$(TEST_BIN_5): $(OBJS_TEST_5) $(OBJS_KERNEL) | $(BUILD_DIR)
	$(CC) $(CFLAGS) $^ -o $@

$(TEST_BIN_6): $(OBJS_TEST_6) $(OBJS_KERNEL) | $(BUILD_DIR)
	$(CC) $(CFLAGS) $^ -o $@

$(TEST_BIN_7): $(OBJS_TEST_7) $(OBJS_KERNEL) | $(BUILD_DIR)
	$(CC) $(CFLAGS) $^ -o $@

$(TEST_BIN_8): $(OBJS_TEST_8) $(OBJS_KERNEL) | $(BUILD_DIR)
	$(CC) $(CFLAGS) $^ -o $@

# Build and execute MT1..MT8 sequentially for the selected PORT
test: all
	@echo "=== Running Tests with PORT=$(PORT) ==="
	@echo "--- Running MT1 ---" && ./$(TEST_BIN_1)
	@echo "--- Running MT2 ---" && ./$(TEST_BIN_2)
	@echo "--- Running MT3 ---" && ./$(TEST_BIN_3)
	@echo "--- Running MT4 ---" && ./$(TEST_BIN_4)
	@echo "--- Running MT5 ---" && ./$(TEST_BIN_5)
	@echo "--- Running MT6 ---" && ./$(TEST_BIN_6)
	@echo "--- Running MT7 ---" && ./$(TEST_BIN_7)
	@echo "--- Running MT8 ---" && ./$(TEST_BIN_8)

clean:
	rm -rf $(BUILD_DIR)
