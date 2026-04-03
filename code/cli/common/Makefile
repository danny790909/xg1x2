# CLI Common Library Makefile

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
    CFLAGS := -std=gnu99 -Wall -Wextra -I./inc -I../../core/inc -I../../driver/inc -DXG_ARCH_ARM=1 -DXG_ARCH_X86=0 -fno-pie
else
    CFLAGS := -std=gnu99 -Wall -Wextra -I./inc -I../../core/inc -I../../driver/inc -DXG_ARCH_ARM=0 -DXG_ARCH_X86=1
endif

.PHONY: all clean

all: libxg1x2_cli.a

# 编译 config 源（CLI 需要调用 xg_config_* 函数）
CONFIG_SRC := ../../core/src/xg1x2_config.c
CONFIG_OBJ := xg1x2_config.o

$(CONFIG_OBJ): $(CONFIG_SRC)
	$(CC) $(CFLAGS) -c $< -o $@

libxg1x2_cli.a: src/xg1x2_cli.o $(CONFIG_OBJ)
	$(AR) rcs $@ $^
	@echo "Built: $@"

%.o: src/%.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f src/*.o libxg1x2_cli.a
