# Log Module Makefile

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
    CFLAGS := -Wall -Wextra -I./inc -I../core/inc -I../lib -DXG_ARCH_ARM=1 -DXG_ARCH_X86=0
else
    CFLAGS := -Wall -Wextra -I./inc -I../core/inc -I../lib -DXG_ARCH_ARM=0 -DXG_ARCH_X86=1
endif

LDFLAGS := -lpthread

OBJS := src/xg1x2_log.o

.PHONY: all clean

all: $(OBJS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f src/*.o
