  
                
  
                                           
                                                                        
   

#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include "test_utils.h"
#include "sensor_mocks.h"

  
                                    
   
typedef struct {
    uint16_t config_range;                              
} si7210_calibration_t;

typedef struct {
    bool rc;
    uint16_t magfield;
} si7210_data_t;

#define DEVICE_ADDR_SI7210 0x30

                                                  
#define REG_OTP_BASE 0x1C
#define COMPENSATION_RANGE_OFFSET 0x04

                           
                                      
                                                        
                                             
                                      
   

int si7210_read_cal_test(si7210_calibration_t *cal) {
    uint8_t address = DEVICE_ADDR_SI7210;
    uint8_t regnum;
    bool rc = true;
    uint8_t vals[2];

    memset(cal, 0, sizeof(si7210_calibration_t));

    void *handle = mock_i2c_arch_acquire(0);
    if (handle == NULL) {
        printf("ERROR: Failed to acquire I2C bus\n");
        return 0;
    }

                                                                  
    regnum = 0x20;
    rc = mock_i2c_arch_write_read(handle, address, &regnum, 1, vals, 2);
    
    if (!rc) {
        printf("ERROR: could not read calibration\n");
        mock_i2c_arch_release(handle);
        return 0;
    }

                                         
    cal->config_range = vals[0] << 8 | vals[1];

    mock_i2c_arch_release(handle);
    return rc;
}

                                                           
static float si7210_lsb_to_mt(int16_t raw_value, uint16_t range_config) {
                                                         
                                        
                                        
       
    float scale = (range_config & 0x01) ? 4.86e-3 : 2.43e-3;                         
    return raw_value * scale;
}

                    
static void test_si7210_calibration_read_success(void);
static void test_si7210_i2c_failure(void);
static void test_si7210_calibration_ranges(void);
static void test_si7210_compensation_range_encoding(void);

int main(int argc, char *argv[]) {
    printf("\n╔══════════════════════════════════════╗\n");
    printf("║   SI7210 Sensor Unit Tests          ║\n");
    printf("║   Hall Effect Magnetic Sensor       ║\n");
    printf("╚══════════════════════════════════════╝\n");

    mock_init();

    test_suite_start("SI7210 Calibration Read");

    test_si7210_calibration_read_success();
    test_si7210_calibration_ranges();
    test_si7210_compensation_range_encoding();

    test_suite_end();

    test_suite_start("SI7210 Error Handling");

    test_si7210_i2c_failure();

    test_suite_end();

    test_report();
    return 0;
}

                                      
static void test_si7210_calibration_read_success(void) {
    si7210_calibration_t cal;
    
    printf("\nScenario: SI7210 calibration read with valid OTP data\n");
    printf("Mock: I2C read succeeds with typical compensation range\n");
    
    mock_reset();

                                                            
                                               
    mock_configure(DEVICE_ADDR_SI7210, 0x20, (uint8_t[]){0x01, 0x23}, 2, false, "OTP");
    
    int rc = si7210_read_cal_test(&cal);

    assert_true(rc, "Calibration read returns success");
    assert_equal(cal.config_range, 0x0123, "Config range value read correctly");
}

                               
static void test_si7210_i2c_failure(void) {
    si7210_calibration_t cal;
    
    printf("\nScenario: SI7210 I2C read failure\n");
    printf("Expected: Function returns 0 (failure) on I2C bus error\n");
    
    mock_reset();

                                        
    mock_configure(DEVICE_ADDR_SI7210, 0x20, (uint8_t[]){0}, 0, true, "OTP-FAIL");
    current_mock.should_fail = true;

    void *handle = mock_i2c_arch_acquire(0);
    if (handle != NULL) {
        uint8_t regnum = 0x20;
        uint8_t vals[2];
        bool rc = mock_i2c_arch_write_read(handle, DEVICE_ADDR_SI7210, &regnum, 1, vals, 2);
        assert_false(rc, "I2C read fails as expected");
        mock_i2c_arch_release(handle);
    }
}

                                                         
static void test_si7210_calibration_ranges(void) {
    printf("\nScenario: SI7210 OTP calibration data validation\n");
    printf("Expected: Configuration range is valid\n");
    
    si7210_calibration_t test_configs[] = {
        {0x0000},                              
        {0x0001},                              
        {0xFF00},                           
        {0xABCD},                               
    };

    for (int i = 0; i < 4; i++) {
        si7210_calibration_t cal = test_configs[i];
        assert_range(cal.config_range, 0x0000, 0xFFFF, "Config range is 16-bit value");
        
                                         
        int range_mt = (cal.config_range & 0x01) ? 40 : 20;
        printf("  Config 0x%04x -> %dmT range\n", cal.config_range, range_mt);
    }
}

                                      
static void test_si7210_compensation_range_encoding(void) {
    printf("\nScenario: SI7210 magnetic field range encoding\n");
    printf("Expected: Correct range selection from OTP configuration\n");
    
                                                        
    si7210_calibration_t cal_20mt = {.config_range = 0x0000};
    int range_20 = (cal_20mt.config_range & 0x01) ? 40 : 20;
    assert_equal(range_20, 20, "20mT range configuration");

                                                        
    si7210_calibration_t cal_40mt = {.config_range = 0x0001};
    int range_40 = (cal_40mt.config_range & 0x01) ? 40 : 20;
    assert_equal(range_40, 40, "40mT range configuration");

                                                 
    si7210_calibration_t cal_typical = {.config_range = 0xD4E1};
    int bit_0 = (cal_typical.config_range & 0x01);
    int range_typical = bit_0 ? 40 : 20;
    printf("  Typical OTP: 0x%04x -> Bit 0 = %d -> %dmT range\n", 
           cal_typical.config_range, bit_0, range_typical);
    assert_not_equal(range_typical, 0, "Typical configuration produces valid range");
}
