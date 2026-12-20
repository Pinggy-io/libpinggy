#!/usr/bin/env bash

# Builds the connect smoke test (connect_smoke.c) against a libpinggy release
# archive and runs it. Linux and macOS; Windows uses runSmokeTest.ps1.
#
# Usage: runSmokeTest.sh <archive.tgz> [connect_smoke options]
#   Linux: libpinggy-<version>-linux-<arch>.tgz, which uses the system OpenSSL 3
#   macOS: libpinggy-<version>-ssl-macos-universal.tgz
#
# A failure that may come from the network (exit code 10 or 11) runs once
# more. Exit code 12, 13 or 64 is a test failure. Any other code is a crash:
# on Linux the test runs again under gdb, if installed, to print a backtrace;
# on macOS the script prints the crash report that the system wrote.

SCRIPTPATH="$( cd -- "$(dirname "$0")" >/dev/null 2>&1 ; pwd -P )"

RETRY_CODES="10 11"
FAILURE_CODES="12 13 64"

try() {
  "$@"
  e=$?
  if [[ $e -ne 0 ]]; then
    echo "$@" > /dev/stderr
    exit $e
  fi
}

if [ $# -lt 1 ] || [ ! -f "$1" ]
then
  echo "Usage: $0 <archive.tgz> [connect_smoke options]" > /dev/stderr
  exit 64
fi

ARCHIVE="$1"
shift

WORK_PATH="$(mktemp -d)"
LIB_PATH="$WORK_PATH/lib"
BUILD_PATH="$WORK_PATH/build"
PROGRAM="$BUILD_PATH/bin/connect_smoke"
LOG_FILE="$WORK_PATH/pinggy.log"
RUN_MARKER="$WORK_PATH/runMarker"

isListed() {
  case " $2 " in
    *" $1 "*) return 0 ;;
  esac
  return 1
}

printLog() {
  if [ -f "$LOG_FILE" ]
  then
    echo "--- last 100 lines of the libpinggy log ---"
    tail -n 100 "$LOG_FILE"
  fi
}

# Linux: a new run under gdb, which may not crash the same way.
printGdbBacktrace() {
  if ! command -v gdb > /dev/null
  then
    echo "No gdb to print a backtrace"
    return
  fi
  echo "--- backtrace (gdb, a new run) ---"
  gdb -q -batch -ex run -ex "info threads" -ex "thread apply all bt 30" \
      --args "$PROGRAM" "$@"
}

# macOS: the crash report that the system wrote for this crash.
printCrashReport() {
  local reports="$HOME/Library/Logs/DiagnosticReports"
  local report=""

  for _ in $(seq 1 30)
  do
    report="$(find "$reports" -name 'connect_smoke-*.ips' -newer "$RUN_MARKER" 2>/dev/null | head -n 1)"
    [ -n "$report" ] && break
    sleep 1
  done
  if [ -z "$report" ]
  then
    echo "No crash report in $reports"
    return
  fi
  echo "--- crash report $report ---"
  python3 -I - "$report" <<'EOF'
import json, sys

with open(sys.argv[1]) as f:
    report = json.loads(f.read().split("\n", 1)[1])
images = report.get("usedImages", [])
print("exception:", json.dumps(report.get("exception")))
for index, thread in enumerate(report.get("threads", [])):
    crashed = index == report.get("faultingThread")
    print("thread %d%s %s" % (index, " (crashed)" if crashed else "", thread.get("name", "")))
    for number, frame in enumerate(thread.get("frames", [])[:30 if crashed else 8]):
        image = images[frame["imageIndex"]] if frame.get("imageIndex", -1) < len(images) else {}
        print("  #%-2d %-28s %s+%s (offset 0x%x)" % (number, image.get("name", "?"),
              frame.get("symbol", "?"), frame.get("symbolLocation", 0), frame.get("imageOffset", 0)))
EOF
}

mkdir -p "$LIB_PATH"
try tar -xzf "$ARCHIVE" -C "$LIB_PATH"
echo "Testing $ARCHIVE"
ls -l "$LIB_PATH"

try cmake -S "$SCRIPTPATH" -B "$BUILD_PATH" -DCMAKE_BUILD_TYPE=RelWithDebInfo -DPINGGY_LIB_DIR="$LIB_PATH"
try cmake --build "$BUILD_PATH"

for attempt in 1 2
do
  rm -f "$LOG_FILE"
  touch "$RUN_MARKER"
  echo "=== attempt $attempt"
  "$PROGRAM" -l "$LOG_FILE" "$@"
  code=$?
  echo "=== connect_smoke exit code: $code"
  if [ $code -eq 0 ]
  then
    exit 0
  fi
  printLog
  if isListed $code "$RETRY_CODES"
  then
    continue
  fi
  if ! isListed $code "$FAILURE_CODES"
  then
    echo "connect_smoke crashed"
    if [ "$(uname -s)" = "Darwin" ]
    then
      printCrashReport
    else
      printGdbBacktrace "$@"
    fi
  fi
  exit $code
done
exit $code
