# Sensor Unit Test Suite - Integration Guide

## Files Created

The complete sensor unit test suite has been added to `tests/sensors/`:

```
tests/sensors/
├── build.bat                    # Windows build script
├── Makefile                     # Linux/Mac build automation
├── README.md                    # Quick start guide
├── TESTING.md                   # Comprehensive testing documentation
├── UNIT_TEST_SUMMARY.md         # Overview and statistics
├── sensor_mocks.h              # I2C/Hardware abstraction mock
├── test_utils.h                # Assertion framework
├── test_ms5637.c               # Pressure/Temperature sensor tests
├── test_si7210.c               # Hall effect magnetic field tests
├── test_si7020.c               # Humidity/Temperature sensor tests
└── test_analog.c               # Battery/Thermistor ADC tests
```

**Total: 11 files, ~1500 lines of test code**

## Quick Start

### Run Tests Locally

**Linux/Mac:**
```bash
cd tests/sensors
make run
```

**Windows:**
```batch
cd tests\sensors
build.bat
```

**Manual (any platform with gcc):**
```bash
cd tests/sensors
gcc -Wall -Wextra -std=c99 -g -O2 -o test_ms5637 test_ms5637.c -lm
gcc -Wall -Wextra -std=c99 -g -O2 -o test_si7210 test_si7210.c -lm
gcc -Wall -Wextra -std=c99 -g -O2 -o test_si7020 test_si7020.c -lm
gcc -Wall -Wextra -std=c99 -g -O2 -o test_analog test_analog.c -lm

./test_ms5637
./test_si7210
./test_si7020
./test_analog
```

## Test Coverage Summary

| Sensor | Type | Tests | Scenarios |
|--------|------|-------|-----------|
| MS5637 | Pressure/Temperature | 5 | Calibration read, data validation, error handling |
| SI7210 | Hall Effect (Magnetic) | 5 | Calibration, range selection, compensation |
| SI7020 | Humidity/Temperature | 6 | Measurement, conversion accuracy, boundaries |
| Analog | Battery/Thermistor | 8 | ADC conversion, ranges, saturation |
| **Total** | **4 sensors** | **24 tests** | **Complete error paths** |

## Key Features

✓ **Standalone** - No Contiki, no hardware required
✓ **Comprehensive** - Error handling, edge cases, data validation
✓ **Cross-platform** - Linux, Mac, Windows support
✓ **Datasheet-based** - Realistic sensor data and specifications
✓ **Extensible** - Framework for adding new sensor tests
✓ **CI/CD-ready** - Machine-parseable output, non-zero exit on failure
✓ **Well-documented** - 400+ lines of testing guidance

## Test Infrastructure Details

### test_utils.h
Provides testing assertions with color-coded output:
- `assert_true(condition, message)` - Boolean assertion
- `assert_equal(actual, expected, message)` - Equality check
- `assert_range(value, min, max, message)` - Range validation
- `test_suite_start/end()` - Suite management
- `test_report()` - Final statistics

### sensor_mocks.h
Mocks I2C interface for testing without hardware:
- `mock_init()` - Initialize mock system
- `mock_configure(...)` - Set expected I2C behavior
- `mock_i2c_arch_acquire/release()` - Simulated I2C bus
- `mock_i2c_arch_write_read()` - Simulated I2C read/write
- `mock_verify_calls()` - Verify call counts
- `MOCK_I2C_READ()` - Convenience macro

## Sensor Test Details

### test_ms5637.c
**Device:** MS5637 Pressure/Temperature Sensor (I2C 0x76)

Tests:
1. Successful calibration read with 6x 16-bit registers
2. Data range validation (realistic values from datasheet)
3. I2C bus unavailable (acquire fails)
4. Single register read failure (partial data loss)
5. Error propagation (function returns 0 on failure)

Data verified: SENS, OFF, TCS, TCO, TREF, TEMP registers

### test_si7210.c
**Device:** SI7210 Hall Effect Magnetic Sensor (I2C 0x30)

Tests:
1. Calibration read with OTP configuration
2. Range selection: Bit 0 encodes ±20mT vs ±40mT
3. Compensation range extraction
4. I2C read failure handling
5. Conversion accuracy with documented formulas

Validates: Bit 0 interpretation, range boundaries, typical OTP values

### test_si7020.c
**Device:** SI7020 Humidity/Temperature Sensor (I2C 0x40)

