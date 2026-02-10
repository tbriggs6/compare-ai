# Sensor Firmware - Zephyr OS Migration

This directory contains the Zephyr OS port of the sensor firmware, replacing the Contiki-NG RTOS.

**Target:** TI CC1310/CC1352 (CC13xx family)  
**Status:** Phase 1 - Foundation (IN PROGRESS)  
**Language:** C  
**Build System:** CMake + Zephyr west  

---

## Directory Structure

```
zephyr_project/
├── CMakeLists.txt          # Build configuration
├── prj.conf                # Zephyr kernel config
├── west.yml                # Manifest (repositories)
│
├── boards/                 # Custom board definitions (future)
│   └── cc1310_cc1350_launchxl.overlay
│
├── src/
│   ├── main.c              # Entry point
│   ├── threads.h           # Thread definitions
│   ├── device_types.h      # Device type macros
│   │
│   ├── modules/            # Modular components
│   │   ├── config/         # Configuration management
│   │   ├── sensors/        # Sensor drivers
│   │   ├── command/        # Command service
│   │   ├── echo/           # Echo service
│   │   ├── network/        # 6LoWPAN/RPL (NEW)
│   │   └── storage/        # Flash/NVS (NEW)
│   │
│   └── nodes/              # Device-specific code
│       ├── water_node.c
│       ├── airborne_node.c
│       └── spinet.c
│
├── tests/                  # Unit tests
│   ├── sensors/            # Existing sensor tests (unchanged)
│   └── zephyr_integration/ # NEW: Zephyr-specific tests
│
└── README.md               # This file
```

---

## Quick Start

### Prerequisites

1. **Zephyr SDK** (v0.16+)
2. **West package manager**
3. **Python dependencies:** `pip install west`
4. **Build tools:** CMake, ninja, arm-none-eabi-gcc

### Installation (First Time Only)

```bash
# 1. Install Zephyr SDK
wget https://github.com/zephyrproject-rtos/sdk-ng/releases/download/v0.16.0/zephyr-sdk-0.16.0_linux-x86_64.tar.gz
tar xvf zephyr-sdk-0.16.0_linux-x86_64.tar.gz
cd zephyr-sdk-0.16.0
./setup.sh

# 2. Install west and dependencies
pip install west

# 3. Clone and initialize Zephyr workspace
west init -m https://github.com/zephyrproject-rtos/zephyr --mr main ~/zephyr-workspace
cd ~/zephyr-workspace
west update

# 4. Add this project as 'app'
# (Already configured in west.yml)
```

### Building

```bash
# For waterNode device
west build -p always -b cc1310_cc1350_launchxl -- -DDEVICE_TYPE=WATER_NODE

# For airborneNode device
west build -p always -b cc1310_cc1350_launchxl -- -DDEVICE_TYPE=AIRBORNE_NODE

# For spinet (router)
west build -p always -b cc1310_cc1350_launchxl -- -DDEVICE_TYPE=SPINET
```

### Flashing

```bash
# Flash to device (requires J-Link or compatible debugger)
west flash
```

### Serial Output

```bash
# Monitor UART output (Linux)
minicom -D /dev/ttyUSB0 -b 115200

# Or Windows
mode COM3 BAUD=115200
```

---

## Configuration

### Device Type Selection

Edit `prj.conf` to select which device to build:

```kconfig
# Choose one:
CONFIG_WATER_NODE=y
# CONFIG_AIRBORNE_NODE=y
# CONFIG_SPINET=y
```

Or pass via build command:
```bash
west build -- -DDEVICE_TYPE=WATER_NODE
```

### Network Settings

In `prj.conf`:

```kconfig
# TX Power (in dBm, -20 = ~1.5km range)
CONFIG_NET_L2_IEEE802154_RADIO_DFLT_TX_POWER=-20

# Logging level (0=OFF, 1=ERR, 2=WRN, 3=INF, 4=DBG)
CONFIG_LOG_DEFAULT_LEVEL=3
```

