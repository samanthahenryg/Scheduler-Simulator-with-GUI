CC = gcc
CFLAGS = -Iinclude -Wall -g
SRC = src
OBJ = $(SRC)/algorithms.c $(SRC)/metrics.c $(SRC)/scheduler.c

all: scheduler

scheduler: $(SRC)/algorithms.c $(SRC)/metrics.c $(SRC)/scheduler.c include/scheduler.h
	$(CC) $(CFLAGS) -o scheduler $(SRC)/algorithms.c $(SRC)/metrics.c $(SRC)/scheduler.c

ncurses_gui:
	$(CC) $(CFLAGS) -o gui_ncurses $(SRC)/gui_ncurses.c -lncurses

clean:
	rm -f scheduler gui_ncurses