Tests:
1. Humidity measurement: 0-100% RH validation
2. Temperature measurement: -40 to +125°C range
3. Data boundary conditions (min/max saturation)
4. Conversion formula accuracy
5. Datasheet reference points (25°C, 50% RH, etc.)
6. I2C error handling

Formulas verified: RH = (raw / 2^16) × 100%, T = ((raw / 2^16) × 165) - 40°C

### test_analog.c
**Devices:** 12-bit ADC with Voltage Divider (Battery) & Thermistor

Tests:
1. ADC to millivolt conversion (3.3V reference)
2. Voltage divider scaling (2:1 for battery measurement)
3. Battery voltage measurements: 3.0V, 3.3V, 4.2V (Li-ion)
4. Battery edge cases: Deep discharge (2.0V), overvoltage (4.5V)
5. Thermistor temperature conversion (NTC behavior)
6. Temperature range validation: -20 to +80°C
7. ADC saturation handling (min/max points)
8. Monotonic behavior verification (lower ADC = higher temp for NTC)

Guarantees: Proper divider application, signed/unsigned handling, conversion accuracy

## Integration Points

### Option 1: Unit Test Only (Current)
Run tests standalone during development:
```bash
make run    # Quick validation
make clean  # Clean up
```

### Option 2: CI/CD Pipeline
Add to GitHub Actions / GitLab CI / etc.:
```yaml
test:
  stage: test
  script:
    - cd tests/sensors
    - make
    - make run
```

### Option 3: Coverage Analysis
Parse test output for metrics:
```bash
./test_ms5637 | grep "Coverage:" >> coverage.log
```

### Option 4: Pre-commit Hook
```bash
#!/bin/bash
cd tests/sensors
make run || exit 1
```

## Extending Tests

### Add New Sensor Test
1. Copy `test_template.c` (create from existing test)
2. Include minimal sensor header definitions
3. Implement mock I2C behavior via `sensor_mocks.h`
4. Create test functions following naming convention
5. Update Makefile with new target
6. Document in TESTING.md

### Add New Test Case
```c
static void test_mysensor_scenario(void) {
    printf("\nScenario: My test description\n");
    mock_reset();
    
    /* Setup mocks */
    mock_configure(ADDR, REG, (uint8_t[]){0xAB, 0xCD}, 2, false, "DESC");
    
    /* Run code under test */
    int result = mysensor_function();
    
    /* Verify */
    assert_equal(result, EXPECTED, "Result should be EXPECTED");
    assert_true(condition, "Condition should be true");
}
```

### Add New Assertion
```c
#define assert_custom(actual, expected, message) \
    do { \
        test_count++; \
        if ((actual) == (expected)) { \
            test_passed++; \
            printf(COLOR_GREEN "✓" COLOR_RESET " %s\n", message); \
        } else { \
            test_failed++; \
            printf(COLOR_RED "✗" COLOR_RESET " %s\n", message); \
        } \
    } while(0)
```

## Error Handling Recovery

Each test suite validates:
1. **Acquisition Failure** - I2C bus not available
2. **Read Failure** - Single register/byte read failure
3. **Partial Failure** - Some data read, some failed
4. **Data Validation** - Results within expected ranges
5. **Error Propagation** - Function properly signals failure

This ensures production code handles all error paths gracefully.

## Known Limitations

### Design Decisions
- ✓ Tests focus on sensor driver logic (no Contiki process scheduling)
- ✓ I2C mocks simplified (sufficient for driver testing)
- ✓ Timer/etimer not included (test in integration suite)
- ✓ No real I2C communication (eliminates hardware dependency)

### Future Enhancements
- Process-based testing (requires Contiki environment)
- Real hardware validation (separate integration suite)
- Memory usage profiling (benchmark suite)
- Concurrent sensor timing (when integrated with scheduler)

## Project Integration Checklist

- [ ] Read TESTING.md for comprehensive guide
- [ ] Run tests locally to validate setup
- [ ] Integrate into CI/CD pipeline
- [ ] Review coverage for each sensor module
- [ ] Add custom tests for project-specific scenarios
- [ ] Document any extensions in TESTING.md
- [ ] Commit test suite to version control
- [ ] Monitor test results in PR reviews

## Support & Questions

See TESTING.md for:
- Building instructions (multiple platforms)
- Test design philosophy
- Sensor specifications and datasheet references
- Mock configuration details
- CI/CD integration examples
- Extension guidelines

See README.md for:
- Quick start
- Test structure overview
- Building and running

See UNIT_TEST_SUMMARY.md for:
- File-by-file breakdown
- Test statistics
- Coverage goals
- Next phase enhancements
