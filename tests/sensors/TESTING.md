# Sensor Unit Test Suite - Implementation Guide

## Overview

A standalone unit test suite for all sensor drivers in the firmware, designed to validate current behavior and detect regressions without requiring Contiki-NG or hardware.

## Test Files

### Core Infrastructure
- **test_utils.h** - Assertion framework and test suite management
  - Color-coded output (green/red for pass/fail)
  - Test counters and coverage reporting
  - Per-suite and global statistics

- **sensor_mocks.h** - I2C bus and hardware abstraction mocks
  - Simulates I2C communication without real hardware
  - Configurable success/failure scenarios
  - Call tracking and verification

### Sensor Tests

#### test_ms5637.c - Pressure/Temperature Sensor
**Device:** MS5637 14-bit Pressure Sensor
**Specifications:**
- Pressure: 300-1100 hPa
- Temperature: -40 to +85°C
- I2C Address: 0x76
- Calibration Registers: 6 x 16-bit OTP values (SENS, OFF, TCS, TCO, TREF, TEMP)

**Test Coverage:**
```
✓ Calibration read success with realistic data
✓ Data value range validation (16-bit values)
✓ I2C bus unavailable handling
✓ Single register read failure
✓ Error condition propagation
```

**Key Test Scenarios:**
1. Normal operation: All 6 calibration registers read successfully
2. I2C bus busy: Acquisition returns NULL
3. Partial failure: One register fails, function returns 0
4. Data ranges: All registers validated against typical values from datasheet

#### test_si7210.c - Hall Effect Magnetic Sensor
**Device:** SI7210 14-bit Hall Effect Sensor
**Specifications:**
- Magnetic Field: ±20mT or ±40mT (configurable)
- I2C Address: 0x30
- Compensation Range: Stored in OTP (Bit 0 encodes ±20mT vs ±40mT)
- Temperature drift: ±0.2%/°C (requires compensation)

**Test Coverage:**
```
✓ Calibration read success
✓ OTP configuration extraction
✓ Range selection (20mT vs 40mT)
✓ I2C read failures
✓ Compensation range encoding
```

**Key Test Scenarios:**
1. Normal read: Successfully extract OTP compensation range
2. Range detection: Bit 0 correctly identifies 20mT or 40mT setting
3. Failure modes: Graceful handling of I2C read failure
4. Typical OTP values: Validate bit patterns from datasheets

#### test_analog.c - ADC-Based Analog Sensors
**Devices:**
- Battery Voltage Monitor: ADC with 2:1 voltage divider
- Thermistor: NTC sensor, R25 = 10kΩ, B = 3977K
- Temperature: Converted from thermistor resistance

**Specifications:**
- ADC Resolution: 12-bit (0-4095 counts)
- Reference: 3.3V
- Battery Range: 2.0-4.2V typical
- Temperature Range: -20 to +80°C

**Test Coverage:**
```
✓ ADC raw to millivolt conversion
✓ Voltage divider scaling (battery measurement)
✓ ADC saturation detection
✓ Battery edge cases (over/under voltage)
✓ Thermistor temperature conversion
✓ NTC monotonic behavior (lower ADC = higher temp)
```

**Key Test Scenarios:**
1. Conversion accuracy: ADC min/mid/max points
2. Battery measurement: 3.0V, 3.3V, 4.2V test cases
3. Edge cases: Empty (2.0V) and overvoltage (4.5V) detection
4. Temperature: Cold (5°C), room (25°C), hot (50°C) measurements
5. Monotonicity: Verify NTC behavior across full range

## Building Tests

### Linux/Mac with Make
```bash
cd tests/sensors
make              # Build all tests
make run          # Build and run all tests
make clean        # Clean build artifacts
```

### Windows with Build Script
```batch
cd tests\sensors
build.bat         # Auto-detect compiler and build tests
```

### Manual Compilation (GCC)
```bash
gcc -Wall -Wextra -std=c99 -g -O2 -o test_ms5637 test_ms5637.c -lm
gcc -Wall -Wextra -std=c99 -g -O2 -o test_si7210 test_si7210.c -lm
gcc -Wall -Wextra -std=c99 -g -O2 -o test_analog test_analog.c -lm
```

