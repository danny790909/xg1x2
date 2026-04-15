ARCH ?= x86
CC ?= gcc
AR ?= ar
LD ?= gcc

.PHONY: all clean

all:
	@$(MAKE) -C lib          ARCH=$(ARCH) CC="$(CC)" AR="$(AR)"
	@$(MAKE) -C log         ARCH=$(ARCH) CC="$(CC)" AR="$(AR)"
	@$(MAKE) -C driver      ARCH=$(ARCH) CC="$(CC)" AR="$(AR)"
	@$(MAKE) -C upgrade     ARCH=$(ARCH) CC="$(CC)" AR="$(AR)"
	@$(MAKE) -C core        ARCH=$(ARCH) CC="$(CC)" AR="$(AR)"
	@$(MAKE) -C cli/common  ARCH=$(ARCH) CC="$(CC)" AR="$(AR)"
	@$(MAKE) -C cli/serial  ARCH=$(ARCH) CC="$(CC)" AR="$(AR)"
	@$(MAKE) -C cli/net     ARCH=$(ARCH) CC="$(CC)" AR="$(AR)"

clean:
	@$(MAKE) -C lib         clean ARCH=$(ARCH)
	@$(MAKE) -C log         clean ARCH=$(ARCH)
	@$(MAKE) -C driver      clean ARCH=$(ARCH)
	@$(MAKE) -C upgrade     clean ARCH=$(ARCH)
	@$(MAKE) -C core        clean ARCH=$(ARCH)
	@$(MAKE) -C cli/common  clean ARCH=$(ARCH)
	@$(MAKE) -C cli/serial  clean ARCH=$(ARCH)
	@$(MAKE) -C cli/net     clean ARCH=$(ARCH)
