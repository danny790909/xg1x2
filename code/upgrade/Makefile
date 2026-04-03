# Upgrade Module Makefile
# 支持 x86 本地编译和 ARM 交叉编译

ifdef ARCH
    ifeq ($(ARCH),arm)
        CC := arm-linux-gnueabihf-gcc
        AR := arm-linux-gnueabihf-ar
        CFLAGS := -std=gnu99 -Wall -Wextra -g \
            -I./inc -I../core/inc -I../driver/inc \
            -DXG_ARCH_ARM=1 -DXG_ARCH_X86=0
    else
        CC := gcc
        AR := ar
        CFLAGS := -std=gnu99 -Wall -Wextra -g \
            -I./inc -I../core/inc -I../driver/inc \
            -DXG_ARCH_ARM=0 -DXG_ARCH_X86=1
    endif
else
    ARCH := x86
    CC := gcc
    AR := ar
    CFLAGS := -std=gnu99 -Wall -Wextra -g \
        -I./inc -I../core/inc -I../driver/inc \
        -DXG_ARCH_ARM=0 -DXG_ARCH_X86=1
endif

LDFLAGS := -lpthread


TARGET_LIB := libxg1x2_upgrade.a
OBJS := src/xg1x2_upgrade.o \
        src/lx_unpacker.o \
        src/lx_upgrade.o

.PHONY: all clean

all: $(TARGET_LIB)
	@echo "Built: $(TARGET_LIB)"

$(TARGET_LIB): $(OBJS)
	$(AR) rcs $@ $^
	@echo "Built: $@"

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET_LIB)
