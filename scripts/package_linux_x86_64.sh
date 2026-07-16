#!/usr/bin/env bash
# Build a Linux x86_64 deployment package.
#
# Recommended:
#   Run this script on an Ubuntu x86_64 build machine.
#
# Native Ubuntu x86_64:
#   ./scripts/package_linux_x86_64.sh
#
# Cross build from another OS:
#   CXX=x86_64-linux-gnu-g++ \
#   SQLITE3_INCLUDE_DIR=/path/to/linux/sysroot/usr/include \
#   SQLITE3_LIBRARY=/path/to/linux/sysroot/usr/lib/x86_64-linux-gnu/libsqlite3.so \
#   ./scripts/package_linux_x86_64.sh

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)"

VERSION="${VERSION:-1.0.0}"
TARGET_OS="linux"
TARGET_ARCH="x86_64"
TARGET_GOARCH="amd64"
BUILD_DIR="${BUILD_DIR:-${REPO_ROOT}/build-linux-x86_64}"
TOOLCHAIN_FILE="${BUILD_DIR}/linux-x86_64-toolchain.cmake"
PACKAGE_NAME="${PACKAGE_NAME:-vms-lite-${VERSION}-${TARGET_OS}-${TARGET_ARCH}}"

info() { printf '[INFO] %s\n' "$*"; }
fail() { printf '[FAIL] %s\n' "$*" >&2; exit 1; }

is_native_linux_x86_64() {
  [[ "$(uname -s)" == "Linux" && "$(uname -m)" == "x86_64" ]]
}

require_command() {
  command -v "$1" >/dev/null 2>&1 || fail "missing command: $1"
}

native_package() {
  info "native Linux x86_64 build"
  PACKAGE_NAME="${PACKAGE_NAME}" \
  BUILD_DIR="${BUILD_DIR}" \
  VERSION="${VERSION}" \
  "${SCRIPT_DIR}/package_vms_lite.sh"
}

cross_package() {
  local cxx="${CXX:-x86_64-linux-gnu-g++}"
  require_command cmake
  require_command go
  require_command python3
  require_command "${cxx}"

  [[ -n "${SQLITE3_INCLUDE_DIR:-}" ]] || fail "SQLITE3_INCLUDE_DIR is required for cross build"
  [[ -n "${SQLITE3_LIBRARY:-}" ]] || fail "SQLITE3_LIBRARY is required for cross build"
  [[ -d "${SQLITE3_INCLUDE_DIR}" ]] || fail "SQLITE3_INCLUDE_DIR not found: ${SQLITE3_INCLUDE_DIR}"
  [[ -f "${SQLITE3_LIBRARY}" ]] || fail "SQLITE3_LIBRARY not found: ${SQLITE3_LIBRARY}"

  mkdir -p "${BUILD_DIR}"
  cat >"${TOOLCHAIN_FILE}" <<EOF
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR x86_64)
set(CMAKE_CXX_COMPILER ${cxx})
set(SQLite3_INCLUDE_DIR "${SQLITE3_INCLUDE_DIR}")
set(SQLite3_LIBRARY "${SQLITE3_LIBRARY}")
EOF

  info "cross configure Linux x86_64"
  cmake -S "${REPO_ROOT}" -B "${BUILD_DIR}" \
    -DCMAKE_BUILD_TYPE="${CMAKE_BUILD_TYPE:-Release}" \
    -DCMAKE_TOOLCHAIN_FILE="${TOOLCHAIN_FILE}" \
    -DSQLite3_INCLUDE_DIR="${SQLITE3_INCLUDE_DIR}" \
    -DSQLite3_LIBRARY="${SQLITE3_LIBRARY}"

  info "cross build Linux x86_64"
  GOOS="${TARGET_OS}" \
  GOARCH="${TARGET_GOARCH}" \
  CGO_ENABLED=0 \
  cmake --build "${BUILD_DIR}" -j"${BUILD_JOBS:-4}"

  PACKAGE_NAME="${PACKAGE_NAME}" \
  BUILD_DIR="${BUILD_DIR}" \
  VERSION="${VERSION}" \
  SKIP_BUILD=1 \
  "${SCRIPT_DIR}/package_vms_lite.sh"
}

main() {
  if is_native_linux_x86_64; then
    native_package
  else
    cross_package
  fi
}

main "$@"
