#!/usr/bin/env bash
# Start the two VMS-lite processes together.
# In a source checkout it uses build/mediamtx and build/vms-lite.
# In a packaged release it uses bin/mediamtx and bin/vms-lite.
#
# Usage:
#   ./scripts/start_vms_stack.sh start
#   ./scripts/start_vms_stack.sh stop
#   ./scripts/start_vms_stack.sh restart
#   ./scripts/start_vms_stack.sh status
#
# Optional overrides:
#   MEDIAMTX_BIN=bin/mediamtx
#   MEDIAMTX_CONFIG=conf/mediamtx.yml
#   VMS_BIN=bin/vms-lite
#   VMS_CONFIG=etc/vms.ini
#   RUN_DIR=data/run
#   LOG_DIR=logs

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)"
ACTION="${1:-start}"

command_path() {
  command -v "$1" 2>/dev/null || true
}

first_existing_exec() {
  local candidate
  for candidate in "$@"; do
    [[ -n "${candidate}" && -x "${candidate}" ]] || continue
    printf '%s' "${candidate}"
    return 0
  done
  return 1
}

binary_matches_current_os() {
  local candidate="$1"
  [[ -x "${candidate}" ]] || return 1
  command -v file >/dev/null 2>&1 || return 0

  local desc
  desc="$(file -b "${candidate}" 2>/dev/null || true)"
  case "$(uname -s)" in
    Darwin)
      [[ "${desc}" != *"ELF"* ]]
      ;;
    Linux)
      [[ "${desc}" != *"Mach-O"* ]]
      ;;
    *)
      return 0
      ;;
  esac
}

if [[ -z "${MEDIAMTX_BIN:-}" ]]; then
  MEDIAMTX_BIN="$(first_existing_exec \
    "${REPO_ROOT}/build/mediamtx" \
    "${REPO_ROOT}/bin/mediamtx" \
    "${REPO_ROOT}/mediamtx" \
    "$(command_path mediamtx)" || true)"
  MEDIAMTX_BIN="${MEDIAMTX_BIN:-${REPO_ROOT}/build/mediamtx}"
fi
MEDIAMTX_CONFIG="${MEDIAMTX_CONFIG:-${REPO_ROOT}/conf/mediamtx.yml}"
if [[ -z "${VMS_BIN:-}" ]]; then
  VMS_BIN="$(first_existing_exec \
    "${REPO_ROOT}/build/vms-lite" \
    "${REPO_ROOT}/bin/vms-lite" \
    "${REPO_ROOT}/vms-lite" || true)"
  VMS_BIN="${VMS_BIN:-${REPO_ROOT}/build/vms-lite}"
fi
VMS_CONFIG="${VMS_CONFIG:-${REPO_ROOT}/etc/vms.ini}"

RUN_DIR="${RUN_DIR:-${REPO_ROOT}/data/run}"
LOG_DIR="${LOG_DIR:-${REPO_ROOT}/logs}"
MEDIAMTX_PID_FILE="${RUN_DIR}/mediamtx.pid"
VMS_PID_FILE="${RUN_DIR}/vms-lite.pid"
MEDIAMTX_LOG_FILE="${LOG_DIR}/mediamtx.log"
VMS_LOG_FILE="${LOG_DIR}/vms-lite.log"

info() { printf '[INFO] %s\n' "$*"; }
ok() { printf '[ OK ] %s\n' "$*"; }
warn() { printf '[WARN] %s\n' "$*"; }
fail() { printf '[FAIL] %s\n' "$*" >&2; exit 1; }

