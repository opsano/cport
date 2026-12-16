CC = gcc
CFLAGS = -Wall -g
TARGET = cport
OBJS = $(wildcard *.o)

default: $(TARGET)

%.o: %.c %.h 

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS)

.PHONY: run clean

run: $(TARGET)
	./$(TARGET)

clean:
	rm $(TARGET) $(OBJS)
