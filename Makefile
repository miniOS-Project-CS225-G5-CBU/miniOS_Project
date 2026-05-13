CXX = g++
CC = gcc
CXXFLAGS = $(shell fltk-config --cxxflags) -I.
CFLAGS = -Wall -Wextra -g -I.
CFLAGS_GUI = -Wall -Wextra -g -I. -DGUI_MODE
LDFLAGS = $(shell fltk-config --ldflags)

# C Backend Sources
C_SOURCES = scheduler.c file_management.c process.c file_log.c memory.c deadlock.c ui_comp.c
C_OBJS = $(C_SOURCES:.c=.o)

# GUI Sources
GUI_SOURCE = gui_fltk.cpp
GUI_TARGET = dashboard

all: $(GUI_TARGET)

$(GUI_TARGET): $(C_OBJS) $(GUI_SOURCE)
	$(CXX) $(CXXFLAGS) $(GUI_SOURCE) $(C_OBJS) $(LDFLAGS) -o $(GUI_TARGET)

%.o: %.c
	$(CC) $(CFLAGS_GUI) -c $< -o $@

clean:
	rm -f *.o $(GUI_TARGET)

run: $(GUI_TARGET)
	./$(GUI_TARGET)

.PHONY: all clean run
