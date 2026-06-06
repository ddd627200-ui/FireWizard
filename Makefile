# FWZ Lang — Makefile
# Works on: Linux, macOS, Termux (Android ARM64)

CC      = gcc
CFLAGS  = -O2 -Wall -Wno-unused-result -Wno-deprecated-declarations
LIBS    = -lm
TARGET  = fwz
SRCDIR  = src
SRCS    = $(SRCDIR)/main.c \
          $(SRCDIR)/utils.c \
          $(SRCDIR)/visuals.c \
          $(SRCDIR)/modules.c \
          $(SRCDIR)/executor.c

all: $(TARGET)

$(TARGET): $(SRCS)
	$(CC) $(CFLAGS) -o $(TARGET) $(SRCS) $(LIBS)
	@echo ""
	@echo "  ✓ FWZ built successfully: ./fwz"
	@echo ""

install: $(TARGET)
	@mkdir -p $(HOME)/.fwz/modules
	@cp $(TARGET) $(PREFIX)/bin/fwz 2>/dev/null || cp $(TARGET) /usr/local/bin/fwz 2>/dev/null || \
		(mkdir -p $(HOME)/.local/bin && cp $(TARGET) $(HOME)/.local/bin/fwz && \
		echo "  ! Add ~/.local/bin to your PATH")
	@echo "  ✓ Installed: fwz"

uninstall:
	rm -f $(PREFIX)/bin/fwz /usr/local/bin/fwz $(HOME)/.local/bin/fwz

clean:
	rm -f $(TARGET)

# Termux specific — PREFIX is set by Termux automatically
termux: CFLAGS += -DTERMUX
termux: all

.PHONY: all install uninstall clean termux
