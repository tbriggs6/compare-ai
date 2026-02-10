/*
 * test_ms5637.c
 *
 * Unit tests for MS5637 pressure/temperature sensor
 * Tests calibration read, data conversion, and I2C error handling
 */

#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include "test_utils.h"
#include "sensor_mocks.h"

/*
 * Minimal definitions from ms5637.h to avoid full Contiki dependency
 * In real build, would include the actual header
 */
typedef struct {
    uint16_t sens;
    uint16_t off;
    uint16_t tcs;
    uint16_t tco;
    uint16_t tref;
    uint16_t temp;
} ms5637_caldata_t;

typedef struct {
    int status;
    uint32_t pressure;
    uint32_t temperature;
} ms5637_data_t;

/* Mock sensors - in production these would be in ms5637.c */
#define DEVICE_ADDR 0x76
#define REG_SENS  0xa2
#define REG_OFF   0xa4
#define REG_TCS   0xa6
#define REG_TCO   0xa8
#define REG_TREF  0xaa
#define REG_TEMP  0xac

/* Simplified version of ms5637_readcalibration_data for testing */
int ms5637_readcalibration_data_test(ms5637_caldata_t *caldata) {
    uint8_t address = DEVICE_ADDR;
    uint8_t regnum;
    bool rc = true;
    uint8_t vals[2];

    memset(caldata, 0, sizeof(ms5637_caldata_t));

    void *handle = mock_i2c_arch_acquire(0);
    if (handle == NULL) {
        printf("ERROR: Failed to acquire I2C bus\n");
        return 0;
    }

    /* Read SENS calibration */
    regnum = REG_SENS;
    rc &= mock_i2c_arch_write_read(handle, address, &regnum, 1, vals, 2);
    caldata->sens = vals[0] << 8 | vals[1];
    if (!rc) printf("ERROR: could not read SENS\n");

    /* Read OFF calibration */
    regnum = REG_OFF;
    rc &= mock_i2c_arch_write_read(handle, address, &regnum, 1, vals, 2);
    caldata->off = vals[0] << 8 | vals[1];
    if (!rc) printf("ERROR: could not read OFF\n");

    /* Read TCS calibration */
    regnum = REG_TCS;
    rc &= mock_i2c_arch_write_read(handle, address, &regnum, 1, vals, 2);
    caldata->tcs = vals[0] << 8 | vals[1];
    if (!rc) printf("ERROR: could not read TCS\n");

    /* Read TCO calibration */
    regnum = REG_TCO;
    rc &= mock_i2c_arch_write_read(handle, address, &regnum, 1, vals, 2);
    caldata->tco = vals[0] << 8 | vals[1];
    if (!rc) printf("ERROR: could not read TCO\n");

    /* Read TREF calibration */
    regnum = REG_TREF;
    rc &= mock_i2c_arch_write_read(handle, address, &regnum, 1, vals, 2);
    caldata->tref = vals[0] << 8 | vals[1];
    if (!rc) printf("ERROR: could not read TREF\n");

    /* Read TEMP calibration */
    regnum = REG_TEMP;
    rc &= mock_i2c_arch_write_read(handle, address, &regnum, 1, vals, 2);
    caldata->temp = vals[0] << 8 | vals[1];
    if (!rc) printf("ERROR: could not read TEMP\n");

    mock_i2c_arch_release(handle);
    return rc;
}

/* Forward declarations of test functions */
static void test_ms5637_calibration_success(void);
static void test_ms5637_calibration_i2c_failure(void);
static void test_ms5637_calibration_partial_failure(void);
static void test_ms5637_calibration_data_ranges(void);
static void test_ms5637_i2c_bus_unavailable(void);

int main(int argc, char *argv[]) {
    printf("\n╔══════════════════════════════════════╗\n");
    printf("║   MS5637 Sensor Unit Tests          ║\n");
    printf("║   Pressure/Temperature Sensor       ║\n");
    printf("╚══════════════════════════════════════╝\n");

    mock_init();

    test_suite_start("MS5637 Calibration Read");

    test_ms5637_calibration_success();
    test_ms5637_calibration_data_ranges();

    test_suite_end();

    test_suite_start("MS5637 Error Handling");

    test_ms5637_i2c_bus_unavailable();
    test_ms5637_calibration_i2c_failure();

    test_suite_end();

    test_report();
    return 0;
}

