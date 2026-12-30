CC 					= gcc
CFLAGS 			= -std=c89 -Wall -Wextra -Wpedantic -g
CPPFLAGS 		= -Iinclude

TARGET 			= build/myshell
SRCS 				= src/main.c src/util.c src/darray.c
# SRCS 				= $(wildcard src/*.c)
# OBJS 				= $(SRCS:.c=.o)
OBJS 				= $(patsubst src/%.c,build/%.o,$(SRCS))

TOK_TARGET 	= build/tok
TOK_OBJS 		= build/tokenizer_test.o build/util.o build/darray.o

LDFLAGS 		=
LDLIBS 			=

.PHONY: all tok clean run runtok

all: $(TARGET)

run: $(TARGET)
	./$(TARGET)

tok: $(TOK_TARGET)

runtok: $(TOK_TARGET)
	./$(TOK_TARGET)

$(TARGET): $(OBJS)
	$(CC) $(LDFLAGS) $^ $(LDLIBS) -o $@

$(TOK_TARGET): $(TOK_OBJS)
	$(CC) $(LDFLAGS) $^ $(LDLIBS) -o $@

build/tokenizer_test.o: tests/tokenizer_test.c src/tokenizer.c include/util.h include/darray.h | build
	$(CC) $(CFLAGS) $(CPPFLAGS) -c $< -o $@

build/%.o: src/%.c | build
	$(CC) $(CFLAGS) $(CPPFLAGS) -c $< -o $@

build/util.o: include/util.h

build/darray.o: include/darray.h

build:
	mkdir -p $@

clean:
	rm -f $(OBJS) $(TARGET)
	rm -f $(TOK_OBJS) $(TOK_TARGET)
