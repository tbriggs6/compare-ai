#ifndef SYS_ENERGEST_TEST_H
#define SYS_ENERGEST_TEST_H

typedef enum {
	ENERGEST_TYPE_CPU,
	ENERGEST_TYPE_LPM,
	ENERGEST_TYPE_TRANSMIT,
	ENERGEST_TYPE_LISTEN,
	ENERGEST_TYPE_DEEP_LPM
} energest_type_t;

#define ENERGEST_GET_TOTAL_TIME() (1.0)
static inline double energest_type_time(energest_type_t t) { (void)t; return 0.0; }

#endif
