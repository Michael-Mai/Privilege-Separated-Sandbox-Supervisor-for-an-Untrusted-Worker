CC = gcc
CFLAGS = -Wall -Wextra -Werror -O2 -Isrc -MMD -MP
LDLIBS = -lseccomp

SRC = $(wildcard src/*.c)
OBJ = $(SRC:src/%.c=build/%.o)
DEP = $(OBJ:.o=.d)

sandbox: $(OBJ)
	$(CC) $(OBJ) -o $@ $(LDLIBS)

build/%.o: src/%.c
	@mkdir -p build
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf build sandbox

.PHONY: clean

-include $(DEP)