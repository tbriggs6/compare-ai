  
                                             
                                                         
   
#ifndef MODULES_SENSORS_SI7210_Z_H_
#define MODULES_SENSORS_SI7210_Z_H_

#include <stdint.h>
#include <stdbool.h>

typedef struct {
	uint16_t config_range;
} si7210_calibration_t;

typedef struct {
	bool rc;
	uint16_t magfield;
} si7210_data_t;

   
                                                          
                                   
                                                 
                                                  
   
int si7210_z_init(const void *i2c_dev, uint8_t addr);

   
                                                                           
   
int si7210_z_read_cal(si7210_calibration_t *cal);

   
                                                                           
   
int si7210_z_sample(si7210_data_t *data);

#endif                                  
