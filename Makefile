CC = gcc
CFLAGS = -Wall

TARGET = sim6502
SOURCES = sim6502.c sim_opcodes.c sim_computer.c breakpoint.c cli.c
OBJECTS = $(SOURCES:.c=.o)

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(OBJECTS) -o $(TARGET)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJECTS) $(TARGET)


