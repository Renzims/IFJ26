CC = gcc
CFLAGS= -std=c11 -Wall -Wextra
TARGET = ifj26
SRC = $(wildcard src/*.c)
BUILD_DIR = build

SRC = $(wildcard src/*.c)
HDR = $(wildcard src/*.h)
OBJ = $(patsubst src/%.c, $(BUILD_DIR)/%.o, $(SRC))
LIB_OBJ = $(filter-out $(BUILD_DIR)/main.o, $(OBJ))

TEST_SRC = $(wildcard tests/test_*.c)
TEST_BINS = $(patsubst tests/%.c, $(BUILD_DIR)/%, $(TEST_SRC))

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) $(OBJ) -o $(TARGET)

$(BUILD_DIR)/%.o: src/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_%: tests/test_%.c $(LIB_OBJ) | $(BUILD_DIR)
	$(CC) $(CFLAGS) $< $(LIB_OBJ) -o $@

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

test: $(TEST_BINS)
	@for t in $(TEST_BINS); do \
		echo "=== Running $$t ==="; \
		./$$t || exit 1; \
	done

clean:
	rm -rf $(BUILD_DIR) $(TARGET) *.o

.PHONY: all test clean