ARCH            = x86_64
SRCDIR          = src
OBJS            = $(SRCDIR)/repair-refind.o $(SRCDIR)/console.o $(SRCDIR)/filesystem.o $(SRCDIR)/crc32.o
TARGET          = repair-refind.efi
ESPTARGET	    = /boot/efi

EFIINC          = /usr/include/efi
EFIINCS         = -I$(EFIINC) -I$(EFIINC)/$(ARCH) -I$(EFIINC)/protocol
LIB             = /usr/lib
EFILIB          = /usr/lib
EFI_CRT_OBJS    = $(EFILIB)/crt0-efi-$(ARCH).o
EFI_LDS         = $(EFILIB)/elf_$(ARCH)_efi.lds

# -fno-stack-protector: Disable stack protection to reduce binary size (EFI limits)
# -fpic: Position-independent code for shared objects
# -fshort-wchar: wchar_t is 2 bytes in UEFI spec
# -mno-red-zone: Disable red zone as UEFI does not support it
# -Wall: Enable all warnings
CFLAGS          = $(EFIINCS) -fno-stack-protector -fpic -fshort-wchar -mno-red-zone -Wall

ifeq ($(ARCH),x86_64)
  CFLAGS += -DEFI_FUNCTION_WRAPPER
endif

# Debug build: add DEBUG_BUILD flag for verbose output
ifdef DEBUG
  CFLAGS += -DDEBUG_BUILD -g
endif

# -nostdlib: Do not use standard lib (not available in UEFI environment)
# -znocombreloc: No combining of relocation sections (required for EFI binaries)
# -T $(EFI_LDS): Linker script for EFI memory layout and sections
# -shared: shared object is required for EFI modules
# -Bsymbolic: Bind global symbols to the definition within the shared object
LDFLAGS         = -nostdlib -znocombreloc -T $(EFI_LDS) -shared -Bsymbolic -L $(EFILIB) -L $(LIB) $(EFI_CRT_OBJS)

all: $(TARGET)


repair-refind.so: $(OBJS)
	ld $(LDFLAGS) $(OBJS) -o $@ -lefi -lgnuefi

$(SRCDIR)/%.o: $(SRCDIR)/%.c
	$(CC) $(CFLAGS) -c $< -o $@

%.efi: %.so
	objcopy -j .text -j .sdata -j .data -j .rodata -j .dynamic \
	    -j .dynsym  -j .rel -j .rela -j .reloc \
	    --target=efi-app-$(ARCH) $^ $@

clean:
	rm -f $(TARGET) repair-refind.so $(OBJS)

install: $(TARGET)
	mkdir -p $(ESPTARGET)/EFI/repair
	cp $(TARGET) $(ESPTARGET)/EFI/repair/

debug:
	$(MAKE) DEBUG=1 all

.PHONY: all clean install debug
