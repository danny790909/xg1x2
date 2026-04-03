# Driver Makefile

ifdef ARCH
    ifeq ($(ARCH),arm)
        CC := arm-linux-gnueabihf-gcc
        AR := arm-linux-gnueabihf-ar
    else
        CC := gcc
        AR := ar
    endif
else
    ARCH := x86
    CC := gcc
    AR := ar
endif

ifeq ($(ARCH),arm)
    CFLAGS := -Wall -Wextra -I./inc -I../core/inc -I../log/inc -DXG_ARCH_ARM=1 -fno-pie -DXG_ARCH_X86=0 -DXG_SIMULATE_MODE=0
else
    CFLAGS := -Wall -Wextra -I./inc -I../core/inc -I../log/inc -DXG_ARCH_ARM=0 -DXG_ARCH_X86=1 -DXG_SIMULATE_MODE=1
endif

.PHONY: all clean

all: libxg1x2_gpio.a

libxg1x2_gpio.a: src/xg1x2_gpio.o
	$(AR) rcs $@ $^
	# 验证链接 gpiod（编译时已确认，库本身不直接链接）
	@echo "Built: $@"

%.o: src/%.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f src/*.o libxg1x2_gpio.a
