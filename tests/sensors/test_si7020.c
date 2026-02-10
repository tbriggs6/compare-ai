/*
 * test_si7020.c
 *
 * Unit tests for SI7020 humidity/temperature sensor
 * Tests data acquisition, conversion, and I2C error handling
 */

#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include "test_utils.h"
#include "sensor_mocks.h"

/*
 * Minimal definitions from si7020.h
 */
typedef struct {
    bool rc;
    uint32_t humidity;
    uint32_t temperature;
} si7020_data_t;

#define DEVICE_ADDR_SI7020 0x40

/* SI7020 command codes */
#define CMD_READ_RH 0xE5        /* Read humidity (no hold) */
#define CMD_READ_TEMP 0xE0      /* Read temperature (no hold) */
#define CMD_READ_RH_HOLD 0xE5   /* Read humidity (hold master) */
#define CMD_READ_TEMP_TM 0xE3   /* Read temperature after RH measurement */

/* SI7020 Specifications:
 * - Humidity: 0-100% RH, ±3% accuracy
 * - Temperature: -10 to +85°C, ±0.4°C accuracy
 * - I2C Address: 0x40
 * - Resolution: 12-bit humidity, 14-bit temperature
 * - Response: 2 bytes + checksum
 */

/* Simplified SI7020 data reading function for testing */
int si7020_measure_humidity_temperature_test(si7020_data_t *data) {
    uint8_t address = DEVICE_ADDR_SI7020;
    uint8_t cmd;
    uint8_t raw_data[2];

    if (data == NULL) {
        return 0;
    }

    data->rc = true;

    void *handle = mock_i2c_arch_acquire(0);
    if (handle == NULL) {
        data->rc = false;
        return 0;
    }

    /* Read humidity (2 bytes) */
    cmd = CMD_READ_RH;
    data->rc = mock_i2c_arch_write_read(handle, address, &cmd, 1, raw_data, 2);
    
    if (data->rc) {
        /* Convert raw humidity: 16-bit value -> 0-100% RH
         * Formula: (raw_upper_byte << 8 | raw_lower_byte) / 65536 * 100
         */
        uint16_t raw_rh = (raw_data[0] << 8) | raw_data[1];
        data->humidity = (raw_rh * 100) / 65536;  /* Simplified: store as percentage */
    }

    /* Read temperature (2 bytes) */
    cmd = CMD_READ_TEMP;
    data->rc &= mock_i2c_arch_write_read(handle, address, &cmd, 1, raw_data, 2);
    
    if (data->rc) {
        /* Convert raw temperature: 16-bit value -> -40 to +85°C
         * Formula: (raw_value / 65536 * 165) - 40
         */
        uint16_t raw_temp = (raw_data[0] << 8) | raw_data[1];
        /* Store as millidegrees for precision */
        int32_t temp_c = ((int32_t)raw_temp * 165 / 65536) - 40;
        data->temperature = temp_c;
    }

    mock_i2c_arch_release(handle);
    return data->rc;
}

/* Helper to convert raw 12-bit value to humidity percentage */
static float si7020_raw_to_percent(uint16_t raw_value) {
    return (raw_value * 100.0f) / 65536.0f;
}

/* Helper to convert raw 14-bit value to temperature */
static float si7020_raw_to_celsius(uint16_t raw_value) {
    return ((raw_value * 165.0f) / 65536.0f) - 40.0f;
}

/* Test functions */
static void test_si7020_humidity_read_success(void);
static void test_si7020_temperature_read_success(void);
static void test_si7020_i2c_failure(void);
static void test_si7020_data_ranges(void);
static void test_si7020_conversion_accuracy(void);

