# UDS Communication Library Makefile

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
    CFLAGS := -Wall -Wextra -I../core/inc -DXG_ARCH_ARM=1 -fno-pie -DXG_ARCH_X86=0
else
    CFLAGS := -Wall -Wextra -I../core/inc -DXG_ARCH_ARM=0 -DXG_ARCH_X86=1
endif

TARGET_LIB := libxg1x2_uds.a
OBJS := xg1x2_uds.o

.PHONY: all clean

all: $(TARGET_LIB)

$(TARGET_LIB): $(OBJS)
	$(AR) rcs $@ $^
	@echo "Built: $@"

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET_LIB)
