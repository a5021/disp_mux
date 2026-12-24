.PHONY: all example clean

all: example

example:
	$(MAKE) -C examples/stm32f030c8

clean:
	$(MAKE) -C examples/stm32f030c8 clean