### Manual Compilation (MSVC)
```batch
cl /Fe:test_ms5637.exe test_ms5637.c
cl /Fe:test_si7210.exe test_si7210.c
cl /Fe:test_analog.exe test_analog.c
```

## Running Tests

```bash
# Run individual test
./test_ms5637
./test_si7210
./test_analog

# All tests provide:
# - Per-test result (✓ pass / ✗ fail)
# - Test description with expected vs actual values
# - Final summary: Total/Passed/Failed/Coverage percentage
```

### Sample Output
```
╔══════════════════════════════════════╗
║   MS5637 Sensor Unit Tests          ║
║   Pressure/Temperature Sensor       ║
╚══════════════════════════════════════╝

=== Test Suite: MS5637 Calibration Read ===
✓ SENS read (expected: 24552, got: 24552)
✓ OFF read (expected: 23472, got: 23472)
✓ Config range is 16-bit value
--- Results: 12/12 passed ---

========== FINAL REPORT ==========
Total Tests: 12
Passed: 12
Coverage: 100%
==================================
```

## Test Design Philosophy

### Isolation
- Tests run standalone without Contiki kernel
- No hardware dependencies
- Mocks intercept all I2C calls
- Rapid iteration and CI/CD friendly

### Realistic Data
- Calibration values from actual sensor datasheets
- Temperature/pressure ranges match specifications
- ADC conversions use real voltage divider ratios
- I2C failures simulate actual hardware issues

### Comprehensive Coverage
- Happy path: Normal operation
- Error paths: I2C failures, bus unavailable
- Edge cases: Min/max values, saturation
- Boundary conditions: Transitions between ranges

## Extending Tests

### Add New Sensor Test
1. Create `test_newsensor.c`
2. Include minimal header definitions (avoid Contiki dependency)
3. Implement test helper: `newsensor_function_test()`
4. Create test cases for:
   - Successful operation
   - Error handling
   - Data validation
   - Edge cases
5. Add to Makefile and build.bat

### Add New Test Case
```c
static void test_ms5637_new_scenario(void) {
    printf("\nScenario: Your test description\n");
    printf("Expected: What should happen\n");
    
    mock_reset();
    mock_configure(/* ... mock setup ... */);
    
    /* Run test code */
    int result = function_under_test();
    
    /* Assert results */
    assert_true(condition, "Description of assertion");
    assert_equal(result, expected, "Result matches expected");
}
```

### Add New Assertion Type
```c
#define assert_custom(condition, expected, actual, message) \
    do { \
        test_count++; \
        if ((condition)) { \
            test_passed++; \
            printf(COLOR_GREEN "✓" COLOR_RESET " %s\n", message); \
        } else { \
            test_failed++; \
            printf(COLOR_RED "✗" COLOR_RESET " %s\n", message); \
        } \
    } while(0)
```

## Integration with CI/CD

Tests can be integrated into continuous integration pipelines:

```yaml
# Example GitHub Actions workflow
- name: Build and Run Sensor Tests
  run: |
    cd tests/sensors
    make
    make run
    
- name: Check Test Coverage
  run: |
    # Parse test output for coverage percentage
    ./test_ms5637 | grep "Coverage:"
```

## Target Coverage

- **Current:** Calibration read and basic error handling
- **Near-term:** Data conversion (pressure/temp/field)
- **Future:** Process-based integration tests (with Contiki)
- **Goal:** >80% code coverage as per project requirements

## Known Limitations

1. **Process Tests:** Contiki-NG PROCESS macros not supported
   - Would require full Contiki environment
   - Focus on core logic testing instead

2. **Timer Tests:** etimer not included
   - Test data conversion, not timing behavior
   - Timing tested in integration suite

3. **I2C Arch Details:** Simplified mock
   - Sufficient for sensor driver testing
   - Real platform HAL tested separately

## Notes

- Tests verify *current behavior*, not necessarily correct behavior
- Mocks allow testing error paths without hardware
- Datasheet values help validate result ranges
- Non-blocking design enables rapid test cycles
