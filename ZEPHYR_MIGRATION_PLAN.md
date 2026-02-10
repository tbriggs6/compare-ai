# Contiki-NG to Zephyr OS Migration Plan

## Executive Summary

This document outlines the migration of the water sensor firmware from Contiki-NG to Zephyr OS while preserving the existing modular architecture and 6LoWPAN/RPL mesh networking capabilities.

**Key Goal:** Fix timing-related bugs in CC13xx long-range mode while maintaining all current functionality.

**Timeline Estimate:** 6-8 weeks in phases
**Complexity:** High - Full OS replacement with careful API mapping
**Risk:** Medium - Zephyr is mature and well-tested on CC13xx

---

## Current Architecture (Contiki-NG)

### Device Types
- **waterNode** - Main sensor node (MS5637, SI7210, TCS3472, analog)
- **airborneNode** - Range extender (SI7020, mesh relay)
- **spinet** - Edge router (6LoWPAN<->Internet gateway)

### Core Modules
```
modules/
├── command/       - Remote command handler (Set/Get config)
├── config/        - Persistent configuration (NVS)
├── echo/          - Ping/echo service
├── messenger/     - Message service with ACK
├── sensors/       - Sensor drivers + calibration
│   ├── ms5637     - Pressure sensor
│   ├── si7210     - Hall effect (depth)
│   ├── si7020     - Humidity/temp
│   ├── tcs3472    - Color/turbidity
│   └── analog     - Battery/conductivity
└── spiffs/        - File storage (NVS)
```

### Networking Stack
- 6LoWPAN network layer
- RPL routing protocol
- TSCH MAC (time-slotted)
- CC13xx RF driver

### Known Issues (Timing-Related)
- TSCH synchronization problems in long-range mode
- Timer drift on CC13xx
- Interrupt latency issues
- Process scheduling jitter

---

## Zephyr OS Advantages

### 1. Better RTOS Design
- **Deterministic timing** - Kernel with fixed priority scheduling
- **Better timer accuracy** - Hardware timer integration
- **Improved interrupt handling** - Lower latency
- **Clear power management** - Dynamic frequency scaling

### 2. CC13xx Support
- **Official TI integration** - Maintained SimpleLink driver
- **Long-range mode** - Better LORA/Sub-GHz handling
- **Bootloader** - Proper secure boot support
- **Drivers** - Better I2C, ADC, GPIO implementations

### 3. Networking Stack
- **Native 6LoWPAN** - Full RFC compliance
- **RPL routing** - Mature implementation
- **COAP** - Built-in instead of custom messages
- **Security** - 6LoWPAN security, DTLS support

### 4. Development Experience
- **Modern build system** - CMake (not custom makefiles)
- **Device tree** - Hardware configuration abstraction
- **Logging framework** - Structured, efficient logging
- **Debugging** - Better UART/SWD integration

---

## Phase-by-Phase Migration

### PHASE 1: Foundation & Build System (Week 1-2)
**Goal:** Get Zephyr project skeleton building with CC13xx support

- [x] Create Zephyr project structure
- [ ] CMakeLists.txt and prj.conf setup
- [ ] Device tree overlay for custom hardware
- [ ] Board definition (CC1310/CC1352)
- [ ] Basic project builds and flashes

**Deliverable:** `zephyr_project/` with working build system

### PHASE 2: Core Modules (Week 2-3)
**Goal:** Migrate non-networking modules with minimal changes

- [ ] Configuration module (NVS->Zephyr settings API)
- [ ] Echo service (simple UDP echo)
- [ ] Command handler (message parsing)
- [ ] Persistent storage (flash wear-leveling)

**Deliverable:** Core services functional

### PHASE 3: Sensor Drivers (Week 3-4)
**Goal:** Port sensor drivers, reuse calibration logic

- [ ] I2C driver abstraction
- [ ] MS5637 conversion (minimal changes)
- [ ] SI7210 conversion
- [ ] SI7020 conversion
- [ ] TCS3472 conversion
- [ ] Analog ADC interface

