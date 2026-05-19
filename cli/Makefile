CC = gcc
CFLAGS = -Wall -Wextra -g
SOURCES = scheduler.c file_management.c process.c file_log.c main.c memory.c deadlock.c ui_comp.c
TARGET = miniOS

$(TARGET): $(SOURCES)
	$(CC) $(CFLAGS) -o $(TARGET) $(SOURCES)

clean:
	rm -f $(TARGET)

run:./$(TARGET)

.PHONY: all clean run

all: $(TARGET)
