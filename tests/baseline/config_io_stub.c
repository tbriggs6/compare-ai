  
                                                
                                                                                 
   
#include <string.h>

                                                                                      
#include "config.h"

int config_read(config_t *config)
{
	memset(config, 0, sizeof(config_t));
	return 0;
}

int config_write(config_t *config)
{
	(void)config;
	return 0;
}
