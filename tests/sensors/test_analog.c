/*
 * test_analog.c
 *
 * Unit tests for analog sensor interfaces
 * Tests battery voltage conversion, thermistor reading, and ADC error handling
 */

#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "test_utils.h"

/*
 * Minimal definitions from analog.h
 */
typedef uint32_t analog_reading_t;

/* ADC reading conversion constants
 * Typical 12-bit ADC (0-4095) mapped to voltage
 * Reference voltage: typically 3.3V or 2.5V
 */
#define ADC_BITS 12
#define ADC_MAX ((1 << ADC_BITS) - 1)
#define VREF_MV 3300  /* 3.3V reference in millivolts */

/* Voltage divider for battery measurement
 * Typical: High side = 1M, Low side = 1M (1:2 divider)
 * So ADC reads half the battery voltage
 */
#define BATTERY_DIVIDER_RATIO 2.0

/* Thermistor constants (Steinhart-Hart equation is complex, simplified here)
 * Typical NTC thermistor: B = 3977 K, Reference: 25°C = 10kΩ
 */
#define THERMISTOR_R25 10000  /* 10kΩ at 25°C */
#define THERMISTOR_B_COEFF 3977  /* B coefficient in K */

/* Test helper functions */
static uint32_t adc_to_mv(uint16_t adc_reading) {
    /* Convert 12-bit ADC reading to millivolts */
    return (adc_reading * VREF_MV) / ADC_MAX;
}

static uint32_t measure_battery_mv(uint16_t adc_reading) {
    /* Battery voltage = ADC voltage * divider ratio */
    uint32_t adc_mv = adc_to_mv(adc_reading);
    return (uint32_t)(adc_mv * BATTERY_DIVIDER_RATIO);
}

static float adc_to_temperature_celsius(uint16_t adc_reading) {
    /* Simplified thermistor calculation
     * Resistance in divider: V_adc = V_ref * R_thermistor / (R_series + R_thermistor)
     * Simplified: Temperature estimate based on ADC reading
     */
    if (adc_reading == 0) return -273.15f;  /* Absolute zero */
    if (adc_reading >= ADC_MAX) return 200.0f;  /* Upper limit */

    /* Linear approximation: lower ADC = higher temperature (NTC behavior) */
    float temp_c = 100.0f - (adc_reading * 150.0f / ADC_MAX);
    return temp_c;
}

/* Test functions */
static void test_adc_to_mv_conversion(void);
static void test_battery_voltage_measurement(void);
static void test_battery_edge_cases(void);
static void test_thermistor_temperature_range(void);
static void test_adc_saturation(void);

int main(int argc, char *argv[]) {
    printf("\n╔══════════════════════════════════════╗\n");
    printf("║   Analog Sensor Unit Tests          ║\n");
    printf("║   Battery & Thermistor ADC          ║\n");
    printf("╚══════════════════════════════════════╝\n");

    test_suite_start("Analog ADC Conversion");

    test_adc_to_mv_conversion();
    test_battery_voltage_measurement();
    test_adc_saturation();

    test_suite_end();

    test_suite_start("Battery Voltage Measurement");

    test_battery_edge_cases();

    test_suite_end();

    test_suite_start("Thermistor Temperature Sensing");

    test_thermistor_temperature_range();

    test_suite_end();

    test_report();
    return 0;
}

/* Test basic ADC to millivolt conversion */
static void test_adc_to_mv_conversion(void) {
    printf("\nScenario: ADC reading to millivolt conversion\n");
    printf("Reference: %.1fV across 12-bit ADC\n", VREF_MV / 1000.0f);
    
    /* Test ADC minimum */
    uint32_t mv_min = adc_to_mv(0);
    assert_equal(mv_min, 0, "ADC 0 -> 0 mV");

    /* Test ADC maximum */
    uint32_t mv_max = adc_to_mv(ADC_MAX);
    assert_equal(mv_max, VREF_MV, "ADC 4095 -> 3300 mV");

    /* Test midpoint */
    uint32_t mv_mid = adc_to_mv(ADC_MAX / 2);
    assert_range(mv_mid, 1600, 1700, "ADC 2047 -> ~1650 mV");

    /* Test 25% and 75% points */
    uint32_t mv_25 = adc_to_mv(ADC_MAX / 4);
    assert_range(mv_25, 800, 850, "ADC 1024 -> ~825 mV");

    uint32_t mv_75 = adc_to_mv((3 * ADC_MAX) / 4);
    assert_range(mv_75, 2450, 2550, "ADC 3072 -> ~2475 mV");
}

