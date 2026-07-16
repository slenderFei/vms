#!/usr/bin/env bash
# Build the bundled MediaMTX submodule into a standalone executable.
#
# Usage:
#   ./scripts/build_mediamtx.sh vendor/mediamtx build/mediamtx

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)"
MEDIAMTX_DIR="${1:-${REPO_ROOT}/vendor/mediamtx}"
OUTPUT="${2:-${REPO_ROOT}/build/mediamtx}"
GO_BIN="${GO:-go}"
GO_BIN="${GO_BIN%\"}"
GO_BIN="${GO_BIN#\"}"

if [[ ! -f "${MEDIAMTX_DIR}/go.mod" ]]; then
  echo "MediaMTX submodule is missing: ${MEDIAMTX_DIR}" >&2
  echo "Run: git submodule update --init --recursive" >&2
  exit 1
fi

mkdir -p "$(dirname "${OUTPUT}")"
OUTPUT="$(cd "$(dirname "${OUTPUT}")" && pwd)/$(basename "${OUTPUT}")"
BUILD_ROOT="${MEDIAMTX_BUILD_ROOT:-$(dirname "${OUTPUT}")/mediamtx-src}"

copy_mediamtx_source() {
  rm -rf "${BUILD_ROOT}"
  mkdir -p "${BUILD_ROOT}"

  if command -v rsync >/dev/null 2>&1; then
    rsync -a --delete --exclude '/.git' "${MEDIAMTX_DIR}/" "${BUILD_ROOT}/"
    return
  fi

  (
    cd "${MEDIAMTX_DIR}"
    tar --exclude './.git' -cf - .
  ) | (
    cd "${BUILD_ROOT}"
    tar -xf -
  )
}

copy_mediamtx_source

version="$(git -C "${MEDIAMTX_DIR}" describe --tags --always --dirty 2>/dev/null || true)"
if [[ -z "${version}" ]]; then
  version="v0.0.0"
fi
printf '%s' "${version}" >"${BUILD_ROOT}/internal/core/VERSION"

# MediaMTX embeds these files. Official release builds generate/download them;
# for VMS-lite builds we keep minimal local files so compilation is deterministic
# and does not depend on GitHub downloads during the build.
if [[ ! -f "${BUILD_ROOT}/internal/servers/hls/hls.min.js" ]]; then
  printf '/* bundled by VMS-lite build */\n' >"${BUILD_ROOT}/internal/servers/hls/hls.min.js"
fi

mkdir -p \
  "${BUILD_ROOT}/internal/staticsources/rpicamera/mtxrpicam_32" \
  "${BUILD_ROOT}/internal/staticsources/rpicamera/mtxrpicam_64"
touch \
  "${BUILD_ROOT}/internal/staticsources/rpicamera/mtxrpicam_32/.keep" \
  "${BUILD_ROOT}/internal/staticsources/rpicamera/mtxrpicam_64/.keep"

cd "${BUILD_ROOT}"

# Keep these overrideable for offline/proxied build environments.
GOPROXY="${GOPROXY:-https://goproxy.cn,direct}" \
GOSUMDB="${GOSUMDB:-sum.golang.google.cn}" \
GOTELEMETRY="${GOTELEMETRY:-off}" \
CGO_ENABLED="${CGO_ENABLED:-0}" \
"${GO_BIN}" build -trimpath -mod=readonly -o "${OUTPUT}" .
