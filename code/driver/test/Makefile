# GPIO Test Program Makefile

CC := gcc
CFLAGS := -Wall -Wextra -I../inc -I../../core/inc -DXG_SIMULATE_MODE=1
LDFLAGS := -lpthread -L.. -lxg1x2_gpio

TARGET := gpio_test
OBJS := gpio_test.o

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)
	@echo "Built: $@"

clean:
	rm -f $(TARGET)
