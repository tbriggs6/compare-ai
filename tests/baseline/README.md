# Baseline test automation

Host-based unit and integration tests for sensor firmware. No Contiki/embedded toolchain required; uses stubs for Contiki and platform code.

## What’s tested

- **Message and sensor layout** – `water_cal_t`, `water_data_t`, `command_set_t`/`command_ret_t`, MS5637/SI7210/TCS3472 struct layout and documented behavior (e.g. TCS3472 gain 1x/4x/16x/60x).
- **Config** – Calibration bounds (0–7 valid; 8+ rejected), get/set, sensor and retry interval clamping.
- **Command** – Input length check (short input rejected), SET CAL response returns calibration value (not retry interval), SET response length is full `command_ret_t`, GET calibration.

Tests are written to match **intended** behavior (e.g. calibration bounds 8). On `master` some tests may fail until fixes from `the bug-fix branch` are merged.

## Build and run

### With Make (Linux / WSL / macOS)

From repo root:

```bash
make -C tests/baseline
tests/baseline/run_baseline_tests
```

Or from `tests/baseline`:

```bash
make
./run_baseline_tests
```

### Without Make (Windows or manual)

From repo root, with a C compiler in `PATH` (e.g. `gcc`, `clang`, or MSVC `cl`):

```bash
cd tests/baseline
./build.sh
./run_baseline_tests
```

`build.sh` uses `gcc` or `clang`; edit if you use a different compiler or paths.

## Requirements

- C compiler: GCC or Clang (or adapt the script for your compiler).
- No Contiki-NG or TI toolchain needed for these tests.

## Exit code

- `0` – all checks passed.
- `1` – one or more failures (see stderr for FAIL lines).
