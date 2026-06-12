CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -O2
LIBS = -lncurses

TARGET = graphics_editor
OBJS = main.o graphics.o

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS) $(LIBS)

%.o: %.c graphics.h
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(TARGET) $(OBJS)

.PHONY: all clean
