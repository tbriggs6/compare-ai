/*
 * Thread implementations for Zephyr OS sensor firmware
 *
 * This module creates and manages threads for:
 * - Sensor reading (I2C sampling)
 * - Command handling (remote control)
 * - Network communication (6LoWPAN/RPL)
 * - Status reporting (data transmission)
 */

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include "threads.h"
#include "device_types.h"

LOG_MODULE_REGISTER(threads, CONFIG_LOG_DEFAULT_LEVEL);

/* =========================================================================
 * INTER-THREAD SYNCHRONIZATION
 * ========================================================================= */

/* Semaphore: signals when sensor data is ready */
struct k_sem sensor_ready = K_SEM_INITIALIZER(sensor_ready, 0, 1);

/* Message queues for inter-thread communication */
struct k_msgq command_queue;
struct k_msgq status_queue;

/* Stack sizes and priority storage */
K_THREAD_STACK_DEFINE(sensor_stack, SENSOR_STACK_SIZE);
K_THREAD_STACK_DEFINE(command_stack, COMMAND_STACK_SIZE);
K_THREAD_STACK_DEFINE(network_stack, NETWORK_STACK_SIZE);
K_THREAD_STACK_DEFINE(status_stack, STATUS_STACK_SIZE);
K_THREAD_STACK_DEFINE(router_stack, STATUS_STACK_SIZE);

struct k_thread sensor_thread_data;
struct k_thread command_thread_data;
struct k_thread network_thread_data;
struct k_thread status_thread_data;
struct k_thread router_thread_data;

k_tid_t sensor_tid;
k_tid_t command_tid;
k_tid_t network_tid;
k_tid_t status_tid;
k_tid_t router_tid;

/* =========================================================================
 * SENSOR READING THREAD (waterNode/airborneNode)
 * 
 * Periodically samples I2C sensors:
 * - MS5637 (pressure)
 * - SI7210 (hall effect)
 * - SI7020 (humidity)
 * - TCS3472 (color)
 * - Analog (battery voltage, thermistor)
 *
 * Priority: 10 (High - timing sensitive)
 * ========================================================================= */

void sensor_thread_func(void *p1, void *p2, void *p3)
{
    ARG_UNUSED(p1);
    ARG_UNUSED(p2);
    ARG_UNUSED(p3);

    LOG_INF("Sensor thread started (priority %d)", SENSOR_THREAD_PRIORITY);

#if IS_WATER_NODE
    LOG_INF("  - MS5637 (pressure) %s",
            HAS_PRESSURE_SENSOR ? "enabled" : "disabled");
    LOG_INF("  - SI7210 (depth) %s",
            HAS_DEPTH_SENSOR ? "enabled" : "disabled");
    LOG_INF("  - TCS3472 (color) %s",
            HAS_COLOR_SENSOR ? "enabled" : "disabled");
    LOG_INF("  - ADC (battery) %s",
            HAS_ANALOG_SENSOR ? "enabled" : "disabled");
#elif IS_AIRBORNE_NODE
    LOG_INF("  - SI7020 (humidity) %s",
            HAS_HUMIDITY_SENSOR ? "enabled" : "disabled");
    LOG_INF("  - ADC (battery) %s",
            HAS_ANALOG_SENSOR ? "enabled" : "disabled");
#endif

    /* Main loop - sample sensors periodically */
    while (1) {
        /* TODO: Read sensors */
        // sensor_read_all(&sensor_data);

        /* Signal that data is ready */
        k_sem_give(&sensor_ready);

        /* Sleep until next read interval */
        LOG_DBG("Sensor thread sleeping for %u ms", SENSOR_READ_INTERVAL);
        k_msleep(SENSOR_READ_INTERVAL);
    }
}

/* =========================================================================
 * COMMAND HANDLER THREAD
 * 
 * Receives and processes remote commands:
 * - GET_SENSOR_DATA
 * - SET_CONFIG
 * - CALIBRATE_SENSOR
 *
 * Priority: 20 (High - responsive control)
 * ========================================================================= */

void command_thread_func(void *p1, void *p2, void *p3)
{
    ARG_UNUSED(p1);
    ARG_UNUSED(p2);
    ARG_UNUSED(p3);

    LOG_INF("Command handler thread started (priority %d)",
            COMMAND_THREAD_PRIORITY);

    /* TODO: Initialize UDP socket for command reception */
    // net_socket = socket(AF_INET6, SOCK_DGRAM, IPPROTO_UDP);
    // bind(net_socket, ...);

    /* Main loop - handle incoming commands */
    while (1) {
        /* TODO: Receive command from network */
        // recvfrom(net_socket, command_buffer, ...)

        /* Process command and send response */
        LOG_DBG("Processing command");

        /* Small sleep to prevent busy loop */
        k_msleep(100);
    }
}

/* =========================================================================
 * NETWORK THREAD (6LoWPAN/RPL)
 * 
 * Manages networking stack:
 * - 6LoWPAN network interface
 * - RPL routing daemon
 * - Route formation and maintenance
 *
 * Priority: 30 (Medium)
 * ========================================================================= */

void network_thread_func(void *p1, void *p2, void *p3)
{
    ARG_UNUSED(p1);
    ARG_UNUSED(p2);
    ARG_UNUSED(p3);

    LOG_INF("Network thread started (priority %d)", NETWORK_THREAD_PRIORITY);

    /* TODO: Initialize network stack */
    // net_if_up(net_if);
    // rpl_start_root();

    /* Main loop - handle network operations */
    while (1) {
        /* Network processing is typically event-driven,
           but we keep this loop alive for monitoring/debugging */
        LOG_DBG("Network thread monitoring");

        /* Check network status periodically */
        k_msleep(5000);  /* 5 second check interval */
    }
}

