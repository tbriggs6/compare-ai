  
                                           
                                                                  
   
#ifndef MODULES_COMMAND_COMMAND_Z_H_
#define MODULES_COMMAND_COMMAND_Z_H_

#include <stdint.h>

   
                                                                                   
                                                               
                                                     
   
int command_z_handler(const uint8_t *inputdata, int inputlength,
		      uint8_t *outputdata, int *maxoutputlen);

   
                                                                            
   
void command_z_register(void);

#endif                                   
