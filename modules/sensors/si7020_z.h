  
                                                      
                                                         
   
#ifndef MODULES_SENSORS_SI7020_Z_H_
#define MODULES_SENSORS_SI7020_Z_H_

#include <stdint.h>
#include <stdbool.h>

typedef struct {
	bool rc;
	uint32_t humidity;
	uint32_t temperature;
} si7020_data_t;

   
                                              
                                   
                                                 
                                                  
   
int si7020_z_init(const void *i2c_dev, uint8_t addr);

   
                                                                  
   
int si7020_z_sample(si7020_data_t *data);

#endif                                  
