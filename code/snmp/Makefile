# SNMP Sub-Agent Makefile
# 基于 net-snmp 5.8 源码构建，兼容 ARM 交叉编译

ARCH ?= x86

ifeq ($(ARCH),arm)
    CROSS_PREFIX := arm-linux-gnueabihf-
    CC := $(CROSS_PREFIX)gcc
    AR := $(CROSS_PREFIX)ar
else
    ARCH := x86
    CC := gcc
    AR := ar
endif

# net-snmp 5.8 安装路径
# x86: /usr/local/xg1x2-snmp/
# ARM: $(SYSROOT)/usr/local/xg1x2-snmp/
NETSNMP_PREFIX ?= /usr/local/xg1x2-snmp

NETSNMP_CFLAGS := -I$(NETSNMP_PREFIX)/include
NETSNMP_LIBS   := -L$(NETSNMP_PREFIX)/lib \
    -lnetsnmpagent -lnetsnmp -lcrypto -lm -lpthread

# UDS 库
UDS_INC := -I../core/inc -I../lib
UDS_LIB := ../lib/libxg1x2_uds.a

CFLAGS := -Wall -Wextra -g \
    $(UDS_INC) \
    $(NETSNMP_CFLAGS) \
    -I./inc

# 架构宏
ifeq ($(ARCH),arm)
    CFLAGS += -DXG_ARCH_ARM=1 -DXG_ARCH_X86=0
else
    CFLAGS += -DXG_ARCH_ARM=0 -DXG_ARCH_X86=1
endif

LDFLAGS := $(NETSNMP_LIBS)

TARGET_DIR := bin/$(ARCH)
TARGET := $(TARGET_DIR)/xg1x2_snmp_subagent
OBJS := src/xg1x2_snmp.o

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJS) $(UDS_LIB)
	mkdir -p $(TARGET_DIR)
	$(CC) -o $@ $^ $(LDFLAGS)
	@echo "Built: $@ (net-snmp 5.8)"

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

$(UDS_LIB):
	$(MAKE) -C ../lib ARCH=$(ARCH)

clean:
	rm -f src/*.o $(TARGET)
