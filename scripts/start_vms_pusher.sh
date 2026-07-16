#!/usr/bin/env bash
# Start the VMS-lite LAN RTSP pusher.
#
# Usage:
#   ./scripts/start_vms_pusher.sh start
#   ./scripts/start_vms_pusher.sh stop
#   ./scripts/start_vms_pusher.sh restart
#   ./scripts/start_vms_pusher.sh status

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

if [[ -z "${PUSHER_BIN:-}" ]]; then
  PUSHER_BIN="$(first_existing_exec \
    "${REPO_ROOT}/build/vms-pusher" \
    "${REPO_ROOT}/bin/vms-pusher" \
    "${REPO_ROOT}/vms-pusher" || true)"
  PUSHER_BIN="${PUSHER_BIN:-${REPO_ROOT}/build/vms-pusher}"
fi

PUSHER_CONFIG="${PUSHER_CONFIG:-${REPO_ROOT}/etc/pusher.ini}"
RUN_DIR="${RUN_DIR:-${REPO_ROOT}/data/run}"
LOG_DIR="${LOG_DIR:-${REPO_ROOT}/logs}"
PUSHER_PID_FILE="${RUN_DIR}/vms-pusher.pid"
PUSHER_LOG_FILE="${LOG_DIR}/vms-pusher.log"

info() { printf '[INFO] %s\n' "$*"; }
ok() { printf '[ OK ] %s\n' "$*"; }
warn() { printf '[WARN] %s\n' "$*"; }
fail() { printf '[FAIL] %s\n' "$*" >&2; exit 1; }

pid_alive() {
  local pid_file="$1"
  [[ -f "${pid_file}" ]] || return 1
  local pid
  pid="$(cat "${pid_file}" 2>/dev/null || true)"
  [[ -n "${pid}" ]] || return 1
  kill -0 "${pid}" 2>/dev/null
}

require_outputs() {
  [[ -x "${PUSHER_BIN}" ]] || fail "VMS-pusher binary not found: ${PUSHER_BIN}. Build first: cmake --build build -j4"
  binary_matches_current_os "${PUSHER_BIN}" || fail "VMS-pusher binary is not runnable on $(uname -s)/$(uname -m): ${PUSHER_BIN}. You are likely using a package built for another OS/CPU."
  [[ -f "${PUSHER_CONFIG}" ]] || fail "VMS-pusher config not found: ${PUSHER_CONFIG}"
  command -v ffmpeg >/dev/null 2>&1 || warn "ffmpeg not found in PATH. Set ffmpeg_bin in ${PUSHER_CONFIG} or install ffmpeg."
}

start_pusher() {
  require_outputs
  if pid_alive "${PUSHER_PID_FILE}"; then
    ok "VMS-pusher already running, pid=$(cat "${PUSHER_PID_FILE}")"
    return 0
  fi

  mkdir -p "${RUN_DIR}" "${LOG_DIR}"
  info "starting VMS-pusher"
  (
    cd "${REPO_ROOT}"
    if command -v setsid >/dev/null 2>&1; then
      nohup setsid "${PUSHER_BIN}" -c "${PUSHER_CONFIG}" </dev/null >>"${PUSHER_LOG_FILE}" 2>&1 &
    else
      nohup "${PUSHER_BIN}" -c "${PUSHER_CONFIG}" </dev/null >>"${PUSHER_LOG_FILE}" 2>&1 &
    fi
    local pid="$!"
    printf '%s\n' "${pid}" >"${PUSHER_PID_FILE}"
    disown "${pid}" 2>/dev/null || true
  )

  sleep 0.5
  if ! pid_alive "${PUSHER_PID_FILE}"; then
    warn "VMS-pusher exited during startup. Last log lines:"
    tail -30 "${PUSHER_LOG_FILE}" >&2 2>/dev/null || true
    fail "VMS-pusher failed to start"
  fi
  ok "VMS-pusher started, pid=$(cat "${PUSHER_PID_FILE}"), log=${PUSHER_LOG_FILE}"
}

stop_pusher() {
  if ! pid_alive "${PUSHER_PID_FILE}"; then
    warn "VMS-pusher is not running"
    rm -f "${PUSHER_PID_FILE}"
    return 0
  fi

  local pid
  pid="$(cat "${PUSHER_PID_FILE}")"
  info "stopping VMS-pusher, pid=${pid}"
  kill "${pid}" 2>/dev/null || true
  local i
  for ((i = 1; i <= 20; ++i)); do
    if ! kill -0 "${pid}" 2>/dev/null; then
      rm -f "${PUSHER_PID_FILE}"
      ok "VMS-pusher stopped"
      return 0
    fi
    sleep 1
  done

  warn "VMS-pusher did not stop gracefully, sending SIGKILL"
  kill -9 "${pid}" 2>/dev/null || true
  rm -f "${PUSHER_PID_FILE}"
}

status_pusher() {
  if pid_alive "${PUSHER_PID_FILE}"; then
    ok "VMS-pusher running, pid=$(cat "${PUSHER_PID_FILE}")"
  else
    warn "VMS-pusher stopped"
  fi
  printf 'VMS-pusher: bin=%s config=%s log=%s\n' "${PUSHER_BIN}" "${PUSHER_CONFIG}" "${PUSHER_LOG_FILE}"
}

case "${ACTION}" in
  start)
    start_pusher
    ;;
  stop)
    stop_pusher
    ;;
  restart)
    stop_pusher
    start_pusher
    ;;
  status)
    status_pusher
    ;;
  *)
    fail "unknown action: ${ACTION}. Use start|stop|restart|status"
    ;;
esac
