  
                                                                                          
                                                
   
#include "test_runner.h"
#include "message.h"
#include "command.h"
#include <string.h>

extern int command_handler(const uint8_t *inputdata, int inputlength, uint8_t *outputdata, int *maxoutputlen);

#ifndef WATER_SENSOR_DEVTYPE
#define WATER_SENSOR_DEVTYPE 0x111
#endif

static void test_command_input_too_short_rejected(void) {
	uint8_t out[256];
	uint8_t short_buf[8];
	memset(short_buf, 0, sizeof(short_buf));
	int maxout = sizeof(out);
	                                                                              
	int r = command_handler(short_buf, 0, out, &maxout);
	ASSERT_EQ(r, 0);
	ASSERT_EQ(maxout, 0);

	maxout = sizeof(out);
	r = command_handler(short_buf, 4, out, &maxout);
	ASSERT_EQ(r, 0);
	ASSERT_EQ(maxout, 0);
}

static void test_command_set_cal_returns_calibration_not_retry_interval(void) {
	config_init(WATER_SENSOR_DEVTYPE);
	config_set_calibration(0, 42);

	command_set_t req;
	memset(&req, 0, sizeof(req));
	req.header = CMD_SET_HEADER;
	req.config_type = CMD_SET_CONFIG;
	req.token = CONFIG_CAL1;
	req.value.intval = 42;

	uint8_t out[256];
	int maxout = sizeof(out);
	int n = command_handler((const uint8_t *)&req, sizeof(req), out, &maxout);
	ASSERT_TRUE(n > 0);
	ASSERT_TRUE(maxout >= (int)sizeof(command_ret_t));

	const command_ret_t *ret = (const command_ret_t *)out;
	ASSERT_EQ_U(ret->header, CMD_RET_HEADER);
	ASSERT_EQ_U(ret->token, (unsigned)CONFIG_CAL1);
	ASSERT_EQ_U(ret->value.uivalue, 42u);                                                      
	ASSERT_EQ((int)ret->valid, 1);
}

static void test_command_set_response_full_size(void) {
	config_init(WATER_SENSOR_DEVTYPE);
	command_set_t req;
	memset(&req, 0, sizeof(req));
	req.header = CMD_SET_HEADER;
	req.config_type = CMD_SET_CONFIG;
	req.token = CONFIG_SENSOR_INTERVAL;
	req.value.intval = 30;

	uint8_t out[256];
	int maxout = sizeof(out);
	int n = command_handler((const uint8_t *)&req, sizeof(req), out, &maxout);
	ASSERT_TRUE(n > 0);
	ASSERT_EQ_U((unsigned)maxout, sizeof(command_ret_t));
}

static void test_command_get_calibration(void) {
	config_init(WATER_SENSOR_DEVTYPE);
	config_set_calibration(2, 100);

	command_set_t req;
	memset(&req, 0, sizeof(req));
	req.header = CMD_SET_HEADER;
	req.config_type = CMD_REQ_CONFIG;
	req.token = CONFIG_CAL3;

	uint8_t out[256];
	int maxout = sizeof(out);
	int n = command_handler((const uint8_t *)&req, sizeof(req), out, &maxout);
	ASSERT_TRUE(n > 0);
	const command_ret_t *ret = (const command_ret_t *)out;
	ASSERT_EQ_U(ret->value.uivalue, 100u);
}

void run_command_tests(void) {
	fprintf(stderr, "\n--- command ---\n");
	RUN_TEST(test_command_input_too_short_rejected);
	RUN_TEST(test_command_set_cal_returns_calibration_not_retry_interval);
	RUN_TEST(test_command_set_response_full_size);
	RUN_TEST(test_command_get_calibration);
}
