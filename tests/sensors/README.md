# Sensor Module Unit Tests

This directory contains unit tests for all sensor driver modules in the firmware.

## Test Structure

- **sensor_mocks.h/c** - Mock implementations of I2C interface and hardware abstractions
- **test_ms5637.c** - MS5637 pressure/temperature sensor tests
- **test_si7210.c** - SI7210 hall effect sensor tests
- **test_si7020.c** - SI7020 humidity/temperature sensor tests
- **test_tcs3472.c** - TCS3472 color sensor tests
- **test_analog.c** - Analog/battery/thermistor sensor tests

## Building and Running

```bash
# Build all tests
make

# Run individual tests
./test_ms5637
./test_si7210
./test_si7020
./test_tcs3472
./test_analog

# Run with verbose output
./test_ms5637 -v

# Clean build artifacts
make clean
```

## Test Coverage Goals

- **MS5637**: Calibration read, pressure/temperature conversion, I2C error handling
- **SI7210**: Calibration read, magnetic field conversion, error recovery
- **SI7020**: Humidity/temperature read, data range validation, I2C failures
- **TCS3472**: Color sensor initialization, RGB data acquisition, ambient/reflectance modes
- **Analog**: Battery voltage conversion, thermistor reading, ADC error handling

## Mock Strategy

The sensor mocks intercept I2C calls to simulate:
- Successful sensor communication
- Hardware failures (bus errors, timeouts)
- Invalid data responses
- Edge case conditions (extreme temperatures, out-of-range values)

## Adding New Tests

1. Define test cases in the appropriate test_*.c file
2. Use sensor_mocks.h functions to configure expected I2C behavior
3. Include assertions for both successful and error paths
4. Update Makefile with new test executable

## Dependencies

Tests use minimal external dependencies:
- C standard library (string.h, stdlib.h, stdint.h)
- Custom assert macros for testing (test_utils.h)
- Hardware abstraction mocks (sensor_mocks.h)

## Notes

Tests run standalone without Contiki framework, allowing rapid iteration and CI/CD integration.
Sensor processes are not tested here; focus is on calibration reads and data conversion logic.
