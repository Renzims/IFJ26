CC = gcc
CFLAGS= -std=c11 -Wall -Wextra
SRC = $(wildcard src/*.c)
TARGET = ifj26
all: $(TARGET)
$(TARGET): $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET)
clean:
	rm -f $(TARGET)

.PHONY: all clean