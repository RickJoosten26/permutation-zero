APP_NAME = Zero-plain-OPTIMIZED
APP_SRC = $(APP_NAME).c
APP_OBJ = $(APP_NAME).o
APP_BIN = $(APP_NAME).bin

PREFIX  ?= arm-none-eabi
CC      = $(PREFIX)-gcc
LD      = $(PREFIX)-gcc
OBJCOPY = $(PREFIX)-objcopy
OBJDUMP = $(PREFIX)-objdump
GDB     = $(PREFIX)-gdb
OPENCM3_DIR = libopencm3

DEFINES    = -DSTM32F4

LDSCRIPT   = common/stm32f407x6.ld
LIBNAME    = opencm3_stm32f4
ARCH_FLAGS = -mthumb -mcpu=cortex-m4 -mfloat-abi=hard -mfpu=fpv4-sp-d16
OBJS       = common/stm32f4_wrapper.o

CFLAGS      += $(DEFINES) $(ARCH_FLAGS) -O3 \
           -Wall -Wextra -Wimplicit-function-declaration \
           -Wredundant-decls -Wmissing-prototypes -Wstrict-prototypes \
           -Wundef -Wshadow \
           -I$(OPENCM3_DIR)/include \
           -fno-common -MD
LDFLAGS     += --static -Wl,--start-group -lc -lgcc -lnosys -Wl,--end-group \
           -T$(LDSCRIPT) -nostartfiles -Wl,--gc-sections,--print-gc-sections \
           $(ARCH_FLAGS) \
           -L$(OPENCM3_DIR)/lib

.PHONY: all clean libopencm3

all: $(APP_BIN)

libopencm3:
	$(MAKE) -C $(OPENCM3_DIR)

$(APP_BIN): $(APP_NAME).elf
	$(OBJCOPY) -Obinary $^ $@

$(APP_NAME).elf: $(APP_OBJ) $(OBJS) $(LDSCRIPT) libopencm3
	$(LD) -o $@ $(APP_OBJ) $(OBJS) $(LDFLAGS) -l$(LIBNAME)

%.o: %.c
	$(CC) $(CFLAGS) -o $@ -c $<

clean:
	find . -name \*.o -type f -exec rm -f {} \;
	find . -name \*.d -type f -exec rm -f {} \;
	rm -f *.elf
	rm -f *.bin
	$(MAKE) -C $(OPENCM3_DIR) clean