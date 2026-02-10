/*
 * Thread definitions and management for Zephyr OS sensor firmware
 *
 * This module creates and manages all application threads:
 * - Sensor reading thread (samples I2C sensors periodically)
 * - Command handler thread (processes remote commands via UDP)
 * - Network thread (handles 6LoWPAN/RPL routing)
 * - Status reporting thread (sends sensor data to gateway)
 */

#ifndef __THREADS_H__
#define __THREADS_H__

#include <zephyr/kernel.h>

/* =========================================================================
 * THREAD PRIORITIES (lower number = higher priority)
 * Zephyr uses 0-255 for thread priority (default kernel uses 0-110)
 * Lower = higher priority
 * ========================================================================= */

#define SENSOR_THREAD_PRIORITY     10   /* Highest - time-sensitive sampling */
#define COMMAND_THREAD_PRIORITY    20   /* High - respond quickly to commands */
#define NETWORK_THREAD_PRIORITY    30   /* Medium - handle routing */
#define STATUS_THREAD_PRIORITY     50   /* Lower - periodic reporting */

/* =========================================================================
 * THREAD STACK SIZES (bytes)
 * Adjust based on profiling; start conservative and increase if needed
 * ========================================================================= */

#define SENSOR_STACK_SIZE          2048  /* I2C reads, conversions */
#define COMMAND_STACK_SIZE         2048  /* Command parsing, response */
#define NETWORK_STACK_SIZE         4096  /* 6LoWPAN/RPL, socket ops */
#define STATUS_STACK_SIZE          2048  /* Formatting, UDP send */

/* =========================================================================
 * THREAD ENTRY FUNCTIONS (implemented in respective modules)
 * ========================================================================= */

/* Sensor reading thread (waterNode/airborneNode) */
void sensor_thread_func(void *p1, void *p2, void *p3);

/* Command handler thread */
void command_thread_func(void *p1, void *p2, void *p3);

/* Network/routing thread */
void network_thread_func(void *p1, void *p2, void *p3);

/* Status reporting thread */
void status_thread_func(void *p1, void *p2, void *p3);

/* Router-specific thread (spinet only) */
void router_thread_func(void *p1, void *p2, void *p3);

/* =========================================================================
 * THREAD HANDLES (created with K_THREAD_DEFINE macros)
 * ========================================================================= */

extern k_tid_t sensor_tid;
extern k_tid_t command_tid;
extern k_tid_t network_tid;
extern k_tid_t status_tid;
extern k_tid_t router_tid;

/* =========================================================================
 * INTER-THREAD COMMUNICATION
 * ========================================================================= */

/* Semaphore for synchronizing sensor reads */
extern struct k_sem sensor_ready;

/* Queue for command messages (waterNode -> command handler) */
extern struct k_msgq command_queue;

/* Queue for status messages (sensor -> status reporter) */
extern struct k_msgq status_queue;

/* =========================================================================
 * THREAD CREATION CONVENIENCE MACROS
 * 
 * Normal usage:
 *   K_THREAD_DEFINE(name, stack, func, p1, p2, p3, prio, opts, delay_ms)
 * ========================================================================= */

#define CREATE_SENSOR_THREAD() \
    K_THREAD_DEFINE(sensor_id, SENSOR_STACK_SIZE, sensor_thread_func, \
                    NULL, NULL, NULL, SENSOR_THREAD_PRIORITY, 0, 0)

#define CREATE_COMMAND_THREAD() \
    K_THREAD_DEFINE(command_id, COMMAND_STACK_SIZE, command_thread_func, \
                    NULL, NULL, NULL, COMMAND_THREAD_PRIORITY, 0, 0)

#define CREATE_NETWORK_THREAD() \
    K_THREAD_DEFINE(network_id, NETWORK_STACK_SIZE, network_thread_func, \
                    NULL, NULL, NULL, NETWORK_THREAD_PRIORITY, 0, 0)

#define CREATE_STATUS_THREAD() \
    K_THREAD_DEFINE(status_id, STATUS_STACK_SIZE, status_thread_func, \
                    NULL, NULL, NULL, STATUS_THREAD_PRIORITY, 0, 0)

#define CREATE_ROUTER_THREAD() \
    K_THREAD_DEFINE(router_id, STATUS_STACK_SIZE, router_thread_func, \
                    NULL, NULL, NULL, STATUS_THREAD_PRIORITY, 0, 0)

#endif /* __THREADS_H__ */
