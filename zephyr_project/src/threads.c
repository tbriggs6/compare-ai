  
                                                       
  
                                               
                                  
                                      
                                        
                                         
   

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include "threads.h"
#include "device_types.h"

LOG_MODULE_REGISTER(threads, CONFIG_LOG_DEFAULT_LEVEL);

                                                                            
                               
                                                                               

                                                  
struct k_sem sensor_ready = K_SEM_INITIALIZER(sensor_ready, 0, 1);

                                                   
struct k_msgq command_queue;
struct k_msgq status_queue;

                                      
K_THREAD_STACK_DEFINE(sensor_stack, SENSOR_STACK_SIZE);
K_THREAD_STACK_DEFINE(command_stack, COMMAND_STACK_SIZE);
K_THREAD_STACK_DEFINE(network_stack, NETWORK_STACK_SIZE);
K_THREAD_STACK_DEFINE(status_stack, STATUS_STACK_SIZE);
K_THREAD_STACK_DEFINE(router_stack, STATUS_STACK_SIZE);

struct k_thread sensor_thread_data;
struct k_thread command_thread_data;
struct k_thread network_thread_data;
struct k_thread status_thread_data;
struct k_thread router_thread_data;

k_tid_t sensor_tid;
k_tid_t command_tid;
k_tid_t network_tid;
k_tid_t status_tid;
k_tid_t router_tid;

                                                                            
                                                 
   
                                    
                      
                         
                      
                    
                                         
  
                                         
                                                                               

void sensor_thread_func(void *p1, void *p2, void *p3)
{
    ARG_UNUSED(p1);
    ARG_UNUSED(p2);
    ARG_UNUSED(p3);

    LOG_INF("Sensor thread started (priority %d)", SENSOR_THREAD_PRIORITY);

#if IS_WATER_NODE
    LOG_INF("  - MS5637 (pressure) %s",
            HAS_PRESSURE_SENSOR ? "enabled" : "disabled");
    LOG_INF("  - SI7210 (depth) %s",
            HAS_DEPTH_SENSOR ? "enabled" : "disabled");
    LOG_INF("  - TCS3472 (color) %s",
            HAS_COLOR_SENSOR ? "enabled" : "disabled");
    LOG_INF("  - ADC (battery) %s",
            HAS_ANALOG_SENSOR ? "enabled" : "disabled");
#elif IS_AIRBORNE_NODE
    LOG_INF("  - SI7020 (humidity) %s",
            HAS_HUMIDITY_SENSOR ? "enabled" : "disabled");
    LOG_INF("  - ADC (battery) %s",
            HAS_ANALOG_SENSOR ? "enabled" : "disabled");
#endif

                                                 
    while (1) {
                                
                                         

                                       
        k_sem_give(&sensor_ready);

                                            
        LOG_DBG("Sensor thread sleeping for %u ms", SENSOR_READ_INTERVAL);
        k_msleep(SENSOR_READ_INTERVAL);
    }
}

                                                                            
                         
   
                                          
                    
               
                     
  
                                           
                                                                               

void command_thread_func(void *p1, void *p2, void *p3)
{
    ARG_UNUSED(p1);
    ARG_UNUSED(p2);
    ARG_UNUSED(p3);

    LOG_INF("Command handler thread started (priority %d)",
            COMMAND_THREAD_PRIORITY);

                                                           
                                                              
                             

                                              
    while (1) {
                                                
                                                    

                                               
        LOG_DBG("Processing command");

                                              
        k_msleep(100);
    }
}

                                                                            
                               
   
                            
                              
                       
                                    
  
                        
                                                                               

void network_thread_func(void *p1, void *p2, void *p3)
{
    ARG_UNUSED(p1);
    ARG_UNUSED(p2);
    ARG_UNUSED(p3);

    LOG_INF("Network thread started (priority %d)", NETWORK_THREAD_PRIORITY);

                                        
                         
                        

                                               
    while (1) {
                                                        
                                                                  
        LOG_DBG("Network thread monitoring");

                                               
        k_msleep(5000);                               
    }
}

                                                                            
                          
   
                                             
                                     
                    
                             
  
                                      
                                                                               

