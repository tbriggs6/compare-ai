  
                                                 
                                                         
   
#ifndef MODULES_MESSENGER_MESSENGER_Z_H_
#define MODULES_MESSENGER_MESSENGER_Z_H_

#include <stdint.h>

#define COMMAND_SERVER_PORT_Z 5323
#define MESSAGE_SERVER_PORT_Z 5555

                                                          
typedef struct {
	uint16_t u16[8];
} messenger_addr_t;

typedef int (*messenger_handler_t)(const uint8_t *inputdata, int inputlength,
				   uint8_t *outputdata, int *maxoutputlen);

   
                                                                        
                       
   
int messenger_z_init(void);

   
                                                            
                                                             
   
int messenger_z_send(const messenger_addr_t *remote_addr, uint16_t port,
		     uint16_t sequence, const void *data, int length);

   
                                                           
                                                        
   
void messenger_z_wait_reply(int timeout_ms);

   
                                              
   
int messenger_z_last_result_okack(void);

   
                                    
   
int messenger_z_recvd_rssi(void);

   
                                                            
   
void messenger_z_add_handler(uint32_t header, uint32_t min_len, uint32_t max_len,
			     messenger_handler_t handler);

#endif                                       
