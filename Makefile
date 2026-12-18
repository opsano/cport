CC = gcc
CFLAGS = -Wall -g -Wextra
TARGET = cport
OBJS = $(wildcard *.o)
OUT = $(wildcard *.ppm) $(wildcard *.out)

default: $(TARGET)

%.o: %.c $(wildcard *.h)
	$(CC) -c $(CLFAGS) $< -o $@

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) cport.c $(OBJS)

.PHONY: run clean

run: $(TARGET)
	./$(TARGET)

clean:
	rm $(TARGET) $(OBJS) $(OUT)
