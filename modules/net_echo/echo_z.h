  
                                                                      
                                                                   
   
#ifndef MODULES_NET_ECHO_ECHO_Z_H_
#define MODULES_NET_ECHO_ECHO_Z_H_

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

                                                                       
#define NET_ECHO_PORT 5323

   
                                                                         
                                              
                                                    
   
void net_echo_server_run(uint16_t port);

   
                                                                  
                                                                       
                                                                     
                               
                                                               
                               
                                                                 
                                                             
   
bool net_echo_client_send_once(const char *peer_addr, uint16_t port,
			       const uint8_t *payload, size_t len,
			       int wait_reply_ms);

#ifdef __cplusplus
}
#endif

#endif                                 