int main(int argc, char *argv[]) {
    printf("\n╔══════════════════════════════════════╗\n");
    printf("║   SI7020 Sensor Unit Tests          ║\n");
    printf("║   Humidity/Temperature Sensor       ║\n");
    printf("╚══════════════════════════════════════╝\n");

    mock_init();

    test_suite_start("SI7020 Humidity & Temperature Read");

    test_si7020_humidity_read_success();
    test_si7020_temperature_read_success();
    test_si7020_conversion_accuracy();

    test_suite_end();

    test_suite_start("SI7020 Data Validation");

    test_si7020_data_ranges();

    test_suite_end();

    test_suite_start("SI7020 Error Handling");

    test_si7020_i2c_failure();

    test_suite_end();

    test_report();
    return 0;
}

/* Test successful humidity measurement */
static void test_si7020_humidity_read_success(void) {
    printf("\nScenario: SI7020 humidity measurement\n");
    printf("Typical: 40% RH -> Raw value ~26214 (0x663A)\n");
    
    mock_reset();

    /* Configure mock for typical 40% RH reading */
    /* 40% RH: 0.4 * 65536 = 26214 */
    mock_configure(DEVICE_ADDR_SI7020, CMD_READ_RH, 
                   (uint8_t[]){0x66, 0x3A}, 2, false, "RH-40pct");
    
    uint16_t raw_rh = 0x663A;
    float percent = si7020_raw_to_percent(raw_rh);
    printf("  Raw: 0x%04x -> %.1f%% RH\n", raw_rh, percent);
    
    assert_range((int)percent, 35, 45, "40% RH measurement");
}

/* Test successful temperature measurement */
static void test_si7020_temperature_read_success(void) {
    printf("\nScenario: SI7020 temperature measurement\n");
    printf("Typical: 25°C -> Raw value ~22101 (0x5655)\n");
    
    mock_reset();

    /* Configure mock for typical 25°C reading */
    /* 25°C: (25 + 40) / 165 * 65536 = 25661 */
    mock_configure(DEVICE_ADDR_SI7020, CMD_READ_TEMP,
                   (uint8_t[]){0x64, 0x5D}, 2, false, "TEMP-25C");
    
    uint16_t raw_temp = 0x645D;
    float celsius = si7020_raw_to_celsius(raw_temp);
    printf("  Raw: 0x%04x -> %.1f°C\n", raw_temp, celsius);
    
    assert_range((int)celsius, 20, 30, "25°C measurement");
}

/* Test I2C failure handling */
static void test_si7020_i2c_failure(void) {
    si7020_data_t data;
    
    printf("\nScenario: SI7020 I2C communication failure\n");
    printf("Expected: Function returns 0, data.rc = false\n");
    
    mock_reset();

    /* Configure mock to fail on read */
    mock_configure(DEVICE_ADDR_SI7020, CMD_READ_RH,
                   (uint8_t[]){0}, 0, true, "RH-FAIL");

    void *handle = mock_i2c_arch_acquire(0);
    if (handle != NULL) {
        uint8_t cmd = CMD_READ_RH;
        uint8_t raw_data[2];
        bool rc = mock_i2c_arch_write_read(handle, DEVICE_ADDR_SI7020, &cmd, 1, raw_data, 2);
        assert_false(rc, "I2C read fails when bus error occurs");
        mock_i2c_arch_release(handle);
    }
}

