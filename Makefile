.PHONY: all example test clean

HOST_CC ?= cc
HOST_CFLAGS ?= -std=c11 -O2 -Wall -Wextra -Werror -Wpedantic
TEST_SRC = tests/test_disp_mux.c src/disp_mux.c

ifeq ($(OS),Windows_NT)
  EXE = .exe
else
  EXE =
endif
TEST_BIN = tests/test_disp_mux$(EXE)
BOARD_TEST_BIN = tests/test_board_display$(EXE)

all: example

example:
	$(MAKE) -C examples/stm32f030c8

$(TEST_BIN): $(TEST_SRC) inc/disp_mux.h tests/check.h
	$(HOST_CC) $(HOST_CFLAGS) -Iinc $(TEST_SRC) -o $@

$(BOARD_TEST_BIN): tests/test_board_display.c tests/check.h tests/mock/stm32f0xx.h \
		examples/stm32f030c8/src/board_display.c \
		examples/stm32f030c8/inc/board_display.h src/disp_mux.c inc/disp_mux.h
	$(HOST_CC) $(HOST_CFLAGS) -Itests/mock -Iinc \
		-Iexamples/stm32f030c8/inc tests/test_board_display.c src/disp_mux.c -o $@

test: $(TEST_BIN) $(BOARD_TEST_BIN)
	$(TEST_BIN)
	$(BOARD_TEST_BIN)

clean:
	$(MAKE) -C examples/stm32f030c8 clean
	$(RM) tests/test_disp_mux tests/test_disp_mux.exe \
		tests/test_board_display tests/test_board_display.exe