**Key Change:** Replace Contiki process model with Zephyr threads

**Deliverable:** All sensors reading and reporting data

### PHASE 4: Networking Stack (Week 4-6)
**Goal:** Replace 6LoWPAN/RPL/TSCH stack

**Major Changes Required:**
1. Remove Contiki process/network calls
2. Implement UDP communication
3. Setup 6LoWPAN network interface
4. Configure RPL daemon
5. TSCH/CSMA MAC configuration

**Optional - Use COAP Instead of Custom Messages:**
- Smaller code footprint
- Standard protocol support
- Better interoperability

**Deliverable:** Mesh network formed, nodes communicating

### PHASE 5: Testing & Optimization (Week 6-8)
**Goal:** Validate timing fixes, optimize for battery life

**Tasks:**
- Unit tests for all modules
- Long-range RF testing
- Power consumption measurement
- Uptime testing (>12 weeks target)
- Latency validation (<2 seconds)

**Deliverable:** Production-ready firmware

---

## Detailed API Mapping

### Storage (NVS)

**Contiki:**
```c
config_read(&config_struct);
config_write(&config_struct);
```

**Zephyr:**
```c
#include <zephyr/settings/settings.h>

settings_load_subtree("config");
settings_save_one("config/param", &value, size);
```

### Processes → Threads

**Contiki:**
```c
PROCESS(name, "description");
PROCESS_THREAD(name, ev, data) {
    PROCESS_BEGIN();
    while(1) {
        PROCESS_WAIT_EVENT();
        // handle event
    }
    PROCESS_END();
}
```

**Zephyr:**
```c
#include <zephyr/kernel.h>

void thread_func(void *p1, void *p2, void *p3) {
    while (1) {
        // do work or wait on semaphore
        k_sleep(K_MSEC(100));
    }
}

K_THREAD_DEFINE(name, 1024, thread_func, NULL, NULL, NULL,
                7, 0, 0);
```

### Timers

**Contiki:**
```c
static struct etimer timer;
etimer_set(&timer, CLOCK_SECOND / 10);
PROCESS_WAIT_UNTIL(etimer_expired(&timer));
```

**Zephyr:**
```c
#include <zephyr/kernel.h>

k_sleep(K_MSEC(100));  // Simple sleep

// Or timer structures:
struct k_timer my_timer;
k_timer_init(&my_timer, timer_callback, NULL);
k_timer_start(&my_timer, K_MSEC(100), K_MSEC(100));
```

### I2C Drivers

**Contiki:**
```c
I2C_Handle handle = i2c_arch_acquire(I2CBUS);
i2c_arch_write(handle, addr, data, len);
i2c_arch_write_read(handle, addr, write_data, wlen, read_data, rlen);
i2c_arch_release(handle);
```

**Zephyr:**
```c
#include <zephyr/drivers/i2c.h>

const struct device *i2c_dev = DEVICE_DT_GET(DT_NODELABEL(i2c0));

i2c_write(i2c_dev, data, len, addr);
i2c_write_read(i2c_dev, addr, write_data, wlen, read_data, rlen);
```

### Networking (6LoWPAN)

**Contiki (Custom Messages):**
```c
messenger_send(&remote_addr, sequence, (void*)&message, sizeof(message));
```

**Zephyr (UDP):**
```c
#include <zephyr/net/socket.h>

struct sockaddr_in6 dst_addr = {
    .sin6_family = AF_INET6,
    .sin6_port = htons(5555),
};
inet_pton(AF_INET6, "::", &dst_addr.sin6_addr);

int sock = socket(AF_INET6, SOCK_DGRAM, IPPROTO_UDP);
sendto(sock, message, sizeof(message), 0, (struct sockaddr *)&dst_addr, sizeof(dst_addr));
```

### Logging

