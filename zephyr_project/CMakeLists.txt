                                                                
cmake_minimum_required(VERSION 3.20.0)
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(sensor_firmware_zephyr)

                                                                 
list(APPEND BOARD_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/boards)

                      
target_sources(app PRIVATE
    src/main.c
    src/threads.c
    src/device_types.c
    
                  
    src/modules/config/config.c
    src/modules/storage/storage.c
    src/modules/echo/echo.c
    src/modules/command/command.c
    src/modules/networking/network.c
    
                    
    src/modules/sensors/sensors.c
    src/modules/sensors/ms5637.c
    src/modules/sensors/si7210.c
    src/modules/sensors/si7020.c
    src/modules/sensors/tcs3472.c
    src/modules/sensors/analog.c
    src/modules/sensors/daylight.c
    
                          
    src/nodes/water_node.c
    src/nodes/airborne_node.c
    src/nodes/spinet.c
)

                     
target_include_directories(app PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/src/modules
)

                                 
target_compile_options(app PRIVATE
    -Wall
    -Wextra
    -Werror=implicit-function-declaration
    -Werror=format
    -Werror=int-conversion
)

                                                
target_compile_options(app PRIVATE
    -Wformat-nonliteral
    -Wvla
)

                                      
if(CONFIG_LTO)
    target_compile_options(app PRIVATE -flto)
endif()

                                              
                                                                                         

if(CONFIG_WATER_NODE)
    target_sources(app PRIVATE src/nodes/water_node_main.c)
    target_compile_definitions(app PRIVATE DEVICE_TYPE=WATER_NODE)
elseif(CONFIG_AIRBORNE_NODE)
    target_sources(app PRIVATE src/nodes/airborne_node_main.c)
    target_compile_definitions(app PRIVATE DEVICE_TYPE=AIRBORNE_NODE)
elseif(CONFIG_SPINET)
    target_sources(app PRIVATE src/nodes/spinet_main.c)
    target_compile_definitions(app PRIVATE DEVICE_TYPE=SPINET)
endif()
