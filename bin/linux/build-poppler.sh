#!/usr/bin/env bash
# Builds poppler-qt6 as static libraries, for Linux distributions that do not package it (Ubuntu 22.04, Mint 21).
# Tabliato links them statically: the .deb ships no Poppler library and depends only on the system Qt.
#
#   bin/linux/build-poppler.sh [--clean]
#
# Output: build-deps/poppler-qt6 (install prefix, with lib/pkgconfig/poppler-qt6.pc).
# Configure Tabliato with -DPOPPLER_QT6_PREFIX=<that folder> (build-deb.sh does it).
#
# Environment overrides: POPPLER_VERSION (default 22.02.0, the version Ubuntu 22.04 ships for Qt 5),
# QT_DIR (a Qt 6 prefix; default: the system Qt 6).

set -euo pipefail
umask 022

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
DEPS="$ROOT/build-deps"
VERSION="${POPPLER_VERSION:-22.02.0}"
SRC="$DEPS/poppler-$VERSION"
BUILD="$DEPS/poppler-$VERSION-build"
PREFIX="$DEPS/poppler-qt6"
TARBALL="$DEPS/poppler-$VERSION.tar.xz"
URL="https://poppler.freedesktop.org/poppler-$VERSION.tar.xz"

step() { printf '\n\033[1;32m==> %s\033[0m\n' "$*"; }
fail() { printf '\033[1;31mError: %s\033[0m\n' "$*" >&2; exit 1; }

for arg in "$@"; do
    case "$arg" in
        --clean)   rm -rf "$SRC" "$BUILD" "$PREFIX" ;;
        -h|--help) sed -n '2,11p' "${BASH_SOURCE[0]}" | sed 's/^# \{0,1\}//'; exit 0 ;;
        *) fail "Unknown option: $arg" ;;
    esac
done

if [[ -f "$PREFIX/lib/pkgconfig/poppler-qt6.pc" ]]; then
    echo "poppler-qt6 $VERSION already built in $PREFIX (--clean to rebuild)"
    exit 0
fi

for tool in cmake ninja curl tar pkg-config; do
    command -v "$tool" >/dev/null || fail "$tool not found"
done

mkdir -p "$DEPS"
if [[ ! -f "$TARBALL" ]]; then
    step "Downloading poppler $VERSION"
    curl -fL --retry 3 -o "$TARBALL.part" "$URL"
    mv "$TARBALL.part" "$TARBALL"
fi
if [[ ! -d "$SRC" ]]; then
    tar -xf "$TARBALL" -C "$DEPS"
fi

qt_prefix=()
[[ -n "${QT_DIR:-}" ]] && qt_prefix=(-DCMAKE_PREFIX_PATH="$QT_DIR")

# Only the core and the Qt 6 frontend. Tabliato displays LilyPond PDFs (vector text, no embedded JPEG2000 images,
# no colour profiles, no signatures): the optional backends are left out, which also keeps the link dependencies
# to freetype, fontconfig, libjpeg, libpng and zlib, all part of a desktop installation. libtiff (only used to write
# TIFF files) is left out too: its package name changed in Ubuntu 24.04 (libtiff5 -> libtiff6), the .deb would not install.
step "Configuring poppler $VERSION (static, Qt 6 only)"
cmake -S "$SRC" -B "$BUILD" -G Ninja "${qt_prefix[@]}" \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX="$PREFIX" \
    -DCMAKE_INSTALL_LIBDIR=lib \
    -DCMAKE_POSITION_INDEPENDENT_CODE=ON \
    -DBUILD_SHARED_LIBS=OFF \
    -DENABLE_QT5=OFF -DENABLE_QT6=ON \
    -DENABLE_CPP=OFF -DENABLE_GLIB=OFF -DENABLE_GOBJECT_INTROSPECTION=OFF \
    -DENABLE_UTILS=OFF -DENABLE_UNSTABLE_API_ABI_HEADERS=OFF \
    -DENABLE_LIBOPENJPEG=none -DENABLE_CMS=none -DENABLE_LIBCURL=OFF -DENABLE_NSS3=OFF -DENABLE_BOOST=OFF \
    -DBUILD_GTK_TESTS=OFF -DBUILD_QT5_TESTS=OFF -DBUILD_QT6_TESTS=OFF -DBUILD_CPP_TESTS=OFF -DBUILD_MANUAL_TESTS=OFF \
    -DWITH_TIFF=OFF -DRUN_GPERF_IF_PRESENT=OFF -DTESTDATADIR="$SRC"

step "Building poppler"
cmake --build "$BUILD" --parallel
cmake --install "$BUILD"

echo
echo "poppler-qt6 $VERSION installed in $PREFIX"
