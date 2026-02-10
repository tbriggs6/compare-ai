#!/bin/sh
# Build baseline tests without Make. Run from tests/baseline with repo root as parent.
set -e
TOP="${TOP:-..}"
STUBS="$TOP/tests/baseline/stubs"
MODULES="$TOP/modules"
CONFIG="$MODULES/config"
COMMAND="$MODULES/command"
INC="-I$STUBS -I$CONFIG -I$COMMAND -I$TOP -I$MODULES"
CFLAGS="-Wall -Wextra -g -DTESTS $INC"

CC="${CC:-gcc}"
if ! command -v "$CC" >/dev/null 2>&1; then
  CC=clang
fi

echo "Using $CC"
echo "Building object files..."

"$CC" $CFLAGS -c "$TOP/tests/baseline/main.c" -o main.o
"$CC" $CFLAGS -c "$TOP/tests/baseline/test_message_sensor.c" -o test_message_sensor.o
"$CC" $CFLAGS -c "$TOP/tests/baseline/test_config.c" -o test_config.o
"$CC" $CFLAGS -c "$TOP/tests/baseline/test_command.c" -o test_command.o
"$CC" $CFLAGS -c "$TOP/tests/baseline/config_io_stub.c" -o config_io_stub.o
"$CC" $CFLAGS -c "$TOP/tests/baseline/messenger_stub.c" -o messenger_stub.o
"$CC" $CFLAGS -c "$CONFIG/config.c" -o config.o
"$CC" $CFLAGS -c "$COMMAND/command.c" -o command.o

echo "Linking run_baseline_tests..."
"$CC" $CFLAGS -o run_baseline_tests main.o test_message_sensor.o test_config.o test_command.o config_io_stub.o messenger_stub.o config.o command.o

echo "Done. Run: ./run_baseline_tests"