void status_thread_func(void *p1, void *p2, void *p3)
{
    ARG_UNUSED(p1);
    ARG_UNUSED(p2);
    ARG_UNUSED(p3);

    LOG_INF("Status reporting thread started (priority %d)",
            STATUS_THREAD_PRIORITY);

                                                     
    while (1) {
                                              
        LOG_DBG("Waiting for sensor data...");
        k_sem_take(&sensor_ready, K_FOREVER);

                                               
                                                                
                                

        LOG_INF("Status report sent");

                                              
        k_msleep(REPORT_INTERVAL);
    }
}

                                                                            
                              
   
                                   
                            
                                            
                          
  
                                                  
                                                                               

void router_thread_func(void *p1, void *p2, void *p3)
{
    ARG_UNUSED(p1);
    ARG_UNUSED(p2);
    ARG_UNUSED(p3);

    LOG_INF("Router thread started (priority %d)", STATUS_THREAD_PRIORITY);

                                           
                                
                             

                                              
    while (1) {
                                                        
        LOG_DBG("Router monitoring");

        k_msleep(10000);                                
    }
}

                                                                            
                  
   
                                                                
                                                     
                                                                               

void threads_create_all(void)
{
    LOG_INF("Creating application threads...");

#if (IS_WATER_NODE || IS_AIRBORNE_NODE)
                                         
    sensor_tid = k_thread_create(
        &sensor_thread_data,
        sensor_stack,
        SENSOR_STACK_SIZE,
        sensor_thread_func,
        NULL, NULL, NULL,
        SENSOR_THREAD_PRIORITY,
        0,             
        K_NO_WAIT
    );
    k_thread_name_set(sensor_tid, "sensor");
    LOG_INF("  Created: sensor thread (TID=%p)", (void *)sensor_tid);

    command_tid = k_thread_create(
        &command_thread_data,
        command_stack,
        COMMAND_STACK_SIZE,
        command_thread_func,
        NULL, NULL, NULL,
        COMMAND_THREAD_PRIORITY,
        0,
        K_NO_WAIT
    );
    k_thread_name_set(command_tid, "command");
    LOG_INF("  Created: command thread (TID=%p)", (void *)command_tid);

    status_tid = k_thread_create(
        &status_thread_data,
        status_stack,
        STATUS_STACK_SIZE,
        status_thread_func,
        NULL, NULL, NULL,
        STATUS_THREAD_PRIORITY,
        0,
        K_NO_WAIT
    );
    k_thread_name_set(status_tid, "status");
    LOG_INF("  Created: status thread (TID=%p)", (void *)status_tid);

#elif IS_SPINET
                                 
    router_tid = k_thread_create(
        &router_thread_data,
        router_stack,
        STATUS_STACK_SIZE,
        router_thread_func,
        NULL, NULL, NULL,
        STATUS_THREAD_PRIORITY,
        0,
        K_NO_WAIT
    );
    k_thread_name_set(router_tid, "router");
    LOG_INF("  Created: router thread (TID=%p)", (void *)router_tid);

#endif                             

                                      
    network_tid = k_thread_create(
        &network_thread_data,
        network_stack,
        NETWORK_STACK_SIZE,
        network_thread_func,
        NULL, NULL, NULL,
        NETWORK_THREAD_PRIORITY,
        0,
        K_NO_WAIT
    );
    k_thread_name_set(network_tid, "network");
    LOG_INF("  Created: network thread (TID=%p)", (void *)network_tid);

    LOG_INF("All threads created successfully");
}

                                                                            
                      
                                                                               

void threads_dump_info(void)
{
      
                                           
                                                           
       

    LOG_INF("=== Thread Info ===");

#if (IS_WATER_NODE || IS_AIRBORNE_NODE)
    LOG_INF("Sensor:  TID=%p Priority=%d",
            (void *)sensor_tid, SENSOR_THREAD_PRIORITY);
    LOG_INF("Command: TID=%p Priority=%d",
            (void *)command_tid, COMMAND_THREAD_PRIORITY);
    LOG_INF("Status:  TID=%p Priority=%d",
            (void *)status_tid, STATUS_THREAD_PRIORITY);
#elif IS_SPINET
    LOG_INF("Router:  TID=%p Priority=%d",
            (void *)router_tid, STATUS_THREAD_PRIORITY);
#endif

    LOG_INF("Network: TID=%p Priority=%d",
            (void *)network_tid, NETWORK_THREAD_PRIORITY);

    LOG_INF("================================");
}
