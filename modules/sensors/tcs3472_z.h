  
                                        
                                                          
   
#ifndef MODULES_SENSORS_TCS3472_Z_H_
#define MODULES_SENSORS_TCS3472_Z_H_

#include <stdint.h>
#include <stdbool.h>

typedef struct {
	bool rc;
	uint16_t red, green, blue, clear;
} tcs3472_data_t;

   
                                               
                                   
                                                 
                                                  
   
int tcs3472_z_init(const void *i2c_dev, uint8_t addr);

   
                                                                                
                                                                       
   
int tcs3472_z_sample(tcs3472_data_t *data, uint8_t gain, uint8_t cycles);

#endif                                   
