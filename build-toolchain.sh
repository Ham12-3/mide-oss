#!/usr/bin/env bash
# =============================================================================
# NovOS cross-compiler builder
# Builds i686-elf-gcc + i686-elf-binutils and installs to $HOME/opt/cross
# Run once; takes ~15-25 minutes depending on CPU.
# =============================================================================
set -e

TARGET=i686-elf
PREFIX="$HOME/opt/cross"
BINUTILS_VER=2.41
GCC_VER=13.2.0
BUILD_DIR=/tmp/novos-toolchain

export PATH="$PREFIX/bin:$PATH"

echo "==> Cross-compiler target : $TARGET"
echo "==> Install prefix        : $PREFIX"
echo "==> binutils              : $BINUTILS_VER"
echo "==> gcc                   : $GCC_VER"
echo ""

mkdir -p "$BUILD_DIR" "$PREFIX"
cd "$BUILD_DIR"

# ── Download ──────────────────────────────────────────────────────────────────
if [ ! -f "binutils-$BINUTILS_VER.tar.xz" ]; then
    echo "==> Downloading binutils $BINUTILS_VER ..."
    wget -q --show-progress \
        "https://ftp.gnu.org/gnu/binutils/binutils-$BINUTILS_VER.tar.xz"
fi

if [ ! -f "gcc-$GCC_VER.tar.xz" ]; then
    echo "==> Downloading gcc $GCC_VER ..."
    wget -q --show-progress \
        "https://ftp.gnu.org/gnu/gcc/gcc-$GCC_VER/gcc-$GCC_VER.tar.xz"
fi

# ── binutils ─────────────────────────────────────────────────────────────────
if ! command -v "$TARGET-ld" &>/dev/null; then
    echo ""
    echo "==> Building binutils $BINUTILS_VER ..."
    tar xf "binutils-$BINUTILS_VER.tar.xz"
    mkdir -p build-binutils && cd build-binutils
    "../binutils-$BINUTILS_VER/configure" \
        --target="$TARGET" \
        --prefix="$PREFIX" \
        --with-sysroot \
        --disable-nls \
        --disable-werror \
        2>&1 | tail -3
    make -j"$(nproc)" 2>&1 | tail -3
    make install        2>&1 | tail -3
    cd ..
    echo "==> binutils installed."
else
    echo "==> binutils already installed, skipping."
fi

# ── gcc ──────────────────────────────────────────────────────────────────────
if ! command -v "$TARGET-gcc" &>/dev/null; then
    echo ""
    echo "==> Building gcc $GCC_VER (this takes a while) ..."
    tar xf "gcc-$GCC_VER.tar.xz"
    mkdir -p build-gcc && cd build-gcc
    "../gcc-$GCC_VER/configure" \
        --target="$TARGET" \
        --prefix="$PREFIX" \
        --disable-nls \
        --enable-languages=c \
        --without-headers \
        2>&1 | tail -3
    make -j"$(nproc)" all-gcc all-target-libgcc 2>&1 | tail -3
    make install-gcc install-target-libgcc       2>&1 | tail -3
    cd ..
    echo "==> gcc installed."
else
    echo "==> gcc already installed, skipping."
fi

# ── Verify ────────────────────────────────────────────────────────────────────
echo ""
echo "==> Verifying toolchain ..."
"$PREFIX/bin/$TARGET-gcc" --version | head -1
"$PREFIX/bin/$TARGET-ld"  --version | head -1

echo ""
echo "======================================================"
echo " Done!  Add this to your shell profile:"
echo ""
echo "   export PATH=\"\$HOME/opt/cross/bin:\$PATH\""
echo ""
echo " Then build NovOS with:  make"
echo "======================================================"
