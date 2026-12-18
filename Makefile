CC = gcc
CFLAGS = -Wall -g -Wextra
TARGET = cport
OBJS = model.o raster.o vecmath.o
OUT = $(wildcard *.ppm) $(wildcard *.out)

default: $(TARGET)

%.o: %.c $(wildcard *.h)
	$(CC) -c $(CLFAGS) $< -o $@

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) cport.c $(OBJS)

.PHONY: run clean

run: $(TARGET)
	./$(TARGET)
	feh *.ppm
	
clean:
	rm $(TARGET) $(OBJS) $(OUT)