**Contiki:**
```c
#define LOG_MODULE "MODULE"
#define LOG_LEVEL LOG_LEVEL_DBG
LOG_INFO("message\n");
LOG_ERR("error\n");
```

**Zephyr:**
```c
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(module, LOG_LEVEL_DBG);
LOG_INF("message");
LOG_ERR("error");
```

---

## Directory Structure (Target)

```
zephyr_project/
├── CMakeLists.txt
├── prj.conf                          # Kconfig settings
├── west.yml                          # Manifest file
│
├── boards/
│   └── cc1310_cc1350_launchxl.overlay  # Hardware customization
│
├── src/
│   ├── main.c                        # Entry point
│   ├── device_types.h                # Device classification
│   │
│   ├── modules/
│   │   ├── config/
│   │   │   ├── config.h
│   │   │   └── config.c              # ~200 lines, mostly unchanged
│   │   ├── sensors/
│   │   │   ├── ms5637.h/c
│   │   │   ├── si7210.h/c
│   │   │   ├── si7020.h/c
│   │   │   ├── tcs3472.h/c
│   │   │   └── analog.h/c
│   │   ├── command/
│   │   │   ├── command.h
│   │   │   └── command.c              # Needs message parsing update
│   │   ├── echo/
│   │   │   └── echo.c
│   │   ├── networking/
│   │   │   ├── network.h
│   │   │   └── network.c              # NEW: Zephyr networking
│   │   └── storage/
│   │       └── storage.c
│   │
│   ├── nodes/
│   │   ├── water_node.h
│   │   ├── water_node.c              # Main sensor loop
│   │   ├── airborne_node.h
│   │   ├── airborne_node.c           # Humidity/relay
│   │   └── spinet.c                  # Edge router
│   │
│   └── threads.h                     # Thread definitions
│
├── tests/
│   ├── sensors/                      # Existing unit tests (no changes)
│   └── zephyr_integration/           # NEW: Integration tests
│
└── README.md                         # Migration notes

```

---

## Key Implementation Decisions

### 1. Message Format
**Decision:** Keep current binary message format initially, add COAP support in Phase 5

*Rationale:* Minimize changes in Phase 1-4, add standard protocol when networking stable

### 2. Thread Model
**Decision:** Convert Contiki processes to Zephyr threads (1:1 mapping)

```c
// Contiki: send_cal_proc, send_data_proc, sensor_process → Zephyr: 3 threads
```

### 3. Timing
**Decision:** Use `k_msleep()` for all delays, native timers only when needed

*Benefits:* Matches Zephyr patterns, easier to understand, better power management

### 4. Storage
**Decision:** migrate NVS to Zephyr settings API + flash storage

*Changes:* Deprecate SPIFFS (Zephyr has better NVS), use native flash drivers

### 5. Networking
**Decision (Phase 1):** UDP over 6LoWPAN (minimal changes)
**Decision (Phase 5):** Optional migration to COAP for better interop

---

## Configuration Changes

### prj.conf (Zephyr)

```kconfig
# Kernel
CONFIG_KERNEL_MEM_POOL=y
CONFIG_MAIN_STACK_SIZE=4096
CONFIG_IDLE_STACK_SIZE=1024

# Threads
CONFIG_THREAD_NAME=y
CONFIG_THREAD_PRIORITY_CEILING=60

# Drivers
CONFIG_I2C=y
CONFIG_ADC=y
CONFIG_GPIO=y

# Networking
CONFIG_NETWORKING=y
CONFIG_NET_IPV6=y
CONFIG_NET_L2_IEEE802154=y
CONFIG_NET_L2_IEEE802154_RADIO_DFLT_TX_POWER=-20
CONFIG_NET_SHELL=y

# 6LoWPAN
CONFIG_NET_6LO=y
CONFIG_NET_UDP=y

# RPL/Routing
CONFIG_NET_IPV6_NBR_CACHE=y
CONFIG_NET_IPV6_MLD=y

# Storage
CONFIG_SETTINGS=y
CONFIG_SETTINGS_RUNTIME=y
CONFIG_FLASH=y

# Logging
CONFIG_LOG=y
CONFIG_LOG_MODE_IMMEDIATE=y
CONFIG_LOG_DEFAULT_LEVEL=3

# Power Management
CONFIG_PM=y
CONFIG_PM_DEVICE=y

# CC13xx Specific
CONFIG_SERIAL=y
CONFIG_UART_INTERRUPT_DRIVEN=y
CONFIG_IEEE802154_CC13XX_CC26XX=y
```

