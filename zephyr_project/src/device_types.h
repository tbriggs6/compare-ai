  
                          
  
                                                                    
                                                                            
                                                                
                                                      
   

#ifndef __DEVICE_TYPES_H__
#define __DEVICE_TYPES_H__

                     
#define DEVICE_TYPE_WATER_NODE     0x01
#define DEVICE_TYPE_AIRBORNE_NODE  0x02
#define DEVICE_TYPE_SPINET         0x03

                                               

#if defined(DEVICE_TYPE)

#if DEVICE_TYPE == WATER_NODE
    #define IS_WATER_NODE      1
    #define IS_AIRBORNE_NODE   0
    #define IS_SPINET          0
    #define DEVICE_NAME        "waterNode"
    #define DEVICE_ID_BYTE     DEVICE_TYPE_WATER_NODE

#elif DEVICE_TYPE == AIRBORNE_NODE
    #define IS_WATER_NODE      0
    #define IS_AIRBORNE_NODE   1
    #define IS_SPINET          0
    #define DEVICE_NAME        "airborneNode"
    #define DEVICE_ID_BYTE     DEVICE_TYPE_AIRBORNE_NODE

#elif DEVICE_TYPE == SPINET
    #define IS_WATER_NODE      0
    #define IS_AIRBORNE_NODE   0
    #define IS_SPINET          1
    #define DEVICE_NAME        "spinet"
    #define DEVICE_ID_BYTE     DEVICE_TYPE_SPINET

#else
    #error "Unknown DEVICE_TYPE"
#endif

#else
                                               
    #define IS_WATER_NODE      1
    #define IS_AIRBORNE_NODE   0
    #define IS_SPINET          0
    #define DEVICE_NAME        "waterNode"
    #define DEVICE_ID_BYTE     DEVICE_TYPE_WATER_NODE
#endif

                                                                            
                              
                                                                               

#if IS_WATER_NODE

                          
    #define HAS_PRESSURE_SENSOR    1                
    #define HAS_DEPTH_SENSOR       1                            
    #define HAS_COLOR_SENSOR       1                 
    #define HAS_ANALOG_SENSOR      1                                    
    #define HAS_HUMIDITY_SENSOR    0

                                             
    #define SENSOR_READ_INTERVAL   60000                  

                            
    #define REPORT_INTERVAL        120000                

                              
    #define NUM_SENSOR_THREADS     1
    #define HAS_COMMAND_HANDLER    1
    #define HAS_ROUTER             0

#elif IS_AIRBORNE_NODE

                              
    #define HAS_PRESSURE_SENSOR    0
    #define HAS_DEPTH_SENSOR       0
    #define HAS_COLOR_SENSOR       0
    #define HAS_ANALOG_SENSOR      1                            
    #define HAS_HUMIDITY_SENSOR    1                

                              
    #define SENSOR_READ_INTERVAL   30000                  

                            
    #define REPORT_INTERVAL        60000                

                              
    #define NUM_SENSOR_THREADS     1
    #define HAS_COMMAND_HANDLER    1
    #define HAS_ROUTER             0

#elif IS_SPINET

                                  
    #define HAS_PRESSURE_SENSOR    0
    #define HAS_DEPTH_SENSOR       0
    #define HAS_COLOR_SENSOR       0
    #define HAS_ANALOG_SENSOR      0
    #define HAS_HUMIDITY_SENSOR    0

                                        
    #define SENSOR_READ_INTERVAL   0
    #define REPORT_INTERVAL        0

                              
    #define NUM_SENSOR_THREADS     0
    #define HAS_COMMAND_HANDLER    0                                        
    #define HAS_ROUTER             1

#endif

                                                                            
                                    
                                                                               

typedef enum {
    MSG_GET_SENSOR_DATA    = 0x01,
    MSG_SET_CONFIG         = 0x02,
    MSG_GET_CONFIG         = 0x03,
    MSG_CALIBRATE_SENSOR   = 0x04,
    MSG_STATUS_REPORT      = 0x05,
    MSG_ECHO_REQUEST       = 0x06,
    MSG_ECHO_REPLY         = 0x07,
    MSG_ERROR              = 0xFF
} message_type_t;

                                                                            
                        
                                                                               

                                            
#define GATEWAY_PREFIX         "fd00::"
#define GATEWAY_PORT           5555

                                           
#define LOCAL_COMMAND_PORT     5555

                                                                            
                 
                                                                               

#define LOG_DEVICE_TYPE() \
    do { \
        LOG_INF("Device Type: %s (0x%02x)", DEVICE_NAME, DEVICE_ID_BYTE); \
    } while (0)

#endif                         
