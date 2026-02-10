/*
 * Sensor Firmware - Zephyr OS Main Entry Point
 * 
 * This module initializes the system and creates all application threads
 * for sensor reading, command handling, and networking.
 */

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>

LOG_MODULE_REGISTER(main, CONFIG_LOG_DEFAULT_LEVEL);

/* Forward declarations */
void config_init(void);
void network_init(void);
void storage_init(void);

/*
 * Application Threads (defined in threads.c)
 * Each node type (waterNode, airborneNode, spinet) has different threads
 */
extern struct k_thread sensor_thread_data;
extern struct k_thread command_thread_data;
extern struct k_thread network_thread_data;
extern struct k_thread status_thread_data;

extern k_tid_t sensor_thread;
extern k_tid_t command_thread;
extern k_tid_t network_thread;
extern k_tid_t status_thread;

int main(void)
{
    int ret;

    /* Banner */
    LOG_INF("=================================================");
    LOG_INF("Sensor Firmware - Zephyr OS");
    LOG_INF("Device Type: %s", CONFIG_DEVICE_TYPE ? : "UNKNOWN");
    LOG_INF("=================================================");

    /* Initialize subsystems in order */

    /* 1. Storage initialization (required for config) */
    LOG_INF("Initializing storage...");
    ret = storage_init();
    if (ret < 0) {
        LOG_ERR("Storage init failed: %d", ret);
        return ret;
    }

    /* 2. Configuration loading */
    LOG_INF("Loading configuration...");
    ret = config_init();
    if (ret < 0) {
        LOG_ERR("Config init failed: %d", ret);
        /* Continue anyway, use defaults */
    }

    /* 3. Network stack initialization */
    LOG_INF("Initializing network stack...");
    ret = network_init();
    if (ret < 0) {
        LOG_ERR("Network init failed: %d", ret);
        return ret;
    }

    /* 4. Threads are created automatically by K_THREAD_DEFINE macros */
    LOG_INF("All threads initialized");
    LOG_INF("Main application started");

    /*
     * In Zephyr, main() returns and the kernel continues running.
     * All work happens in the threads created via K_THREAD_DEFINE.
     */
    return 0;
}

/* =========================================================================
 * INITIALIZATION FUNCTIONS - Stubs
 * These will be implemented in their respective modules
 * ========================================================================= */

void config_init(void)
{
    /* Load configuration from NVS/flash */
    LOG_DBG("Config module initialized");
}

void network_init(void)
{
    /* Initialize 6LoWPAN, RPL, networking stack */
    LOG_DBG("Network stack initialized");
}

void storage_init(void)
{
    /* Initialize flash, NVS, settings API */
    LOG_DBG("Storage initialized");
}

/* =========================================================================
 * RUNTIME STATISTICS (optional)
 * ========================================================================= */

static void print_stats(void)
{
    /* Periodically print thread info and memory usage */
    #ifdef CONFIG_STATS
    LOG_INF("Memory: Free=%u bytes", k_mem_slab_free_get(&app_mem_pool));
    #endif
}
