/*
 * sensor_mocks.h
 *
 * Mock implementations of I2C interface and hardware abstractions
 * Enables testing sensor drivers without actual hardware
 */

#ifndef SENSOR_MOCKS_H
#define SENSOR_MOCKS_H

#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h>

/* Mock I2C configuration */
typedef struct {
    uint8_t device_addr;
    uint8_t register_addr;
    uint8_t expected_write_len;
    uint8_t response_data[8];
    uint8_t response_len;
    bool should_fail;
    const char *description;
} i2c_mock_t;

/* Global mock state */
static i2c_mock_t current_mock = {0};
static bool mock_enabled = false;
static int mock_call_count = 0;
static bool last_operation_failed = false;

/* Initialize mock system */
static void mock_init(void) {
    memset(&current_mock, 0, sizeof(current_mock));
    mock_enabled = true;
    mock_call_count = 0;
    last_operation_failed = false;
}

/* Configure mock for next I2C transaction */
static void mock_configure(
    uint8_t device_addr,
    uint8_t register_addr,
    const uint8_t *response_data,
    uint8_t response_len,
    bool should_fail,
    const char *description)
{
    current_mock.device_addr = device_addr;
    current_mock.register_addr = register_addr;
    memcpy(current_mock.response_data, response_data, response_len);
    current_mock.response_len = response_len;
    current_mock.should_fail = should_fail;
    current_mock.description = description;
}

/* Fake I2C handle */
typedef struct {
    uint32_t handle_id;
} i2c_handle_t;

static i2c_handle_t fake_i2c_handle = { .handle_id = 0xDEADBEEF };

/* Mock I2C functions */
static void* mock_i2c_arch_acquire(int bus) {
    if (!mock_enabled) return NULL;
    
    if (current_mock.should_fail) {
        printf("  [MOCK] i2c_arch_acquire: Simulating I2C bus unavailable\n");
        return NULL;
    }
    
    printf("  [MOCK] i2c_arch_acquire: Bus %d acquired\n", bus);
    return &fake_i2c_handle;
}

static void mock_i2c_arch_release(void *handle) {
    if (!mock_enabled) return;
    printf("  [MOCK] i2c_arch_release: Released handle\n");
}

static bool mock_i2c_arch_write(void *handle, uint8_t addr, const uint8_t *data, uint8_t len) {
    if (!mock_enabled) return false;
    
    if (current_mock.should_fail) {
        printf("  [MOCK] i2c_arch_write: Simulating write failure at addr 0x%02x\n", addr);
        last_operation_failed = true;
        return false;
    }
    
    printf("  [MOCK] i2c_arch_write: Addr 0x%02x, Data[0]=0x%02x, Len=%d\n", addr, data[0], len);
    mock_call_count++;
    return true;
}

static bool mock_i2c_arch_write_read(void *handle, uint8_t addr, const uint8_t *write_data,
                                      uint8_t write_len, uint8_t *read_data, uint8_t read_len) {
    if (!mock_enabled) return false;
    
    if (current_mock.should_fail) {
        printf("  [MOCK] i2c_arch_write_read: Simulating read failure at addr 0x%02x, reg 0x%02x\n",
               addr, write_data[0]);
        last_operation_failed = true;
        return false;
    }
    
    if (current_mock.response_len != read_len) {
        printf("  [MOCK] i2c_arch_write_read: WARNING - expected %d bytes, providing %d\n",
               read_len, current_mock.response_len);
    }
    
    memcpy(read_data, current_mock.response_data, current_mock.response_len);
    printf("  [MOCK] i2c_arch_write_read: Addr 0x%02x, Reg 0x%02x -> [0x%02x, 0x%02x]\n",
           addr, write_data[0], read_data[0], read_data[1]);
    
    mock_call_count++;
    last_operation_failed = false;
    return true;
}

/* Macro to define I2C mock expectations for specific register reads */
#define MOCK_I2C_READ(device_addr, reg, byte1, byte2, should_fail) \
    do { \
        uint8_t data[] = {byte1, byte2}; \
        mock_configure(device_addr, reg, data, 2, should_fail, #reg); \
    } while(0)

#define MOCK_I2C_READ_3BYTE(device_addr, reg, byte1, byte2, byte3, should_fail) \
    do { \
        uint8_t data[] = {byte1, byte2, byte3}; \
        mock_configure(device_addr, reg, data, 3, should_fail, #reg); \
    } while(0)

/* Helper to verify mock was called expected number of times */
static bool mock_verify_calls(int expected) {
    bool result = (mock_call_count == expected);
    printf("  [MOCK] Call count: %d (expected: %d) %s\n",
           mock_call_count, expected, result ? "✓" : "✗");
    return result;
}

static void mock_reset(void) {
    mock_call_count = 0;
    last_operation_failed = false;
    memset(&current_mock, 0, sizeof(current_mock));
}

#endif /* SENSOR_MOCKS_H */