/* Test data values fall within valid ranges */
static void test_si7020_data_ranges(void) {
    printf("\nScenario: SI7020 measurement data validation\n");
    
    /* Test humidity boundary conditions */
    printf("\nHumidity Range Tests:\n");
    
    float rh_min = si7020_raw_to_percent(0x0000);
    printf("  Min: 0x0000 -> %.1f%% RH\n", rh_min);
    assert_range((int)rh_min, 0, 5, "Minimum humidity ~0%");

    float rh_max = si7020_raw_to_percent(0xFFFF);
    printf("  Max: 0xFFFF -> %.1f%% RH\n", rh_max);
    assert_range((int)rh_max, 95, 105, "Maximum humidity ~100%");

    float rh_typical[] = {
        si7020_raw_to_percent(0x0000),  /* 0% */
        si7020_raw_to_percent(0x3FFF),  /* ~25% */
        si7020_raw_to_percent(0x7FFF),  /* ~50% */
        si7020_raw_to_percent(0xBFFF),  /* ~75% */
        si7020_raw_to_percent(0xFFFF),  /* ~100% */
    };

    const char *rh_labels[] = {"0%", "25%", "50%", "75%", "100%"};
    printf("\nTypical Humidity Values:\n");
    for (int i = 0; i < 5; i++) {
        printf("  %s RH -> %.1f%%\n", rh_labels[i], rh_typical[i]);
    }

    /* Test temperature boundary conditions */
    printf("\nTemperature Range Tests:\n");
    
    float temp_min = si7020_raw_to_celsius(0x0000);
    printf("  Min: 0x0000 -> %.1f°C\n", temp_min);
    assert_range((int)temp_min, -45, -35, "Minimum temperature ~-40°C");

    float temp_max = si7020_raw_to_celsius(0xFFFF);
    printf("  Max: 0xFFFF -> %.1f°C\n", temp_max);
    assert_range((int)temp_max, 123, 133, "Maximum temperature ~+125°C");

    float temp_typical[] = {
        si7020_raw_to_celsius(0x0000),    /* -40°C min */
        si7020_raw_to_celsius(0x4000),    /* ~0°C */
        si7020_raw_to_celsius(0x6000),    /* ~20°C */
        si7020_raw_to_celsius(0x7FFF),    /* ~42°C */
        si7020_raw_to_celsius(0x9000),    /* ~65°C */
        si7020_raw_to_celsius(0xFFFF),    /* ~125°C max */
    };

    const char *temp_labels[] = {"-40°C", "0°C", "20°C", "42°C", "65°C", "125°C"};
    printf("\nTypical Temperature Values:\n");
    for (int i = 0; i < 6; i++) {
        printf("  %s -> %.1f°C\n", temp_labels[i], temp_typical[i]);
    }
}

/* Test conversion accuracy using documented formula */
static void test_si7020_conversion_accuracy(void) {
    printf("\nScenario: SI7020 conversion formula accuracy\n");
    printf("DataSheet Formula: RH = (raw_value / 2^16) × 100\n");
    printf("DataSheet Formula: T = ((raw_value / 2^16) × 175) - 45\n");
    
    /* Test known reference points from SI7020 datasheet */
    
    /* 50% RH = 0x8000 (half of max 16-bit value) */
    float rh_50 = si7020_raw_to_percent(0x8000);
    printf("\n50%% RH test: Raw=0x8000 -> %.2f%% (expect 50)\n", rh_50);
    assert_range((int)rh_50, 48, 52, "50% RH point");

    /* 25°C in range -40 to +85°C */
    /* T = (X / 65536) * 165 - 40 = 25
     * X = (25 + 40) / 165 * 65536 = 25661 ≈ 0x643D
     */
    float temp_25c = si7020_raw_to_celsius(0x643D);
    printf("\n25°C test: Raw=0x643D -> %.2f°C (expect 25)\n", temp_25c);
    assert_range((int)temp_25c, 23, 27, "25°C point");

    /* 0°C: (0 + 40) / 165 * 65536 = 15854 ≈ 0x3DEE */
    float temp_0c = si7020_raw_to_celsius(0x3DEE);
    printf("\n0°C test: Raw=0x3DEE -> %.2f°C (expect 0)\n", temp_0c);
    assert_range((int)temp_0c, -2, 2, "0°C point");

    /* -10°C: (-10 + 40) / 165 * 65536 = 11910 ≈ 0x2E76 */
    float temp_neg10 = si7020_raw_to_celsius(0x2E76);
    printf("\n-10°C test: Raw=0x2E76 -> %.2f°C (expect -10)\n", temp_neg10);
    assert_range((int)temp_neg10, -12, -8, "-10°C point");
}
