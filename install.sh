#!/bin/bash
# ═══════════════════════════════════════
#  FWZ Lang — Termux Installer
#  Usage: bash install.sh
# ═══════════════════════════════════════

CYAN="\033[38;2;0;200;255m"
NEON="\033[38;2;0;255;150m"
RED="\033[38;2;255;60;60m"
DIM="\033[38;2;100;100;100m"
RESET="\033[0m"

echo ""
echo -e "${NEON}███████╗██╗    ██╗███████╗"
echo "██╔════╝██║    ██║╚══███╔╝"
echo "█████╗  ██║ █╗ ██║  ███╔╝ "
echo "██╔══╝  ██║███╗██║ ███╔╝  "
echo "██║     ╚███╔███╔╝███████╗"
echo -e "╚═╝      ╚══╝╚══╝ ╚══════╝${RESET}"
echo ""
echo -e "${CYAN}  FWZ Lang Installer — C Edition${RESET}"
echo -e "${DIM}  ────────────────────────────────${RESET}"
echo ""

# ── Step 1: Install dependencies ──
echo -e "${CYAN}[1/4] Installing build tools...${RESET}"

if command -v pkg &>/dev/null; then
    # Termux
    pkg install -y gcc make curl bc 2>/dev/null
    echo -e "${NEON}  ✓ Termux packages installed${RESET}"
elif command -v apt &>/dev/null; then
    sudo apt install -y gcc make curl bc 2>/dev/null
    echo -e "${NEON}  ✓ apt packages installed${RESET}"
else
    echo -e "${RED}  ! Cannot auto-install. Please install: gcc make curl bc${RESET}"
fi

# ── Step 2: Build ──
echo ""
echo -e "${CYAN}[2/4] Building FWZ from source...${RESET}"
make clean 2>/dev/null
make all

if [ ! -f "./fwz" ]; then
    echo -e "${RED}  ✗ Build failed. Check gcc is installed.${RESET}"
    exit 1
fi

echo -e "${NEON}  ✓ Build successful${RESET}"

# ── Step 3: Install binary ──
echo ""
echo -e "${CYAN}[3/4] Installing binary...${RESET}"

# Detect Termux PREFIX
if [ -n "$PREFIX" ]; then
    BINDIR="$PREFIX/bin"
else
    BINDIR="$HOME/.local/bin"
    mkdir -p "$BINDIR"
    # Add to PATH if needed
    if ! echo "$PATH" | grep -q "$BINDIR"; then
        echo "export PATH=\"\$HOME/.local/bin:\$PATH\"" >> ~/.bashrc
        echo "export PATH=\"\$HOME/.local/bin:\$PATH\"" >> ~/.profile 2>/dev/null
        echo -e "${DIM}  ! Added ~/.local/bin to PATH in .bashrc${RESET}"
    fi
fi

cp ./fwz "$BINDIR/fwz"
chmod +x "$BINDIR/fwz"
echo -e "${NEON}  ✓ Installed to: $BINDIR/fwz${RESET}"

# ── Step 4: Create module dir ──
echo ""
echo -e "${CYAN}[4/4] Setting up module directory...${RESET}"

mkdir -p "$HOME/.fwz/modules"
mkdir -p "$HOME/.fwz/examples"

# Copy example scripts
if [ -d "./examples" ]; then
    cp ./examples/*.fwz "$HOME/.fwz/examples/" 2>/dev/null
fi

echo -e "${NEON}  ✓ Module dir: $HOME/.fwz/modules/${RESET}"

# ── Done ──
echo ""
echo -e "${NEON}  ══════════════════════════════════${RESET}"
echo -e "${NEON}  ✓ FWZ Lang installed successfully!${RESET}"
echo -e "${NEON}  ══════════════════════════════════${RESET}"
echo ""
echo -e "${CYAN}  HOW TO USE:${RESET}"
echo -e "${DIM}  ────────────────────────────────────${RESET}"
echo -e "  ${CYAN}fwz${RESET}                    — REPL режим"
echo -e "  ${CYAN}fwz script.fwz${RESET}         — запустить скрипт"
echo -e "  ${CYAN}fwz install modname${RESET}    — установить модуль"
echo -e "  ${CYAN}fwz --help${RESET}             — помощь"
echo ""
echo -e "${DIM}  Modules stored in: $HOME/.fwz/modules/${RESET}"
echo ""
echo -e "  Try: ${NEON}fwz${RESET}"
echo ""
