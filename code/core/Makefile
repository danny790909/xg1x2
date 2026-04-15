# Core Service Makefile

# 架构: x86 或 arm
ifdef ARCH
    ifeq ($(ARCH),arm)
        CROSS := arm-linux-gnueabihf-
        CC := $(CROSS)gcc
        AR := $(CROSS)ar
        LD := $(CROSS)gcc
    else
        CC := gcc
        AR := ar
        LD := gcc
    endif
else
    ARCH := x86
    CC := gcc
    AR := ar
    LD := gcc
endif

CFLAGS := -Wall -Wextra \
    -I./inc \
    -I../core/inc \
    -I../driver/inc \
    -I../lib \
    -I../log/inc \
    -I../upgrade/inc

# 架构宏
ifeq ($(ARCH),arm)
    CFLAGS += -DXG_ARCH_ARM=1 -DXG_ARCH_X86=0 -DXG_SIMULATE_MODE=0 -fno-pie
else
    CFLAGS += -DXG_ARCH_ARM=0 -DXG_ARCH_X86=1 -DXG_SIMULATE_MODE=1
endif

ifeq ($(ARCH),arm)
    LDFLAGS := -static -lpthread -lm
else
    LDFLAGS := -static -lpthread -lm
endif

TARGET_DIR := bin/$(ARCH)
TARGET_BIN := $(TARGET_DIR)/xg1x2_core

OBJS := \
    src/xg1x2_core.o \
    src/xg1x2_config.o \
    src/xg1x2_biz.o \
    src/xg1x2_vlan.o \
    src/xg1x2_ntp.o \
    src/xg1x2_watchdog.o \
    src/unpacker.o \
    src/upgrade.o

UDS_LIB := ../lib/libxg1x2_uds.a
GPIO_LIB := ../driver/libxg1x2_gpio.a
LOG_OBJ := ../log/src/xg1x2_log.o
UPG_LIB := ../upgrade/libxg1x2_upgrade.a

.PHONY: all clean

all: $(TARGET_BIN)

$(TARGET_BIN): $(OBJS) $(UDS_LIB) $(GPIO_LIB) $(LOG_OBJ) $(UPG_LIB)
	mkdir -p $(TARGET_DIR)
	$(LD) -o $@ $^ $(LDFLAGS)
	@echo "Built: $@"

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

$(UDS_LIB):
	$(MAKE) -C ../lib ARCH=$(ARCH)

$(GPIO_LIB):
	$(MAKE) -C ../driver ARCH=$(ARCH)

clean:
	rm -f src/*.o $(TARGET_BIN)
