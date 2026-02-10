/*
 * Device Type Definitions
 *
 * This header defines the three device types in the sensor network:
 * 1. waterNode    - Main sensor node (pressure, depth, color, conductivity)
 * 2. airborneNode - Range extender (humidity/temperature relay)
 * 3. spinet       - Edge router (gateway to internet)
 */

#ifndef __DEVICE_TYPES_H__
#define __DEVICE_TYPES_H__

/* Device type IDs */
#define DEVICE_TYPE_WATER_NODE     0x01
#define DEVICE_TYPE_AIRBORNE_NODE  0x02
#define DEVICE_TYPE_SPINET         0x03

/* Compiler defines (set via CMakeLists.txt) */

#if defined(DEVICE_TYPE)

#if DEVICE_TYPE == WATER_NODE
    #define IS_WATER_NODE      1
    #define IS_AIRBORNE_NODE   0
    #define IS_SPINET          0
    #define DEVICE_NAME        "waterNode"
    #define DEVICE_ID_BYTE     DEVICE_TYPE_WATER_NODE

#elif DEVICE_TYPE == AIRBORNE_NODE
    #define IS_WATER_NODE      0
    #define IS_AIRBORNE_NODE   1
    #define IS_SPINET          0
    #define DEVICE_NAME        "airborneNode"
    #define DEVICE_ID_BYTE     DEVICE_TYPE_AIRBORNE_NODE

#elif DEVICE_TYPE == SPINET
    #define IS_WATER_NODE      0
    #define IS_AIRBORNE_NODE   0
    #define IS_SPINET          1
    #define DEVICE_NAME        "spinet"
    #define DEVICE_ID_BYTE     DEVICE_TYPE_SPINET

#else
    #error "Unknown DEVICE_TYPE"
#endif

#else
    /* Default to waterNode if not specified */
    #define IS_WATER_NODE      1
    #define IS_AIRBORNE_NODE   0
    #define IS_SPINET          0
    #define DEVICE_NAME        "waterNode"
    #define DEVICE_ID_BYTE     DEVICE_TYPE_WATER_NODE
#endif

/* =========================================================================
 * CONFIG FOR EACH DEVICE TYPE
 * ========================================================================= */

#if IS_WATER_NODE

    /* Multiple sensors */
    #define HAS_PRESSURE_SENSOR    1    /* MS5637 */
    #define HAS_DEPTH_SENSOR       1    /* SI7210 hall effect */
    #define HAS_COLOR_SENSOR       1    /* TCS3472 */
    #define HAS_ANALOG_SENSOR      1    /* ADC - battery/conductivity */
    #define HAS_HUMIDITY_SENSOR    0

    /* Sensor read interval (milliseconds) */
    #define SENSOR_READ_INTERVAL   60000  /* 60 seconds */

    /* Reporting interval */
    #define REPORT_INTERVAL        120000 /* 2 minutes */

    /* Thread configuration */
    #define NUM_SENSOR_THREADS     1
    #define HAS_COMMAND_HANDLER    1
    #define HAS_ROUTER             0

#elif IS_AIRBORNE_NODE

    /* Humidity sensor only */
    #define HAS_PRESSURE_SENSOR    0
    #define HAS_DEPTH_SENSOR       0
    #define HAS_COLOR_SENSOR       0
    #define HAS_ANALOG_SENSOR      1    /* ADC - battery only */
    #define HAS_HUMIDITY_SENSOR    1    /* SI7020 */

    /* Sensor read interval */
    #define SENSOR_READ_INTERVAL   30000  /* 30 seconds */

    /* Reporting interval */
    #define REPORT_INTERVAL        60000  /* 1 minute */

    /* Thread configuration */
    #define NUM_SENSOR_THREADS     1
    #define HAS_COMMAND_HANDLER    1
    #define HAS_ROUTER             0

#elif IS_SPINET

    /* Router node - no sensors */
    #define HAS_PRESSURE_SENSOR    0
    #define HAS_DEPTH_SENSOR       0
    #define HAS_COLOR_SENSOR       0
    #define HAS_ANALOG_SENSOR      0
    #define HAS_HUMIDITY_SENSOR    0

    /* This is a router, not a sensor */
    #define SENSOR_READ_INTERVAL   0
    #define REPORT_INTERVAL        0

    /* Thread configuration */
    #define NUM_SENSOR_THREADS     0
    #define HAS_COMMAND_HANDLER    0    /* Maybe yes for routing commands */
    #define HAS_ROUTER             1

#endif

/* =========================================================================
 * MESSAGE IDS (for command service)
 * ========================================================================= */

typedef enum {
    MSG_GET_SENSOR_DATA    = 0x01,
    MSG_SET_CONFIG         = 0x02,
    MSG_GET_CONFIG         = 0x03,
    MSG_CALIBRATE_SENSOR   = 0x04,
    MSG_STATUS_REPORT      = 0x05,
    MSG_ECHO_REQUEST       = 0x06,
    MSG_ECHO_REPLY         = 0x07,
    MSG_ERROR              = 0xFF
} message_type_t;

/* =========================================================================
 * NETWORK CONFIGURATION
 * ========================================================================= */

/* IPv6 destination (edge router/gateway) */
#define GATEWAY_PREFIX         "fd00::"
#define GATEWAY_PORT           5555

/* Local UDP port for receiving commands */
#define LOCAL_COMMAND_PORT     5555

/* =========================================================================
 * UTILITY MACROS
 * ========================================================================= */

#define LOG_DEVICE_TYPE() \
    do { \
        LOG_INF("Device Type: %s (0x%02x)", DEVICE_NAME, DEVICE_ID_BYTE); \
    } while (0)

#endif /* __DEVICE_TYPES_H__ */
