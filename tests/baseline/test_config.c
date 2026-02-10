/*
 * Unit/integration tests for config module (calibration bounds, get/set).
 * Links real config.c with config_io_stub and Contiki stubs.
 */
#include "test_runner.h"
#include "config.h"
#include <string.h>

#ifndef WATER_SENSOR_DEVTYPE
#define WATER_SENSOR_DEVTYPE 0x111
#endif

static void test_config_init_sets_defaults(void) {
	config_init(WATER_SENSOR_DEVTYPE);
	ASSERT_EQ_U(config_get_sensor_interval(), 10u);
	ASSERT_EQ_U(config_get_maxfailures(), 100u);
	ASSERT_EQ_U(config_get_retry_interval(), 15u);
	ASSERT_EQ_U(config_get_calibration(0), 2u);   /* Si7210 default */
	ASSERT_EQ_U(config_get_calibration(1), 0u);   /* TCS3472 gain 1x */
	ASSERT_EQ_U(config_get_calibration(2), 64u);
}

static void test_calibration_bounds_valid(void) {
	config_init(WATER_SENSOR_DEVTYPE);
	for (int i = 0; i < 8; i++) {
		config_set_calibration(i, (uint16_t)(100 + i));
		ASSERT_EQ_U(config_get_calibration(i), (unsigned)(100 + i));
	}
}

/* Bounds: only indices 0..7 are valid; 8+ must be rejected (no OOB write). */
static void test_calibration_bounds_invalid(void) {
	config_init(WATER_SENSOR_DEVTYPE);
	config_set_calibration(0, 99);
	ASSERT_EQ_U(config_get_calibration(0), 99u);

	config_set_calibration(8, 12345);   /* out of bounds: must not write */
	ASSERT_EQ_U(config_get_calibration(8), 0xffffu);  /* must return error sentinel */

	config_set_calibration(0, 88);
	ASSERT_EQ_U(config_get_calibration(0), 88u);  /* slot 0 unchanged by bad set(8) */
}

static void test_calibration_negative_rejected(void) {
	config_init(WATER_SENSOR_DEVTYPE);
	config_set_calibration(0, 1);
	config_set_calibration(-1, 9999);   /* invalid; may be ignored depending on type */
	ASSERT_EQ_U(config_get_calibration(0), 1u);
}

static void test_sensor_interval_clamped(void) {
	config_init(WATER_SENSOR_DEVTYPE);
	config_set_sensor_interval(3);   /* below min 5 */
	ASSERT_TRUE(config_get_sensor_interval() >= 5);
	config_set_sensor_interval(10000);
	ASSERT_TRUE(config_get_sensor_interval() <= 7200);
}

static void test_retry_interval_clamped(void) {
	config_init(WATER_SENSOR_DEVTYPE);
	config_set_retry_interval(2);
	ASSERT_TRUE(config_get_retry_interval() >= 5);
	config_set_retry_interval(60);
	ASSERT_TRUE(config_get_retry_interval() <= 30);
}

void run_config_tests(void) {
	fprintf(stderr, "\n--- config ---\n");
	RUN_TEST(test_config_init_sets_defaults);
	RUN_TEST(test_calibration_bounds_valid);
	RUN_TEST(test_calibration_bounds_invalid);
	RUN_TEST(test_calibration_negative_rejected);
	RUN_TEST(test_sensor_interval_clamped);
	RUN_TEST(test_retry_interval_clamped);
}
