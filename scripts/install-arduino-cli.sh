#!/usr/bin/env bash
set -euo pipefail

VERSION="${1:-0.35.3}"
INSTALL_DIR="${INSTALL_DIR:-$PWD/tools/arduino-cli}"
BIN_DIR="$INSTALL_DIR/bin"

mkdir -p "$BIN_DIR"

OS="$(uname -s | tr '[:upper:]' '[:lower:]')"
ARCH="$(uname -m)"

case "$ARCH" in
  x86_64|amd64)
    ARCH="amd64"
    ;;
  aarch64|arm64)
    ARCH="arm64"
    ;;
  *)
    echo "Unsupported architecture: $ARCH" >&2
    exit 1
    ;;
 esac

TARBALL="arduino-cli_${VERSION}_${OS}_${ARCH}.tar.gz"
URL="https://downloads.arduino.cc/arduino-cli/${TARBALL}"

curl -fsSL "$URL" -o "$TARBALL"
tar -xzf "$TARBALL" -C "$BIN_DIR"
rm -f "$TARBALL"

cat <<EOT
arduino-cli installed to $BIN_DIR/arduino-cli
Add it to your PATH, e.g.:
  export PATH=\"$BIN_DIR:\$PATH\"
EOT