/* =========================================================================
 * STATUS REPORTING THREAD
 * 
 * Periodically sends sensor data to gateway:
 * - Waits for sensor_ready semaphore
 * - Formats message
 * - Sends via UDP to gateway
 *
 * Priority: 50 (Lower - non-critical)
 * ========================================================================= */

void status_thread_func(void *p1, void *p2, void *p3)
{
    ARG_UNUSED(p1);
    ARG_UNUSED(p2);
    ARG_UNUSED(p3);

    LOG_INF("Status reporting thread started (priority %d)",
            STATUS_THREAD_PRIORITY);

    /* Main loop - report sensor data periodically */
    while (1) {
        /* Wait for sensor data to be ready */
        LOG_DBG("Waiting for sensor data...");
        k_sem_take(&sensor_ready, K_FOREVER);

        /* TODO: Format and send sensor data */
        // message_t *msg = format_status_message(&sensor_data);
        // send_to_gateway(msg);

        LOG_INF("Status report sent");

        /* Sleep until next report interval */
        k_msleep(REPORT_INTERVAL);
    }
}

/* =========================================================================
 * ROUTER THREAD (spinet only)
 * 
 * Edge router specific operations:
 * - Monitor RF link quality
 * - Forward packets between 6LoWPAN and WAN
 * - Handle gateway duties
 *
 * Priority: 50 (Lower - can miss periodic checks)
 * ========================================================================= */

void router_thread_func(void *p1, void *p2, void *p3)
{
    ARG_UNUSED(p1);
    ARG_UNUSED(p2);
    ARG_UNUSED(p3);

    LOG_INF("Router thread started (priority %d)", STATUS_THREAD_PRIORITY);

    /* TODO: Initialize router functions */
    // enable_ipv6_forwarding();
    // start_border_router();

    /* Main loop - handle router operations */
    while (1) {
        /* TODO: Monitor routes and packet forwarding */
        LOG_DBG("Router monitoring");

        k_msleep(10000);  /* 10 second check interval */
    }
}

/* =========================================================================
 * THREAD CREATION
 * 
 * These macros must be called at startup to create all threads.
 * Device-specific threads are created conditionally.
 * ========================================================================= */

void threads_create_all(void)
{
    LOG_INF("Creating application threads...");

#if (IS_WATER_NODE || IS_AIRBORNE_NODE)
    /* Sensor threads for sensor nodes */
    sensor_tid = k_thread_create(
        &sensor_thread_data,
        sensor_stack,
        SENSOR_STACK_SIZE,
        sensor_thread_func,
        NULL, NULL, NULL,
        SENSOR_THREAD_PRIORITY,
        0,  /* Flags */
        K_NO_WAIT
    );
    k_thread_name_set(sensor_tid, "sensor");
    LOG_INF("  Created: sensor thread (TID=%p)", (void *)sensor_tid);

    command_tid = k_thread_create(
        &command_thread_data,
        command_stack,
        COMMAND_STACK_SIZE,
        command_thread_func,
        NULL, NULL, NULL,
        COMMAND_THREAD_PRIORITY,
        0,
        K_NO_WAIT
    );
    k_thread_name_set(command_tid, "command");
    LOG_INF("  Created: command thread (TID=%p)", (void *)command_tid);

    status_tid = k_thread_create(
        &status_thread_data,
        status_stack,
        STATUS_STACK_SIZE,
        status_thread_func,
        NULL, NULL, NULL,
        STATUS_THREAD_PRIORITY,
        0,
        K_NO_WAIT
    );
    k_thread_name_set(status_tid, "status");
    LOG_INF("  Created: status thread (TID=%p)", (void *)status_tid);

#elif IS_SPINET
    /* Router-specific threads */
    router_tid = k_thread_create(
        &router_thread_data,
        router_stack,
        STATUS_STACK_SIZE,
        router_thread_func,
        NULL, NULL, NULL,
        STATUS_THREAD_PRIORITY,
        0,
        K_NO_WAIT
    );
    k_thread_name_set(router_tid, "router");
    LOG_INF("  Created: router thread (TID=%p)", (void *)router_tid);

#endif  /* Device type selection */

    /* Network thread - all devices */
    network_tid = k_thread_create(
        &network_thread_data,
        network_stack,
        NETWORK_STACK_SIZE,
        network_thread_func,
        NULL, NULL, NULL,
        NETWORK_THREAD_PRIORITY,
        0,
        K_NO_WAIT
    );
    k_thread_name_set(network_tid, "network");
    LOG_INF("  Created: network thread (TID=%p)", (void *)network_tid);

    LOG_INF("All threads created successfully");
}

/* =========================================================================
 * DEBUGGING UTILITIES
 * ========================================================================= */

void threads_dump_info(void)
{
    /*
     * Print information about all threads.
     * Useful for debugging scheduling and priority issues.
     */

    LOG_INF("=== Thread Info ===");

#if (IS_WATER_NODE || IS_AIRBORNE_NODE)
    LOG_INF("Sensor:  TID=%p Priority=%d",
            (void *)sensor_tid, SENSOR_THREAD_PRIORITY);
    LOG_INF("Command: TID=%p Priority=%d",
            (void *)command_tid, COMMAND_THREAD_PRIORITY);
    LOG_INF("Status:  TID=%p Priority=%d",
            (void *)status_tid, STATUS_THREAD_PRIORITY);
#elif IS_SPINET
    LOG_INF("Router:  TID=%p Priority=%d",
            (void *)router_tid, STATUS_THREAD_PRIORITY);
#endif

    LOG_INF("Network: TID=%p Priority=%d",
            (void *)network_tid, NETWORK_THREAD_PRIORITY);

    LOG_INF("================================");
}
