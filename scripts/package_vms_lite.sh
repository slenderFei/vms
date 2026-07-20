#!/usr/bin/env bash
# Build and package VMS-lite into a self-contained release archive.
#
# Usage:
#   ./scripts/package_vms_lite.sh
#   VERSION=1.0.0 ./scripts/package_vms_lite.sh
#   SKIP_BUILD=1 ./scripts/package_vms_lite.sh
#
# Output:
#   dist/vms-lite-${VERSION}-${os}-${arch}.tar.gz

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)"

VERSION="${VERSION:-1.0.0}"
BUILD_DIR="${BUILD_DIR:-${REPO_ROOT}/build}"
DIST_DIR="${DIST_DIR:-${REPO_ROOT}/dist}"
PACKAGE_NAME="${PACKAGE_NAME:-vms-lite-${VERSION}-$(uname -s | tr '[:upper:]' '[:lower:]')-$(uname -m)}"
PACKAGE_ROOT="${DIST_DIR}/${PACKAGE_NAME}"
ARCHIVE_PATH="${DIST_DIR}/${PACKAGE_NAME}.tar.gz"

info() { printf '[INFO] %s\n' "$*"; }
ok() { printf '[ OK ] %s\n' "$*"; }
fail() { printf '[FAIL] %s\n' "$*" >&2; exit 1; }

require_file() {
  local path="$1"
  [[ -f "${path}" ]] || fail "missing file: ${path}"
}

require_exec() {
  local path="$1"
  [[ -x "${path}" ]] || fail "missing executable: ${path}"
}

build_project() {
  if [[ "${SKIP_BUILD:-0}" == "1" ]]; then
    info "skip build"
    return
  fi

  if [[ ! -f "${BUILD_DIR}/CMakeCache.txt" ]]; then
    info "configure CMake build directory"
    cmake -S "${REPO_ROOT}" -B "${BUILD_DIR}" -DCMAKE_BUILD_TYPE="${CMAKE_BUILD_TYPE:-Release}"
  fi

  info "build vms-lite and mediamtx"
  cmake --build "${BUILD_DIR}" -j"${BUILD_JOBS:-4}"
}

