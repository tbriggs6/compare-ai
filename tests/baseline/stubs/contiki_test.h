  
                                                   
                                     
   
#ifndef CONTIKI_TEST_H
#define CONTIKI_TEST_H

#include <stdint.h>
#include <stdbool.h>

#define CLOCK_SECOND 1
typedef unsigned int process_event_t;

static inline process_event_t process_alloc_event(void) {
	static process_event_t ev = 1;
	return ev++;
}

static inline unsigned long clock_seconds(void) {
	return 0;
}

                                                                               
#define PROCESS_NAME(n)

#endif                     