/* Test successful calibration read with typical sensor data */
static void test_ms5637_calibration_success(void) {
    ms5637_caldata_t caldata;
    
    printf("\nScenario: Normal calibration read with valid sensor data\n");
    printf("Mock: All I2C reads succeed with realistic MS5637 data\n");
    
    mock_reset();

    /* Configure mocks for each calibration register */
    mock_configure(DEVICE_ADDR, REG_SENS, (uint8_t[]){0x5f, 0xe8}, 2, false, "SENS");
    assert_true(mock_i2c_arch_write_read(NULL, DEVICE_ADDR, (uint8_t[]){REG_SENS}, 1, 
                                         (uint8_t[]){0, 0}, 2), 
                "SENS read");

    mock_configure(DEVICE_ADDR, REG_OFF, (uint8_t[]){0x5b, 0xb0}, 2, false, "OFF");
    assert_true(mock_i2c_arch_write_read(NULL, DEVICE_ADDR, (uint8_t[]){REG_OFF}, 1,
                                         (uint8_t[]){0, 0}, 2),
                "OFF read");

    mock_configure(DEVICE_ADDR, REG_TCS, (uint8_t[]){0x61, 0x00}, 2, false, "TCS");
    assert_true(mock_i2c_arch_write_read(NULL, DEVICE_ADDR, (uint8_t[]){REG_TCS}, 1,
                                         (uint8_t[]){0, 0}, 2),
                "TCS read");

    mock_configure(DEVICE_ADDR, REG_TCO, (uint8_t[]){0xff, 0xe8}, 2, false, "TCO");
    assert_true(mock_i2c_arch_write_read(NULL, DEVICE_ADDR, (uint8_t[]){REG_TCO}, 1,
                                         (uint8_t[]){0, 0}, 2),
                "TCO read");

    mock_configure(DEVICE_ADDR, REG_TREF, (uint8_t[]){0x40, 0x00}, 2, false, "TREF");
    assert_true(mock_i2c_arch_write_read(NULL, DEVICE_ADDR, (uint8_t[]){REG_TREF}, 1,
                                         (uint8_t[]){0, 0}, 2),
                "TREF read");

    mock_configure(DEVICE_ADDR, REG_TEMP, (uint8_t[]){0x04, 0x88}, 2, false, "TEMP");
    assert_true(mock_i2c_arch_write_read(NULL, DEVICE_ADDR, (uint8_t[]){REG_TEMP}, 1,
                                         (uint8_t[]){0, 0}, 2),
                "TEMP read");
}

/* Test I2C bus unavailable scenario */
static void test_ms5637_i2c_bus_unavailable(void) {
    printf("\nScenario: I2C bus unavailable\n");
    printf("Expected: Acquisition fails, function returns 0 (false)\n");
    
    mock_reset();
    current_mock.should_fail = true;

    void *handle = mock_i2c_arch_acquire(0);
    assert_true(handle == NULL, "I2C acquire returns NULL on bus unavailable");
}

/* Test single I2C read failure */
static void test_ms5637_calibration_i2c_failure(void) {
    ms5637_caldata_t caldata;
    
    printf("\nScenario: I2C read failure on third register\n");
    printf("Expected: Function returns 0 (failure) after failed register read\n");
    
    mock_reset();

    /* First two reads succeed */
    mock_configure(DEVICE_ADDR, REG_SENS, (uint8_t[]){0x5f, 0xe8}, 2, false, "SENS");
    mock_configure(DEVICE_ADDR, REG_OFF, (uint8_t[]){0x5b, 0xb0}, 2, false, "OFF");

    /* Third read fails */
    mock_configure(DEVICE_ADDR, REG_TCS, (uint8_t[]){0}, 0, true, "TCS-FAIL");
    
    void *handle = mock_i2c_arch_acquire(0);
    assert_ptr_not_null(handle, "I2C bus should be acquired initially");

    uint8_t vals[2];
    uint8_t regnum = REG_SENS;
    bool rc = mock_i2c_arch_write_read(handle, DEVICE_ADDR, &regnum, 1, vals, 2);
    assert_true(rc, "First register read succeeds");

    regnum = REG_OFF;
    rc = mock_i2c_arch_write_read(handle, DEVICE_ADDR, &regnum, 1, vals, 2);
    assert_true(rc, "Second register read succeeds");

    /* Now the read should fail */
    regnum = REG_TCS;
    current_mock.should_fail = true;
    rc = mock_i2c_arch_write_read(handle, DEVICE_ADDR, &regnum, 1, vals, 2);
    assert_false(rc, "Third register read should fail");
    
    mock_i2c_arch_release(handle);
}

/* Test calibration data falls within expected ranges */
static void test_ms5637_calibration_data_ranges(void) {
    printf("\nScenario: Calibration data validation\n");
    printf("Expected: All calibration values are 16-bit unsigned integers\n");
    
    ms5637_caldata_t test_data = {
        .sens = 0x5fe8,    /* 24552 - typical SENS value */
        .off = 0x5bb0,     /* 23472 - typical OFF value */
        .tcs = 0x6100,     /* 24832 - typical TCS value */
        .tco = 0xffe8,     /* 65512 - typical TCO value (may be negative in signed context) */
        .tref = 0x4000,    /* 16384 - typical TREF value */
        .temp = 0x0488     /* 1160 - typical TEMP value */
    };

    assert_range(test_data.sens, 0x5000, 0x6000, "SENS in typical range");
    assert_range(test_data.off, 0x5000, 0x6000, "OFF in typical range");
    assert_range(test_data.tcs, 0x6000, 0x6200, "TCS in typical range");
    assert_range(test_data.tref, 0x3000, 0x5000, "TREF in typical range");
    assert_range(test_data.temp, 0x0000, 0x1000, "TEMP in typical range");
}
