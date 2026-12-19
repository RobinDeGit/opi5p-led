ifneq ($(KERNELRELEASE),)
obj-m := opi5p_led.o
else
KDIR ?= /lib/modules/$(shell uname -r)/build
.PHONY: all module preflight clean
all: module ledctl opi5p-led.dtbo

module:
	$(MAKE) -C "$(KDIR)" M="$(CURDIR)" modules

ledctl: ledctl.c led_ioctl.h
	$(CC) $(CFLAGS) -std=c11 -Wall -Wextra -O2 -o $@ ledctl.c

opi5p-led.dtbo: opi5p-led.dts
	dtc -@ -I dts -O dtb -o $@ $<

preflight: opi5p-led.dtbo
	sh preflight.sh

clean:
	$(MAKE) -C "$(KDIR)" M="$(CURDIR)" clean
	rm -f ledctl opi5p-led.dtbo
endif
