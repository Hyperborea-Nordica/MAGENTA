CC=gcc
CFLAGS=-O2 -Wall -Wextra -std=c11
LDFLAGS=

TARGET=magenta_cli.exe
SRCS=cli.c magenta.c
OBJS=$(SRCS:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS) $(LDFLAGS)

%.o: %.c std_defs.h
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean

