  
                                                                  
  
                                                           
                                                             
                                                               
                                                 
                                                           
   

#ifndef __THREADS_H__
#define __THREADS_H__

#include <zephyr/kernel.h>

                                                                            
                                                     
                                                                    
                          
                                                                               

#define SENSOR_THREAD_PRIORITY     10                                          
#define COMMAND_THREAD_PRIORITY    20                                           
#define NETWORK_THREAD_PRIORITY    30                                
#define STATUS_THREAD_PRIORITY     50                                   

                                                                            
                             
                                                                       
                                                                               

#define SENSOR_STACK_SIZE          2048                              
#define COMMAND_STACK_SIZE         2048                                 
#define NETWORK_STACK_SIZE         4096                               
#define STATUS_STACK_SIZE          2048                            

                                                                            
                                                             
                                                                               

                                                    
void sensor_thread_func(void *p1, void *p2, void *p3);

                            
void command_thread_func(void *p1, void *p2, void *p3);

                            
void network_thread_func(void *p1, void *p2, void *p3);

                             
void status_thread_func(void *p1, void *p2, void *p3);

                                          
void router_thread_func(void *p1, void *p2, void *p3);

                                                                            
                                                       
                                                                               

extern k_tid_t sensor_tid;
extern k_tid_t command_tid;
extern k_tid_t network_tid;
extern k_tid_t status_tid;
extern k_tid_t router_tid;

                                                                            
                             
                                                                               

                                              
extern struct k_sem sensor_ready;

                                                               
extern struct k_msgq command_queue;

                                                           
extern struct k_msgq status_queue;

                                                                            
                                     
   
                
                                                                         
                                                                               

#define CREATE_SENSOR_THREAD() \
    K_THREAD_DEFINE(sensor_id, SENSOR_STACK_SIZE, sensor_thread_func, \
                    NULL, NULL, NULL, SENSOR_THREAD_PRIORITY, 0, 0)

#define CREATE_COMMAND_THREAD() \
    K_THREAD_DEFINE(command_id, COMMAND_STACK_SIZE, command_thread_func, \
                    NULL, NULL, NULL, COMMAND_THREAD_PRIORITY, 0, 0)

#define CREATE_NETWORK_THREAD() \
    K_THREAD_DEFINE(network_id, NETWORK_STACK_SIZE, network_thread_func, \
                    NULL, NULL, NULL, NETWORK_THREAD_PRIORITY, 0, 0)

#define CREATE_STATUS_THREAD() \
    K_THREAD_DEFINE(status_id, STATUS_STACK_SIZE, status_thread_func, \
                    NULL, NULL, NULL, STATUS_THREAD_PRIORITY, 0, 0)

#define CREATE_ROUTER_THREAD() \
    K_THREAD_DEFINE(router_id, STATUS_STACK_SIZE, router_thread_func, \
                    NULL, NULL, NULL, STATUS_THREAD_PRIORITY, 0, 0)

#endif                    
