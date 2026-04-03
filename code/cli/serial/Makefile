# CLI Serial Makefile

ifdef ARCH
    ifeq ($(ARCH),arm)
        CC := arm-linux-gnueabihf-gcc
    else
        CC := gcc
    endif
else
    ARCH := x86
    CC := gcc
endif

ifeq ($(ARCH),arm)
    CFLAGS := -Wall -Wextra -I./inc -I../../core/inc -I../common/inc -DXG_ARCH_ARM=1 -DXG_ARCH_X86=0 -fno-pie
else
    CFLAGS := -Wall -Wextra -I./inc -I../../core/inc -I../common/inc -DXG_ARCH_ARM=0 -DXG_ARCH_X86=1
endif

ifeq ($(ARCH),arm)
    LDFLAGS := -static -lpthread
else
    LDFLAGS := -static -lpthread
endif

CLI_COMMON   := ../common/libxg1x2_cli.a
GPIO_LIB     := ../../driver/libxg1x2_gpio.a
TARGET_DIR  := bin/$(ARCH)

.PHONY: all clean

all: $(TARGET_DIR)/xg1x2_cli_serial

$(TARGET_DIR)/xg1x2_cli_serial: src/xg1x2_cli_serial.o $(CLI_COMMON) $(GPIO_LIB)
	mkdir -p $(TARGET_DIR)
	$(CC) -o $@ $^ $(LDFLAGS)
	@echo "Built: $@"

$(CLI_COMMON):
	$(MAKE) -C ../common ARCH=$(ARCH)

%.o: src/%.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
