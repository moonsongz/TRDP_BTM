# ===== i.MX6 SoloX Makefile (Cortex-A9/NEON/VFPv3, hard-float ARMHF) =====
# - Mode A: Yocto SDK environment sourced (recommended)
#           * Uses SDKTARGETSYSROOT and TARGET_PREFIX (e.g., arm-poky-linux-gnueabi-)
#           * Toolchain embeds proper sysroot/arch flags
# - Mode B: Manual setup (no env sourced)
#           * Set SDK_ROOT, TRIPLE, and SYSROOT explicitly for cortexa9t2hf-neon
#   2025-08-16, refined by R

# ---------- Mode A: detect Yocto SDK ----------
ifdef SDKTARGETSYSROOT
SYSROOT         := $(SDKTARGETSYSROOT)
CROSS_COMPILE   ?= $(TARGET_PREFIX)
CC              ?= $(CROSS_COMPILE)gcc
AR              ?= $(CROSS_COMPILE)ar
STRIP           ?= $(CROSS_COMPILE)strip

CFLAGS_SYSROOT  :=
LDFLAGS_SYSROOT :=
# Yocto-provided CC already includes arch/mfpu/mfloat-abi etc.
CFLAGS_ARCH     :=

else
# ---------- Mode B: manual setting ----------
# Adjust SDK_ROOT to your installed SDK path
SDK_ROOT        ?= /opt/fsl-imx-fb/6.6-scarthgap
HOST_BINDIR     ?= $(SDK_ROOT)/sysroots/x86_64-pokysdk-linux/usr/bin
# Note: On Yocto, the hard-float tool prefix is commonly 'arm-poky-linux-gnueabi-'
# even when targeting *hf* sysroots. This is not a typo.
TRIPLE          ?= arm-poky-linux-gnueabi
SYSROOT         ?= $(SDK_ROOT)/sysroots/cortexa9t2hf-neon-poky-linux-gnueabi
CC              := $(HOST_BINDIR)/$(TRIPLE)/$(TRIPLE)-gcc
AR              := $(HOST_BINDIR)/$(TRIPLE)/$(TRIPLE)-ar
STRIP           := $(HOST_BINDIR)/$(TRIPLE)/$(TRIPLE)-strip

CFLAGS_SYSROOT  := --sysroot=$(SYSROOT)
LDFLAGS_SYSROOT := --sysroot=$(SYSROOT)

# i.MX6 SoloX (Cortex-A9, hard-float, NEON/VFPv3)
# Either '-mfpu=neon' or '-mfpu=neon-vfpv3' are valid; pick the more explicit one.
CFLAGS_ARCH     := -mcpu=cortex-a9 -mfpu=neon-vfpv3 -mfloat-abi=hard
endif

# ---------- Target / Sources ----------
TARGET          ?= btmappR
SRCS            := $(wildcard *.c)
OBJS            := $(SRCS:.c=.o)
INCLUDES        := -I.
PREFIX          ?= /usr/local

# ---------- Flags (common) ----------
CFLAGS_COMMON   := -O2 -g -pipe -Wall -Wextra -ffunction-sections -fdata-sections \
                   -Wno-comment
#CFLAGS          := $(CFLAGS_SYSROOT) $(CFLAGS_COMMON) $(CFLAGS_ARCH) $(INCLUDES)

# Help linker find sysroot libs when not fully resolved by specs (safe no-op on Mode A)
#LDFLAGS         := $(LDFLAGS_SYSROOT) -Wl,--gc-sections
CFLAGS          := $(CFLAGS_SYSROOT) $(CFLAGS_COMMON) $(CFLAGS_ARCH) $(INCLUDES) $(CFLAGS_EXTRA)
LDFLAGS         := $(LDFLAGS_SYSROOT) -Wl,--gc-sections $(LDFLAGS_EXTRA)
# Optional: Add an rpath-link to speed up resolution in Mode B
ifdef SYSROOT
LDFLAGS         += -Wl,-rpath-link=$(SYSROOT)/lib -Wl,-rpath-link=$(SYSROOT)/usr/lib
endif

# Add libs as needed
LDLIBS          ?= # e.g., -lpthread -lm -lrt

# (Optional) pkg-config through sysroot
export PKG_CONFIG_SYSROOT_DIR ?= $(SYSROOT)
export PKG_CONFIG_PATH        ?= $(SYSROOT)/usr/lib/pkgconfig:$(SYSROOT)/usr/share/pkgconfig
export PKG_CONFIG_LIBDIR      ?= $(SYSROOT)/usr/lib/pkgconfig

# ---------- Rules ----------
.PHONY: all clean distclean install strip print-vars

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^ $(LDLIBS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

install: $(TARGET)
	install -d $(DESTDIR)$(PREFIX)/bin
	install -m 0755 $(TARGET) $(DE:STDIR)$(PREFIX)/bin/

strip: $(TARGET)
	$(STRIP) $(TARGET)

clean:
	$(RM) $(OBJS) $(TARGET)

cp :
	cp $(TARGET) /srv/tftp

distclean: clean

print-vars:
	@echo "Mode           : $(if $(SDKTARGETSYSROOT),Yocto-ENV,Manual)"; \
	echo "CC             : $(CC)"; \
	echo "SYSROOT        : $(SYSROOT)"; \
	echo "TRIPLE         : $(TRIPLE)"; \
	echo "SRCS           : $(SRCS)"; \
	echo "CFLAGS         : $(CFLAGS)"; \
	echo "LDFLAGS        : $(LDFLAGS)"; \
	echo "LDLIBS         : $(LDLIBS)"





