  
                                                                          
                                                             
   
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
	ASSERT_EQ_U(config_get_calibration(0), 2u);                       
	ASSERT_EQ_U(config_get_calibration(1), 0u);                        
	ASSERT_EQ_U(config_get_calibration(2), 64u);
}

static void test_calibration_bounds_valid(void) {
	config_init(WATER_SENSOR_DEVTYPE);
	for (int i = 0; i < 8; i++) {
		config_set_calibration(i, (uint16_t)(100 + i));
		ASSERT_EQ_U(config_get_calibration(i), (unsigned)(100 + i));
	}
}

                                                                              
static void test_calibration_bounds_invalid(void) {
	config_init(WATER_SENSOR_DEVTYPE);
	config_set_calibration(0, 99);
	ASSERT_EQ_U(config_get_calibration(0), 99u);

	config_set_calibration(8, 12345);                                      
	ASSERT_EQ_U(config_get_calibration(8), 0xffffu);                                  

	config_set_calibration(0, 88);
	ASSERT_EQ_U(config_get_calibration(0), 88u);                                      
}

static void test_calibration_negative_rejected(void) {
	config_init(WATER_SENSOR_DEVTYPE);
	config_set_calibration(0, 1);
	config_set_calibration(-1, 9999);                                                  
	ASSERT_EQ_U(config_get_calibration(0), 1u);
}

static void test_sensor_interval_clamped(void) {
	config_init(WATER_SENSOR_DEVTYPE);
	config_set_sensor_interval(3);                    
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