---

## Testing Strategy

### Phase 3 Testing (Sensors)
- Use existing unit tests from `tests/sensors/`
- Verify data conversion accuracy
- Test I2C error handling

### Phase 4 Testing (Networking)
- Ping tests between mesh nodes
- Packet loss measurement
- Topology formation
- Long-range communication

### Phase 5 Testing (Integration)
- 12-week uptime test on real hardware
- Battery life measurement (target: >12 weeks)
- Latency validation (<2 seconds command response)
- Idle time analysis (target: >80%)
- Stress tests (rapid config changes, sensor failures)

---

## Risk Mitigation

| Risk | Impact | Mitigation |
|------|--------|-----------|
| Networking stack differences | High | Keep custom message format initially, test thoroughly |
| Power consumption increase | High | Profile early, use Zephyr PM framework |
| CC13xx driver issues | Medium | Use official TI/Zephyr drivers, rely on community support |
| Thread scheduling differences | Medium | Detailed testing of timing-critical paths |
| Configuration migration | Low | Write automated migration script |

---

## Success Criteria

- [ ] All 3 device types (waterNode, airborneNode, spinet) compile and run
- [ ] Mesh network forms with RPL routing
- [ ] All sensors read and report data correctly
- [ ] Command/response latency < 2 seconds
- [ ] Idle time > 80%
- [ ] No memory leaks (valgrind/Zephyr heap analysis)
- [ ] Uptime > 12 weeks (continuous test)
- [ ] Unit tests pass (>80% coverage maintained)

---

## Resources & References

### Zephyr Documentation
- https://docs.zephyrproject.org/
- CC13xx/CC26xx board: https://docs.zephyrproject.org/latest/boards/arm/cc1310_cc1350_launchxl/doc/index.html
- 6LoWPAN networking: https://docs.zephyrproject.org/latest/connectivity/networking/ip-stack.html
- Settings API: https://docs.zephyrproject.org/latest/services/storage/settings/index.html

### Getting Started
1. Install Zephyr: https://docs.zephyrproject.org/latest/develop/getting_started/index.html
2. Set up West: `west init zephyr_project`
3. Configure CC13xx board
4. Build sample: `west build -p always`

---

## Next Steps

1. **Immediate:** Review this plan with team
2. **Week 1:** Clone Zephyr, create initial project structure
3. **Week 2:** Get LED blinking on CC13xx (verify toolchain)
4. **Week 2-3:** Implement Phase 1 & 2 (config, echo services)
5. **Week 3-4:** Port sensor drivers (Phase 3)
6. **Week 4-6:** Networking integration (Phase 4)
7. **Week 6-8:** Testing and optimization (Phase 5)

---

## Appendix: Quick Command Reference

```bash
# Install Zephyr SDK
wget https://github.com/zephyrproject-rtos/sdk-ng/releases/download/v0.16.0/zephyr-sdk-0.16.0_linux-x86_64.tar.gz
tar xvf zephyr-sdk-0.16.0_linux-x86_64.tar.gz

# Create project
west init -m https://github.com/zephyrproject-rtos/zephyr --mr main zephyr_project
cd zephyr_project
west update

# Build for CC1310
west build -b cc1310_cc1350_launchxl

# Flash
west flash

# Monitor
west espresso  # Or picocom /dev/ttyUSB0 115200
```

---

**Document Version:** 1.0  
**Date:** February 10, 2026  
**Status:** Ready for Phase 1 Implementation
