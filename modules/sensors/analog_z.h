  
                                                                  
                                                       
   
#ifndef MODULES_SENSORS_ANALOG_Z_H_
#define MODULES_SENSORS_ANALOG_Z_H_

#include <stdint.h>

   
                                                                  
                                                                            
                                                            
                                                        
                                                  
   
int analog_z_init(const void *adc_dev, uint8_t channel_vbat, uint8_t channel_therm);

   
                                                                               
   
uint32_t analog_z_vbat_read(void);

   
                                                        
   
uint32_t analog_z_vbat_millivolts(uint32_t reading);

   
                                                                                
   
uint32_t analog_z_thermistor_read(void);

   
                                                                                    
                                                                                           
   
int analog_z_conductivity_read(uint16_t *range, int len);

#endif                                  
