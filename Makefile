CXX = g++
CC = gcc
CXXFLAGS = $(shell fltk-config --cxxflags) -I. -std=c++11
CFLAGS = -Wall -Wextra -g -I.
CFLAGS_GUI = -Wall -Wextra -g -I. -DGUI_MODE
LDFLAGS = $(shell fltk-config --ldflags)

# C Backend Sources
C_SOURCES = scheduler.c file_management.c process.c file_log.c memory.c deadlock.c ui_comp.c

# Object files for menu-based version
C_OBJS_MINIOS = $(C_SOURCES:.c=.minios.o)
# Object files for GUI version
C_OBJS_GUI = $(C_SOURCES:.c=.gui.o)

# GUI Sources
GUI_SOURCE = gui_fltk.cpp
GUI_TARGET = dashboard

# Menu-based target
MINIOS_TARGET = minios

all: $(GUI_TARGET) $(MINIOS_TARGET)

$(GUI_TARGET): $(C_OBJS_GUI) $(GUI_SOURCE)
	$(CXX) $(CXXFLAGS) $(GUI_SOURCE) $(C_OBJS_GUI) $(LDFLAGS) -o $(GUI_TARGET)

$(MINIOS_TARGET): $(C_OBJS_MINIOS) main.c
	$(CC) $(CFLAGS) main.c $(C_OBJS_MINIOS) -o $(MINIOS_TARGET)

%.gui.o: %.c
	$(CC) $(CFLAGS_GUI) -c $< -o $@

%.minios.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f *.o $(GUI_TARGET) $(MINIOS_TARGET)

run: $(GUI_TARGET)
	./$(GUI_TARGET)

.PHONY: all clean run
