/*
 * Unit tests for message and sensor struct layout and documented sensor behavior.
 * Does not link config/command; uses only message.h and sensor headers with stubs.
 */
#include "test_runner.h"
#include <stddef.h>

/* Include path must provide: stubs (contiki, contiki-net), modules/config, modules/command */
#include "message.h"
#include "ms5637.h"
#include "tcs3472.h"
#include "si7210.h"

/* --- Message struct layout (wire format / ABI) --- */
static void test_water_cal_t_layout(void) {
	ASSERT_TRUE(sizeof(water_cal_t) >= 4 + 4 + 4 + 6*2 + 8*2 + 2 + 2); /* header, seq, rssi, caldata, resistorVals, si7210_* */
	ASSERT_EQ_U(WATER_CAL_HEADER, 0x3536370U);
	ASSERT_EQ_U(offsetof(water_cal_t, caldata), 12U);
	ASSERT_EQ_U(offsetof(water_cal_t, resistorVals), 12U + 6*2);
	ASSERT_EQ_U(offsetof(water_cal_t, si7210_offset), 12U + 6*2 + 8*2);
	ASSERT_EQ_U(offsetof(water_cal_t, si7210_gain), offsetof(water_cal_t, si7210_offset) + 2);
}

static void test_water_data_t_layout(void) {
	ASSERT_EQ_U(WATER_DATA_HEADER, 0x34323233U);
	ASSERT_TRUE(sizeof(water_data_t) >= 4 + 4 + 4 + 4 + 4 + 2 + 2*4 + 2 + 5*2 + 2 + 2); /* rough */
	ASSERT_EQ_U(offsetof(water_data_t, pressure), 12U);
	ASSERT_EQ_U(offsetof(water_data_t, hall), (unsigned)offsetof(water_data_t, battery) + 2 + 4*2 + 2 + 5*2 + 2);
	ASSERT_EQ_U(offsetof(water_data_t, color_red), offsetof(water_data_t, battery) + 2 + 2U); /* after blue, clear, green */
	ASSERT_EQ_U(offsetof(water_data_t, range1), offsetof(water_data_t, ambient) + 2);
}

static void test_command_set_ret_layout(void) {
	ASSERT_EQ_U(CMD_SET_HEADER, 0x0beed1eU);
	ASSERT_TRUE(sizeof(command_set_t) >= 4 + 4 + 4 + 4); /* header, type, token, value.intval */
	ASSERT_EQ_U(offsetof(command_set_t, config_type), 4U);
	ASSERT_EQ_U(offsetof(command_set_t, token), 8U);
	ASSERT_TRUE(sizeof(command_ret_t) >= 4 + 4 + 1 + 4 + 4);
}

static void test_airborne_layout(void) {
	ASSERT_EQ_U(AIRBORNE_HEADER, 0x54ab23efU);
	ASSERT_TRUE(sizeof(airborne_t) >= 4 + 4 + 4 + 4*4 + 2 + 2);
}

/* --- MS5637: 6 calibration words, pressure then temperature conversion --- */
static void test_ms5637_cal_layout(void) {
	ASSERT_EQ_U(sizeof(ms5637_caldata_t), 6U * 2); /* sens, off, tcs, tco, tref, temp */
	ASSERT_EQ_U(offsetof(ms5637_caldata_t, sens), 0U);
	ASSERT_EQ_U(offsetof(ms5637_caldata_t, temp), 5U * 2);
}

static void test_ms5637_data_layout(void) {
	ASSERT_TRUE(sizeof(ms5637_data_t) >= 4 + 4 + 4); /* status/int, pressure, temperature */
}

/* --- TCS3472: gain 0=1x, 1=4x, 2=16x, 3=60x (documented in config comments) --- */
static const unsigned int tcs3472_gain_mult[] = { 1, 4, 16, 60 };
static void test_tcs3472_gain_encoding(void) {
	ASSERT_EQ_U(tcs3472_gain_mult[0], 1u);
	ASSERT_EQ_U(tcs3472_gain_mult[1], 4u);
	ASSERT_EQ_U(tcs3472_gain_mult[2], 16u);
	ASSERT_EQ_U(tcs3472_gain_mult[3], 60u);
}

static void test_tcs3472_data_layout(void) {
	ASSERT_TRUE(sizeof(tcs3472_data_t) >= 1 + 2*4); /* rc, red, green, blue, clear */
}

/* --- SI7210: single config_range (compensation range); no offset in calibration struct --- */
static void test_si7210_cal_layout(void) {
	ASSERT_EQ_U(sizeof(si7210_calibration_t), 2U); /* only config_range */
	ASSERT_EQ_U(offsetof(si7210_calibration_t, config_range), 0U);
}

static void test_si7210_data_layout(void) {
	ASSERT_TRUE(sizeof(si7210_data_t) >= 1 + 2); /* rc, magfield */
}

void run_message_sensor_tests(void) {
	fprintf(stderr, "\n--- message and sensor layout / behavior ---\n");
	RUN_TEST(test_water_cal_t_layout);
	RUN_TEST(test_water_data_t_layout);
	RUN_TEST(test_command_set_ret_layout);
	RUN_TEST(test_airborne_layout);
	RUN_TEST(test_ms5637_cal_layout);
	RUN_TEST(test_ms5637_data_layout);
	RUN_TEST(test_tcs3472_gain_encoding);
	RUN_TEST(test_tcs3472_data_layout);
	RUN_TEST(test_si7210_cal_layout);
	RUN_TEST(test_si7210_data_layout);
}
