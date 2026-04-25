#!/usr/bin/env bash
set -u

ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
BIN_PATH="${1:-$ROOT_DIR/webserv}"

if [ ! -x "$BIN_PATH" ]; then
  echo "[ERROR] webserv binary not found or not executable: $BIN_PATH"
  echo "Build first with: make"
  exit 2
fi

if command -v timeout >/dev/null 2>&1; then
  TIMEOUT_CMD="timeout"
elif command -v gtimeout >/dev/null 2>&1; then
  TIMEOUT_CMD="gtimeout"
else
  echo "[ERROR] timeout command not found (need timeout or gtimeout)."
  exit 2
fi

VALID_CONFIGS=(
  "$ROOT_DIR/conf/default.conf"
  "$ROOT_DIR/conf/youpi.conf"
)

while IFS= read -r f; do
  VALID_CONFIGS+=("$f")
done < <(find "$ROOT_DIR/conf/tests" -maxdepth 1 -type f -name "*.conf" | sort)

INVALID_CONFIGS=()
if [ -d "$ROOT_DIR/conf/tests/invalid" ]; then
  while IFS= read -r f; do
    INVALID_CONFIGS+=("$f")
  done < <(find "$ROOT_DIR/conf/tests/invalid" -maxdepth 1 -type f -name "*.conf" | sort)
fi

pass=0
fail=0

run_valid() {
  local cfg="$1"
  local out err rc
  out="$(mktemp)"
  err="$(mktemp)"

  "$TIMEOUT_CMD" 1s "$BIN_PATH" "$cfg" >"$out" 2>"$err"
  rc=$?

  if [ "$rc" -eq 124 ] || [ "$rc" -eq 0 ]; then
    echo "[PASS] valid:   $cfg"
    pass=$((pass + 1))
  else
    echo "[FAIL] valid:   $cfg (rc=$rc)"
    tail -n 3 "$err" | sed 's/^/       /'
    fail=$((fail + 1))
  fi

  rm -f "$out" "$err"
}

run_invalid() {
  local cfg="$1"
  local out err rc
  out="$(mktemp)"
  err="$(mktemp)"

  "$TIMEOUT_CMD" 1s "$BIN_PATH" "$cfg" >"$out" 2>"$err"
  rc=$?

  if [ "$rc" -eq 124 ] || [ "$rc" -eq 0 ]; then
    echo "[FAIL] invalid: $cfg (server started, should be rejected)"
    fail=$((fail + 1))
  else
    echo "[PASS] invalid: $cfg"
    pass=$((pass + 1))
  fi

  rm -f "$out" "$err"
}

echo "== webserv config validation =="
echo "Binary: $BIN_PATH"

echo ""
echo "-- Valid configs (must start) --"
for cfg in "${VALID_CONFIGS[@]}"; do
  if [ -f "$cfg" ]; then
    run_valid "$cfg"
  else
    echo "[FAIL] valid:   $cfg (missing file)"
    fail=$((fail + 1))
  fi
done

echo ""
echo "-- Invalid configs (must be rejected) --"
if [ "${#INVALID_CONFIGS[@]}" -eq 0 ]; then
  echo "[WARN] No invalid configs found under $ROOT_DIR/conf/tests/invalid"
else
  for cfg in "${INVALID_CONFIGS[@]}"; do
    run_invalid "$cfg"
  done
fi

echo ""
echo "Summary: PASS=$pass FAIL=$fail"

if [ "$fail" -ne 0 ]; then
  exit 1
fi

exit 0
