  
                                                      
                                                                 
   
#ifndef MODULES_SENSORS_MS5637_Z_H_
#define MODULES_SENSORS_MS5637_Z_H_

#include <stdint.h>

typedef struct {
	uint16_t sens;
	uint16_t off;
	uint16_t tcs;
	uint16_t tco;
	uint16_t tref;
	uint16_t temp;
} ms5637_caldata_t;

typedef struct {
	int status;
	uint32_t pressure;
	uint32_t temperature;
} ms5637_data_t;

   
                                                                       
                                                                            
                                                 
                                                  
   
int ms5637_z_init(const void *i2c_dev, uint8_t addr);

   
                                                                                           
   
int ms5637_z_read_calibration_data(ms5637_caldata_t *caldata);

   
                                                                            
                                                                                       
   
int ms5637_z_sample(ms5637_data_t *data);

#endif                                  