ini_get() {
  local file="$1"
  local section="$2"
  local key="$3"
  local default_value="$4"
  awk -F= -v section="${section}" -v key="${key}" -v default_value="${default_value}" '
    function trim(v) {
      gsub(/^[ \t\r\n]+|[ \t\r\n]+$/, "", v)
      return v
    }
    BEGIN { current = "" }
    /^[ \t]*($|[#;])/ { next }
    /^[ \t]*\[/ {
      current = tolower($0)
      gsub(/^[ \t]*\[/, "", current)
      gsub(/\][ \t]*$/, "", current)
      next
    }
    current == tolower(section) {
      k = trim($1)
      if (tolower(k) == tolower(key)) {
        v = $0
        sub(/^[^=]*=/, "", v)
        sub(/[ \t]+[#;].*$/, "", v)
        print trim(v)
        found = 1
        exit
      }
    }
    END { if (!found) print default_value }
  ' "${file}" 2>/dev/null
}

pid_alive() {
  local pid_file="$1"
  [[ -f "${pid_file}" ]] || return 1
  local pid
  pid="$(cat "${pid_file}" 2>/dev/null || true)"
  [[ -n "${pid}" ]] || return 1
  kill -0 "${pid}" 2>/dev/null
}

tcp_open() {
  local host="$1"
  local port="$2"
  (: >"/dev/tcp/${host}/${port}") >/dev/null 2>&1
}

wait_tcp() {
  local name="$1"
  local host="$2"
  local port="$3"
  local seconds="${4:-20}"
  local i
  for ((i = 1; i <= seconds; ++i)); do
    if tcp_open "${host}" "${port}"; then
      ok "${name} ready on ${host}:${port}"
      return 0
    fi
    sleep 1
  done
  fail "${name} did not open ${host}:${port} within ${seconds}s"
}

port_from_url() {
  local url="$1"
  local default_port="$2"
  local without_path="${url%%/*}"
  if [[ "${url}" == *"://"* ]]; then
    without_path="${url#*://}"
    without_path="${without_path%%/*}"
  fi
  if [[ "${without_path}" == *":"* ]]; then
    printf '%s' "${without_path##*:}"
  else
    printf '%s' "${default_port}"
  fi
}

host_from_url() {
  local url="$1"
  local hostport
  if [[ "${url}" == *"://"* ]]; then
    hostport="${url#*://}"
  else
    hostport="${url}"
  fi
  hostport="${hostport#*@}"
  hostport="${hostport%%/*}"

  local host="${hostport%%:*}"
  if [[ -z "${host}" || "${host}" == "0.0.0.0" ]]; then
    printf '127.0.0.1'
  else
    printf '%s' "${host}"
  fi
}

mediamtx_rtsp_endpoint() {
  local endpoint
  endpoint="$(ini_get "${VMS_CONFIG}" stream mediamtx_publish_url "")"
  if [[ -z "${endpoint}" ]]; then
    endpoint="$(ini_get "${VMS_CONFIG}" stream mediamtx_rtsp_url "rtsp://127.0.0.1:8554")"
  fi
  printf '%s' "${endpoint}"
}

mediamtx_rtsp_port() {
  local endpoint
  endpoint="$(mediamtx_rtsp_endpoint)"
  port_from_url "${endpoint}" 8554
}

mediamtx_rtsp_host() {
  host_from_url "$(mediamtx_rtsp_endpoint)"
}

vms_http_port() {
  ini_get "${VMS_CONFIG}" server http_port 8080
}

require_build_outputs() {
  [[ -x "${MEDIAMTX_BIN}" ]] || fail "MediaMTX binary not found: ${MEDIAMTX_BIN}. Use a package built for this machine, or build first: cmake --build build -j4"
  binary_matches_current_os "${MEDIAMTX_BIN}" || fail "MediaMTX binary is not runnable on $(uname -s)/$(uname -m): ${MEDIAMTX_BIN}. You are likely using a package built for another OS/CPU."
  [[ -f "${MEDIAMTX_CONFIG}" ]] || fail "MediaMTX config not found: ${MEDIAMTX_CONFIG}"
  [[ -x "${VMS_BIN}" ]] || fail "VMS-lite binary not found: ${VMS_BIN}. Use a package built for this machine, or build first: cmake --build build -j4"
  binary_matches_current_os "${VMS_BIN}" || fail "VMS-lite binary is not runnable on $(uname -s)/$(uname -m): ${VMS_BIN}. You are likely using a package built for another OS/CPU."
  [[ -f "${VMS_CONFIG}" ]] || fail "VMS-lite config not found: ${VMS_CONFIG}"
}

start_process() {
  local name="$1"
  local pid_file="$2"
  local log_file="$3"
  local work_dir="$4"
  shift 4

  if pid_alive "${pid_file}"; then
    ok "${name} already running, pid=$(cat "${pid_file}")"
    return 0
  fi

  mkdir -p "${RUN_DIR}" "${LOG_DIR}"
  info "starting ${name}"
  (
    cd "${work_dir}"
    if command -v setsid >/dev/null 2>&1; then
      nohup setsid "$@" </dev/null >>"${log_file}" 2>&1 &
    else
      nohup "$@" </dev/null >>"${log_file}" 2>&1 &
    fi
    local pid="$!"
    printf '%s\n' "${pid}" >"${pid_file}"
    disown "${pid}" 2>/dev/null || true
  )
  sleep 0.2
  if ! pid_alive "${pid_file}"; then
    warn "${name} exited during startup. Last log lines:"
    tail -20 "${log_file}" >&2 2>/dev/null || true
    fail "${name} failed to start"
  fi
  ok "${name} started, pid=$(cat "${pid_file}"), log=${log_file}"
}

start_stack() {
  require_build_outputs

  local mediamtx_host mediamtx_port
  mediamtx_host="$(mediamtx_rtsp_host)"
  mediamtx_port="$(mediamtx_rtsp_port)"
  if pid_alive "${MEDIAMTX_PID_FILE}"; then
    ok "MediaMTX already running, pid=$(cat "${MEDIAMTX_PID_FILE}")"
    wait_tcp "MediaMTX" "${mediamtx_host}" "${mediamtx_port}" 20
  elif tcp_open "${mediamtx_host}" "${mediamtx_port}"; then
    fail "MediaMTX RTSP port ${mediamtx_host}:${mediamtx_port} is already in use by another process"
  else
    start_process "MediaMTX" "${MEDIAMTX_PID_FILE}" "${MEDIAMTX_LOG_FILE}" "${REPO_ROOT}" \
      "${MEDIAMTX_BIN}" "${MEDIAMTX_CONFIG}"
    wait_tcp "MediaMTX" "${mediamtx_host}" "${mediamtx_port}" 20
  fi

  local http_port
  http_port="$(vms_http_port)"
  if pid_alive "${VMS_PID_FILE}"; then
    ok "VMS-lite already running, pid=$(cat "${VMS_PID_FILE}")"
    wait_tcp "VMS-lite" 127.0.0.1 "${http_port}" 20
  elif tcp_open 127.0.0.1 "${http_port}"; then
    fail "VMS-lite HTTP port 127.0.0.1:${http_port} is already in use by another process"
  else
    start_process "VMS-lite" "${VMS_PID_FILE}" "${VMS_LOG_FILE}" "${REPO_ROOT}" \
      "${VMS_BIN}" -c "${VMS_CONFIG}"
    wait_tcp "VMS-lite" 127.0.0.1 "${http_port}" 20
  fi

  ok "stack started: http://127.0.0.1:${http_port}/"
}

stop_process() {
  local name="$1"
  local pid_file="$2"
  if ! pid_alive "${pid_file}"; then
    warn "${name} is not running"
    rm -f "${pid_file}"
    return 0
  fi

  local pid
  pid="$(cat "${pid_file}")"
  info "stopping ${name}, pid=${pid}"
  kill "${pid}" 2>/dev/null || true
  local i
  for ((i = 1; i <= 20; ++i)); do
    if ! kill -0 "${pid}" 2>/dev/null; then
      rm -f "${pid_file}"
      ok "${name} stopped"
      return 0
    fi
    sleep 1
  done

  warn "${name} did not stop gracefully, sending SIGKILL"
  kill -9 "${pid}" 2>/dev/null || true
  rm -f "${pid_file}"
}

stop_stack() {
  stop_process "VMS-lite" "${VMS_PID_FILE}"
  stop_process "MediaMTX" "${MEDIAMTX_PID_FILE}"
}

status_process() {
  local name="$1"
  local pid_file="$2"
  if pid_alive "${pid_file}"; then
    ok "${name} running, pid=$(cat "${pid_file}")"
  else
    warn "${name} stopped"
  fi
}

status_stack() {
  status_process "MediaMTX" "${MEDIAMTX_PID_FILE}"
  status_process "VMS-lite" "${VMS_PID_FILE}"
  printf 'MediaMTX: bin=%s config=%s log=%s\n' "${MEDIAMTX_BIN}" "${MEDIAMTX_CONFIG}" "${MEDIAMTX_LOG_FILE}"
  printf 'VMS-lite: bin=%s config=%s log=%s\n' "${VMS_BIN}" "${VMS_CONFIG}" "${VMS_LOG_FILE}"
}

case "${ACTION}" in
  start)
    start_stack
    ;;
  stop)
    stop_stack
    ;;
  restart)
    stop_stack
    start_stack
    ;;
  status)
    status_stack
    ;;
  *)
    fail "unknown action: ${ACTION}. Use start|stop|restart|status"
    ;;
esac