### Sensor Configuration

Edit device-specific files:
- `src/nodes/water_node.c` - Sensor intervals, thresholds
- `src/nodes/airborne_node.c` - Same for humidity node
- `src/modules/config/config.c` - Persistent settings

---

## Porting from Contiki-NG

### Key API Changes

#### 1. Timers
```c
// Contiki
etimer_set(&timer, CLOCK_SECOND / 10);
PROCESS_WAIT_UNTIL(etimer_expired(&timer));

// Zephyr
k_msleep(100);
```

#### 2. Processes → Threads
```c
// Contiki
PROCESS(name, "label");
PROCESS_THREAD(name, ev, data) { ... }

// Zephyr
void thread_func(void *p1, void *p2, void *p3) { ... }
K_THREAD_DEFINE(name, 1024, thread_func, NULL, NULL, NULL, 10, 0, 0);
```

#### 3. I2C
```c
// Contiki
I2C_Handle handle = i2c_arch_acquire(I2CBUS);
i2c_arch_write(handle, addr, data, len);

// Zephyr
const struct device *i2c = DEVICE_DT_GET(DT_NODELABEL(i2c0));
i2c_write(i2c, data, len, addr);
```

#### 4. NVS Configuration
```c
// Contiki
config_read(&config_struct);

// Zephyr
#include <zephyr/settings/settings.h>
settings_load_subtree("config");
```

#### 5. Networking
```c
// Contiki (custom messages)
messenger_send(&addr, seq, (void*)&msg, sizeof(msg));

// Zephyr (UDP over 6LoWPAN)
#include <zephyr/net/socket.h>
struct sockaddr_in6 dst;
sendto(sock, msg, sizeof(msg), 0, (struct sockaddr*)&dst, sizeof(dst));
```

---

## Build System Details

### CMakeLists.txt

- Specifies all source files
- Handles device type variants
- Configures include directories
- Sets compiler flags

### prj.conf

- Kernel configuration (memory, timers)
- Driver selection (I2C, GPIO, UART)
- Networking stack (6LoWPAN, UDP)
- Logging levels
- Power management

### west.yml

- Defines Zephyr base repository
- Manages dependencies
- Can add external modules/libraries

---

## Testing

### Unit Tests (Existing)

The existing unit tests in `tests/sensors/` remain unchanged and can be run outside Zephyr:

```bash
# From original project root
make -f tests/sensors/Makefile test
```

### Integration Tests (New)

Zephyr-specific tests will go in `tests/zephyr_integration/`:

```bash
# Build and run integration tests
west build -t test
```

### Hardware Testing

For CC13xx devices:

```bash
# Monitor real-time performance
west build -b cc1310_cc1350_launchxl -t menuconfig  # Optional: tweak settings
west build
west flash
# Monitor UART output
```

---

## Memory Usage

Typical configuration on CC1310 (128 KB Flash, 20 KB RAM):

```
Text:     ~45 KB (Zephyr kernel + app)
RO Data:  ~3 KB  (Strings, constants)
RW Data:  ~2 KB  (Global variables)
.bss:     ~8 KB  (Thread stacks, buffers)
Free RAM: ~7 KB  (Runtime heap)
```

If memory is tight:
1. Reduce `CONFIG_LOG_BUFFER_SIZE`
2. Lower `STACK_SIZE` constants in `threads.h`
3. Disable unneeded features in `prj.conf`

---

## Performance Targets

From PROJECT-CONTEXT.md:

| Metric | Target | Strategy |
|--------|--------|----------|
| Idle Time | >80% | Use k_msleep() efficiently |
| Command Latency | <2 sec | High priority command thread (priority 20) |
| Uptime | >12 weeks | Robust NVS, power management |
| Test Coverage | ≥80% | Maintain unit tests, add integration tests |

