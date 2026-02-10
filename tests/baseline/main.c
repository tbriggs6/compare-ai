/*
 * Baseline test runner: aggregates all test suites and exits with 0 iff all pass.
 */
#include <stdio.h>
#include "test_runner.h"

extern void run_message_sensor_tests(void);
extern void run_config_tests(void);
extern void run_command_tests(void);

int main(void) {
	fprintf(stderr, "=== sensor_firmware baseline tests ===\n");
	run_message_sensor_tests();
	run_config_tests();
	run_command_tests();
	fprintf(stderr, "\n=== done: %d failures of %d checks ===\n",
		test_runner_result(), test_runner_count());
	return test_runner_result() ? 1 : 0;
}