copy_release_files() {
  local vms_bin="${VMS_BIN:-${BUILD_DIR}/vms-lite}"
  local mediamtx_bin="${MEDIAMTX_BIN:-${BUILD_DIR}/mediamtx}"
  local pusher_bin="${PUSHER_BIN:-${BUILD_DIR}/vms-pusher}"

  require_exec "${vms_bin}"
  require_exec "${mediamtx_bin}"
  require_exec "${pusher_bin}"
  require_file "${REPO_ROOT}/etc/vms.ini"
  require_file "${REPO_ROOT}/etc/pusher.ini"
  require_file "${REPO_ROOT}/conf/mediamtx.yml"
  require_file "${REPO_ROOT}/assets/china-map.svg"
  require_exec "${REPO_ROOT}/scripts/start_vms_stack.sh"
  require_exec "${REPO_ROOT}/scripts/start_vms_pusher.sh"

  rm -rf "${PACKAGE_ROOT}" "${ARCHIVE_PATH}"
  mkdir -p \
    "${PACKAGE_ROOT}/bin" \
    "${PACKAGE_ROOT}/conf" \
    "${PACKAGE_ROOT}/etc" \
    "${PACKAGE_ROOT}/assets" \
    "${PACKAGE_ROOT}/scripts" \
    "${PACKAGE_ROOT}/data/run" \
    "${PACKAGE_ROOT}/logs"

  cp "${vms_bin}" "${PACKAGE_ROOT}/bin/vms-lite"
  cp "${mediamtx_bin}" "${PACKAGE_ROOT}/bin/mediamtx"
  cp "${pusher_bin}" "${PACKAGE_ROOT}/bin/vms-pusher"
  cp "${REPO_ROOT}/conf/mediamtx.yml" "${PACKAGE_ROOT}/conf/mediamtx.yml"
  cp "${REPO_ROOT}/assets/china-map.svg" "${PACKAGE_ROOT}/assets/china-map.svg"
  cp "${REPO_ROOT}/etc/vms.ini" "${PACKAGE_ROOT}/etc/vms.ini"
  cp "${REPO_ROOT}/etc/pusher.ini" "${PACKAGE_ROOT}/etc/pusher.ini"
  cp "${REPO_ROOT}/scripts/start_vms_stack.sh" "${PACKAGE_ROOT}/scripts/start_vms_stack.sh"
  cp "${REPO_ROOT}/scripts/start_vms_pusher.sh" "${PACKAGE_ROOT}/scripts/start_vms_pusher.sh"
  chmod +x \
    "${PACKAGE_ROOT}/bin/vms-lite" \
    "${PACKAGE_ROOT}/bin/mediamtx" \
    "${PACKAGE_ROOT}/bin/vms-pusher" \
    "${PACKAGE_ROOT}/scripts/start_vms_stack.sh" \
    "${PACKAGE_ROOT}/scripts/start_vms_pusher.sh"

  cat >"${PACKAGE_ROOT}/start.sh" <<'EOF'
#!/usr/bin/env bash
set -euo pipefail
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
if [[ "$#" -eq 0 ]]; then
  set -- start
fi
exec "${SCRIPT_DIR}/scripts/start_vms_stack.sh" "$@"
EOF
  chmod +x "${PACKAGE_ROOT}/start.sh"

  cat >"${PACKAGE_ROOT}/start_pusher.sh" <<'EOF'
#!/usr/bin/env bash
set -euo pipefail
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
if [[ "$#" -eq 0 ]]; then
  set -- start
fi
exec "${SCRIPT_DIR}/scripts/start_vms_pusher.sh" "$@"
EOF
  chmod +x "${PACKAGE_ROOT}/start_pusher.sh"

  cat >"${PACKAGE_ROOT}/README_DEPLOY.md" <<EOF
# VMS-lite 部署包

构建平台：\`$(uname -s | tr '[:upper:]' '[:lower:]')-$(uname -m)\`

注意：部署包内包含本机编译出的二进制，必须在相同 OS/CPU 架构上运行。
例如 \`darwin-arm64\` 包只能在 Apple Silicon macOS 上运行，不能直接放到 Ubuntu/Linux 上运行。

## 启动

\`\`\`bash
./start.sh start
\`\`\`

## 常用命令

\`\`\`bash
./start.sh status
./start.sh restart
./start.sh stop
\`\`\`

## 目录说明

- \`bin/vms-lite\`: VMS-lite 可执行程序
- \`bin/mediamtx\`: MediaMTX 可执行程序
- \`bin/vms-pusher\`: 局域网 RTSP 主动推流服务
- \`etc/vms.ini\`: VMS-lite 配置
- \`etc/pusher.ini\`: vms-pusher 配置
- \`conf/mediamtx.yml\`: MediaMTX 配置
- \`logs/\`: 运行日志
- \`data/\`: 数据库、地图点位、级联配置和 pid 文件

默认访问地址：\`http://127.0.0.1:8080/\`

## 边缘推流

在摄像头同一局域网机器上修改 \`etc/pusher.ini\` 后启动：

\`\`\`bash
./start_pusher.sh start
\`\`\`
EOF
}

make_archive() {
  info "create archive ${ARCHIVE_PATH}"
  command -v python3 >/dev/null 2>&1 || fail "python3 is required to create a clean release archive"
  DIST_DIR="${DIST_DIR}" PACKAGE_NAME="${PACKAGE_NAME}" ARCHIVE_PATH="${ARCHIVE_PATH}" python3 - <<'PY'
import os
import tarfile

dist_dir = os.environ["DIST_DIR"]
package_name = os.environ["PACKAGE_NAME"]
archive_path = os.environ["ARCHIVE_PATH"]
package_root = os.path.join(dist_dir, package_name)

def clean_tarinfo(info):
    base = os.path.basename(info.name)
    if base == ".DS_Store" or base.startswith("._"):
        return None
    info.uid = 0
    info.gid = 0
    info.uname = ""
    info.gname = ""
    info.pax_headers = {}
    return info

with tarfile.open(archive_path, "w:gz", format=tarfile.GNU_FORMAT) as archive:
    archive.add(package_root, arcname=package_name, recursive=True, filter=clean_tarinfo)
PY
  ok "package created: ${ARCHIVE_PATH}"
}

main() {
  build_project
  mkdir -p "${DIST_DIR}"
  copy_release_files
  make_archive
}

main "$@"
