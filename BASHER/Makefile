CC ?= gcc
CFLAGS ?= -Wall -Wextra -Werror -std=gnu2x -D_POSIX_C_SOURCE=200809L
DEBUGFLAGS ?= -g -fsanitize=address,undefined
CPPFLAGS ?= -I./src

SRCS := $(wildcard src/*.c)
OBJS := $(SRCS:.c=.o)
TARGET := basher

.PHONY: all debug clean

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $(CPPFLAGS) -o $@ $(OBJS)

debug: CFLAGS := $(CFLAGS) $(DEBUGFLAGS)
debug: $(TARGET)

%.o: %.c
	$(CC) $(CFLAGS) $(CPPFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)
