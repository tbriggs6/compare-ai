/*
 * sys/log.h stub for host-based unit tests.
 * Do not use in production firmware.
 */
#ifndef SYS_LOG_TEST_H
#define SYS_LOG_TEST_H

#include <stdio.h>

#define LOG_LEVEL_INFO  1
#define LOG_LEVEL_DBG  2
#define LOG_LEVEL_ERR  0
#define LOG_LEVEL_WARN 1
#define LOG_LEVEL_SENSOR 2

#define LOG_ERR(...)    do { (void)0; } while(0)
#define LOG_INFO(...)   do { (void)0; } while(0)
#define LOG_DBG(...)    do { (void)0; } while(0)
#define LOG_WARN(...)   do { (void)0; } while(0)
#define LOG_INFO_(...)  do { (void)0; } while(0)
#define LOG_DBG_(...)   do { (void)0; } while(0)

#endif /* SYS_LOG_TEST_H */
