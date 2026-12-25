.PHONY: all example test clean

HOST_CC ?= cc
HOST_CFLAGS ?= -std=c11 -O2 -Wall -Wextra -Werror -Wpedantic
TEST_SRC = tests/test_disp_mux.c src/disp_mux.c

ifeq ($(OS),Windows_NT)
  TEST_BIN = tests/test_disp_mux.exe
else
  TEST_BIN = tests/test_disp_mux
endif

all: example

example:
	$(MAKE) -C examples/stm32f030c8

$(TEST_BIN): $(TEST_SRC) inc/disp_mux.h
	$(HOST_CC) $(HOST_CFLAGS) -Iinc $(TEST_SRC) -o $@

test: $(TEST_BIN)
	$(TEST_BIN)

clean:
	$(MAKE) -C examples/stm32f030c8 clean
	$(RM) tests/test_disp_mux tests/test_disp_mux.exe