---

## Troubleshooting

### Build Fails: "zephyr not found"
```bash
# Ensure Zephyr SDK is installed and ZEPHYR_BASE is set
export ZEPHYR_BASE=$HOME/zephyr-workspace/zephyr
export ZEPHYR_SDK_INSTALL_DIR=$HOME/zephyr-sdk-0.16.0
```

### Flash Fails: "No debugger found"
- Verify J-Link probe is connected
- Check `west debug-server` (for GDB server mode)

### UART Output Garbled
- Verify baud rate: should be 115200
- Check /dev/ttyUSBX (correct USB port)

### Memory Errors (Crashes)
- Enable `CONFIG_STACK_SENTINEL=y` in prj.conf
- Run `west build -t ram_report` for memory map
- Check thread stack sizes in threads.h

---

## Development Workflow

### Making Changes

1. **Edit source files** in `src/modules/` or `src/nodes/`
2. **Rebuild:** `west build -p auto`
3. **Flash:** `west flash`
4. **Monitor:** Watch UART output for logs

### Device Tree Customization (Future)

Create `boards/cc1310_cc1350_launchxl.overlay`:

```devicetree
/ {
    aliases {
        led0 = &led0;
        led1 = &led1;
    };

    leds {
        compatible = "gpio-leds";
        led0: led0 {
            gpios = <&gpio0 6 GPIO_ACTIVE_HIGH>;
            label = "Red LED";
        };
    };
};

&i2c0 {
    clock-frequency = <I2C_BITRATE_STANDARD>;
    ms5637@77 {
        compatible = "ti,ms5637";
        reg = <0x77>;
    };
};
```

### Adding New Modules

1. Create `src/modules/newmodule/`
2. Add `.c` and `.h` files
3. Update `CMakeLists.txt`:
   ```cmake
   target_sources(app PRIVATE src/modules/newmodule/newmodule.c)
   ```
4. Add init call in `main.c`

---

## Phase Roadmap

**Phase 1** (Week 1-2): Foundation ✓ You are here
- [x] Zephyr project skeleton
- [x] CMakeLists.txt & prj.conf
- [x] Thread management framework
- [ ] Get first build working
- [ ] LED blink test

**Phase 2** (Week 2-3): Core Modules
- [ ] Config service (NVS adaptation)
- [ ] Storage service
- [ ] Echo service
- [ ] Command handler

**Phase 3** (Week 3-4): Sensor Drivers
- [ ] I2C abstraction layer
- [ ] MS5637, SI7210, SI7020, TCS3472 ports
- [ ] Analog ADC
- [ ] Testing with real hardware

**Phase 4** (Week 4-6): Networking
- [ ] 6LoWPAN interface setup
- [ ] RPL routing
- [ ] UDP messaging
- [ ] Mesh network formation

**Phase 5** (Week 6-8): Testing & Optimization
- [ ] Integration tests
- [ ] Power measurement
- [ ] Uptime testing
- [ ] Production optimization

---

## References

- **Zephyr Docs:** https://docs.zephyrproject.org/
- **CC13xx Board Guide:** https://docs.zephyrproject.org/latest/boards/arm/cc1310_cc1350_launchxl/doc/index.html
- **Networking Guide:** https://docs.zephyrproject.org/latest/connectivity/networking/ip-stack.html
- **Kernel API:** https://docs.zephyrproject.org/latest/kernel/index.html

---

## Next Steps

1. **Install Zephyr SDK and west** (see Prerequisites)
2. **Try building:** `west build -p always -b cc1310_cc1350_launchxl`
3. **Flash to device:** `west flash`
4. **Monitor UART:** Watch for boot messages
5. **Check LED blink** (verify basic I/O works)
6. **Proceed to Phase 2:** Core modules porting

---

**Status:** Phase 1 In Progress  
**Last Updated:** February 10, 2026  
**Migration Lead:** [TBD]
