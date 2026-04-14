# XG1X2 SNMP Agent (Standalone) Makefile
# Target: xg1x2_snmpx

CC_x86    ?= gcc
CC_arm    ?= /usr/bin/arm-linux-gnueabihf-gcc

CFLAGS_x86  := -Wall -Wextra -g -I. -I../../lib -I../../core/inc -DXG_ARCH_X86=1 -DXG_ARCH_ARM=0
LDFLAGS_x86 := -lpthread -lrt

CFLAGS_arm  := -Wall -Wextra -g -I. -I../../lib -I../../core/inc -DXG_ARCH_X86=0 -DXG_ARCH_ARM=1 -static
LDFLAGS_arm := -L../../lib -lxg1x2_uds -lpthread -lrt

SOURCES = xg1x2_snmpx.c snmp_xgx.c ../../lib/xg1x2_uds.c

.PHONY: all clean x86 arm install install_arm

all: x86

x86: $(SOURCES)
	$(CC_x86) $(CFLAGS_x86) -o xg1x2_snmpx $(SOURCES) $(LDFLAGS_x86)
	@echo "=== Built x86: xg1x2_snmpx ==="

arm: xg1x2_snmpx.c snmp_xgx.c
	$(CC_arm) $(CFLAGS_arm) -o xg1x2_snmpx_arm xg1x2_snmpx.c snmp_xgx.c $(LDFLAGS_arm)
	@echo "=== Built ARM: xg1x2_snmpx_arm ==="

install: x86
	mkdir -p ../bin/x86
	cp xg1x2_snmpx ../bin/x86/
	@echo "Installed to ../bin/x86/xg1x2_snmpx"

install_arm: arm
	mkdir -p ../bin/arm
	cp xg1x2_snmpx_arm ../bin/arm/xg1x2_snmpx
	@echo "Installed to ../bin/arm/xg1x2_snmpx"

clean:
	rm -f xg1x2_snmpx xg1x2_snmpx_arm
