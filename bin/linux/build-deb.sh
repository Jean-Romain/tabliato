#!/usr/bin/env bash
# Builds the Tabliato .deb: Poppler (static, once, bin/linux/build-poppler.sh), Tabliato in Release against the
# distribution's Qt 6, then the package (CPack, see packaging/linux/install.cmake).
#
#   bin/linux/build-deb.sh [--clean]
#
#   --clean       delete the build directory first (Poppler is kept: build-poppler.sh --clean rebuilds it)
#
# Output: bin/linux/tabliato_<version>_amd64.deb (version: project() in CMakeLists.txt).
# The package depends on the system Qt (no Qt library is shipped). Built on Ubuntu 22.04 / Linux Mint 21, it installs
# on those and on newer releases of the same family.
#
# Build requirements (Ubuntu 22.04):
#   sudo apt install build-essential cmake ninja-build pkg-config curl file dpkg-dev \
#        qt6-base-dev qt6-multimedia-dev libqt6svg6 \
#        libfreetype-dev libfontconfig-dev libjpeg-dev libpng-dev libtiff-dev zlib1g-dev
#
# Environment overrides: QT_DIR (a Qt 6 prefix; default: the system Qt 6. Do not point it to a Qt from the online
# installer for a package: the .deb would depend on libraries the distributions do not have).

set -euo pipefail
umask 022 # package files 0644, directories 0755 whatever the user's umask

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD="$ROOT/build-deb"
OUT="$ROOT/bin/linux"

for arg in "$@"; do
    case "$arg" in
        --clean)   rm -rf "$BUILD" ;;
        -h|--help) sed -n '2,19p' "${BASH_SOURCE[0]}" | sed 's/^# \{0,1\}//'; exit 0 ;;
        *) echo "Unknown option: $arg" >&2; exit 1 ;;
    esac
done

step() { printf '\n\033[1;32m==> %s\033[0m\n' "$*"; }
fail() { printf '\033[1;31mError: %s\033[0m\n' "$*" >&2; exit 1; }

for tool in cmake ninja dpkg-deb dpkg-shlibdeps file; do
    command -v "$tool" >/dev/null || fail "$tool not found"
done

qt_prefix=()
[[ -n "${QT_DIR:-}" ]] && qt_prefix=(-DCMAKE_PREFIX_PATH="$QT_DIR")

# ── 1. Poppler (static) ───────────────────────────────────────────────────────────
step "Poppler"
"$ROOT/bin/linux/build-poppler.sh"

# ── 2. Tabliato, Release ──────────────────────────────────────────────────────────
step "Configuring Tabliato (Release)"
cmake -S "$ROOT" -B "$BUILD" -G Ninja "${qt_prefix[@]}" \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX=/usr \
    -DPOPPLER_QT6_PREFIX="$ROOT/build-deps/poppler-qt6"

step "Building Tabliato"
cmake --build "$BUILD" --parallel

# ── 3. Package ────────────────────────────────────────────────────────────────────
step "Packaging"
rm -f "$BUILD"/tabliato_*.deb
(cd "$BUILD" && cpack -G DEB)
mkdir -p "$OUT"
deb="$(ls -t "$BUILD"/tabliato_*.deb | head -n 1)"
mv -f "$deb" "$OUT/"
deb="$OUT/$(basename "$deb")"

# ── 4. Check: the binary resolves every library from the system, none from the build machine ──
step "Checking the package"
check="$(mktemp -d)"
trap 'rm -rf "$check"' EXIT
dpkg-deb -x "$deb" "$check"
problems=0
while IFS= read -r -d '' elf; do
    file -b "$elf" | grep -q '^ELF' || continue
    if readelf -d "$elf" 2>/dev/null | grep -E 'R(UN)?PATH' | grep -q "$HOME"; then
        echo "  RUNPATH points to the build machine: ${elf#$check}"; problems=1
    fi
    missing="$(env -u LD_LIBRARY_PATH ldd "$elf" 2>/dev/null | grep 'not found' || true)"
    if [[ -n "$missing" ]]; then
        echo "  unresolved libraries in ${elf#$check}:"; echo "$missing"; problems=1
    fi
    leaked="$(env -u LD_LIBRARY_PATH ldd "$elf" 2>/dev/null | sed -n 's|.* => \(/.*\) (0x.*|\1|p' \
              | grep -vE '^/(usr/)?lib(64|32|x32)?/' || true)"
    if [[ -n "$leaked" ]]; then
        echo "  libraries loaded from outside the system directories in ${elf#$check}:"; echo "$leaked"; problems=1
    fi
    if env -u LD_LIBRARY_PATH ldd "$elf" 2>/dev/null | grep -q 'libpoppler'; then
        echo "  ${elf#$check} links a shared libpoppler: Poppler should be static"; problems=1
    fi
done < <(find "$check/usr/bin" -type f -print0)
(( problems )) && fail "the package depends on the build machine"

dpkg-deb --info "$deb" | sed -n '/Package:/,$p'
echo
echo "Package: $deb ($(du -h "$deb" | cut -f1))"
echo "Install: sudo apt install \"$deb\""