/* Test battery voltage measurement with divider */
static void test_battery_voltage_measurement(void) {
    printf("\nScenario: Battery voltage measurement with voltage divider\n");
    printf("Divider ratio: 1:%.1f (battery voltage = ADC voltage × 2)\n", BATTERY_DIVIDER_RATIO);
    
    /* Test typical battery voltages */
    /* 3.0V battery -> 1500mV at ADC -> ADC reading ~2048 */
    uint16_t adc_3v = (uint16_t)((3000 * ADC_MAX) / (VREF_MV * BATTERY_DIVIDER_RATIO));
    uint32_t battery_3v = measure_battery_mv(adc_3v);
    printf("  ADC %d -> Battery %.2fV\n", adc_3v, battery_3v / 1000.0f);
    assert_range(battery_3v, 2900, 3100, "3.0V battery measurement");

    /* 3.3V battery */
    uint16_t adc_33v = (uint16_t)((3300 * ADC_MAX) / (VREF_MV * BATTERY_DIVIDER_RATIO));
    uint32_t battery_33v = measure_battery_mv(adc_33v);
    printf("  ADC %d -> Battery %.2fV\n", adc_33v, battery_33v / 1000.0f);
    assert_range(battery_33v, 3200, 3400, "3.3V battery measurement");

    /* 4.2V (fully charged Li-ion) */
    uint16_t adc_42v = (uint16_t)((4200 * ADC_MAX) / (VREF_MV * BATTERY_DIVIDER_RATIO));
    uint32_t battery_42v = measure_battery_mv(adc_42v);
    printf("  ADC %d -> Battery %.2fV\n", adc_42v, battery_42v / 1000.0f);
    assert_range(battery_42v, 4100, 4300, "4.2V (Li-ion full) measurement");
}

/* Test edge cases and saturation */
static void test_adc_saturation(void) {
    printf("\nScenario: ADC saturation and edge cases\n");
    
    /* Minimum reading (no voltage) */
    uint32_t battery_zero = measure_battery_mv(0);
    assert_equal(battery_zero, 0, "ADC 0 -> 0V battery");

    /* Maximum reading (rail voltage) */
    uint32_t battery_max = measure_battery_mv(ADC_MAX);
    printf("  Max ADC reading -> %.2fV (may exceed typical battery range)\n", 
           battery_max / 1000.0f);
    assert_true(battery_max > 6000, "Saturation shows full scale");

    /* Test that conversion is monotonic (no reversals) */
    uint32_t prev_v = 0;
    for (int adc = 0; adc <= ADC_MAX; adc += 256) {
        uint32_t curr_v = measure_battery_mv(adc);
        assert_true(curr_v >= prev_v, "Voltage increases monotonically");
        prev_v = curr_v;
    }
}

/* Test battery edge cases */
static void test_battery_edge_cases(void) {
    printf("\nScenario: Battery measurement edge conditions\n");
    
    /* Deeply discharged battery (2.0V) */
    uint16_t adc_deep = (uint16_t)((2000 * ADC_MAX) / (VREF_MV * BATTERY_DIVIDER_RATIO));
    uint32_t battery_deep = measure_battery_mv(adc_deep);
    assert_range(battery_deep, 1900, 2100, "Deeply discharged battery (2.0V)");

    /* Over-charged detection (4.5V would indicate issue) */
    uint16_t adc_over = (uint16_t)((4500 * ADC_MAX) / (VREF_MV * BATTERY_DIVIDER_RATIO));
    uint32_t battery_over = measure_battery_mv(adc_over);
    printf("  Over-voltage condition: %.2fV\n", battery_over / 1000.0f);
    assert_true(battery_over > 4200, "Over-voltage detection");
}

/* Test thermistor temperature conversion */
static void test_thermistor_temperature_range(void) {
    printf("\nScenario: Thermistor temperature measurement\n");
    printf("Sensor: NTC Thermistor, Rref@25C = %d Ω, B = %d K\n", 
           THERMISTOR_R25, THERMISTOR_B_COEFF);
    
    /* Low temperature (cold water/air, ~5°C) */
    uint16_t adc_cold = (uint16_t)((ADC_MAX * 80) / 100);  /* Higher ADC = lower temp */
    float temp_cold = adc_to_temperature_celsius(adc_cold);
    printf("  ADC %d -> %.1f°C (cold condition)\n", adc_cold, temp_cold);
    assert_range((int)temp_cold, -20, 30, "Cold temperature range");

    /* Room temperature (25°C) - NTC at reference */
    uint16_t adc_room = (uint16_t)((ADC_MAX * 50) / 100);
    float temp_room = adc_to_temperature_celsius(adc_room);
    printf("  ADC %d -> %.1f°C (room temperature)\n", adc_room, temp_room);
    assert_range((int)temp_room, 15, 35, "Room temperature range");

    /* High temperature (hot water, ~50°C) */
    uint16_t adc_hot = (uint16_t)((ADC_MAX * 20) / 100);  /* Lower ADC = higher temp */
    float temp_hot = adc_to_temperature_celsius(adc_hot);
    printf("  ADC %d -> %.1f°C (hot condition)\n", adc_hot, temp_hot);
    assert_range((int)temp_hot, 35, 80, "Hot temperature range");

    /* Verify monotonic relationship: lower ADC = higher temperature (NTC behavior) */
    float temp_prev = 200.0f;
    for (int adc = 4095; adc >= 0; adc -= 256) {
        float temp_curr = adc_to_temperature_celsius(adc);
        assert_true(temp_curr <= temp_prev, "Temperature decreases with increasing ADC (NTC)");
        temp_prev = temp_curr;
    }
}
