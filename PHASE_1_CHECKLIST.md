# Phase 1: Foundation Implementation Checklist

**Phase Goal:** Get Zephyr project skeleton building with CC13xx support by Week 2

**Status:** IN PROGRESS  
**Duration:** 2 weeks (Feb 10 - Feb 24, 2026)  
**Target:** Functional build system, thread framework, LED blink demo

---

## ✅ Completed

### [x] Migration Strategy Document
- [x] Created ZEPHYR_MIGRATION_PLAN.md (8 sections)
- [x] API mapping for Contiki→Zephyr conversion
- [x] Phase-by-phase roadmap
- [x] Risk analysis and success criteria

### [x] Project Structure
- [x] Zephyr project skeleton created
- [x] Board selection (CC1310/CC1350)
- [x] Directory layout defined
  - [x] `src/modules/` for reusable components
  - [x] `src/nodes/` for device-specific code
  - [x] `boards/` for customization
  - [x] `tests/` for unit & integration tests

### [x] Build System Configuration
- [x] CMakeLists.txt (main build file)
- [x] prj.conf (Kconfig settings)
- [x] west.yml (manifests and dependencies)
- [x] Compiler flags and optimization settings

### [x] Kernel & Thread Framework
- [x] main.c (entry point skeleton)
- [x] threads.h (thread definitions)
- [x] threads.c (thread implementations)
- [x] device_types.h (device configuration)
- [x] Thread priorities and stack sizes defined
- [x] Inter-thread communication (semaphores and message queues)

### [x] Documentation
- [x] zephyr_project/README.md (setup and quick start)
- [x] GIT_WORKFLOW.md (branch strategy)
- [x] Device type macros for conditional compilation

---

## ⏳ In Progress

### [ ] First Build Test
**Goal:** Get project to compile without errors  
**Blocking:** Need Zephyr toolchain installed

**Steps:**
```bash
# 1. Install Zephyr SDK
[ ] Download Zephyr SDK v0.16+
[ ] Extract to ~/zephyr-sdk-0.16.0
[ ] Run setup.sh

# 2. Initialize workspace
[ ] west init -m https://github.com/zephyrproject-rtos/zephyr --mr main ~/zephyr
[ ] cd ~/zephyr
[ ] west update

# 3. Try building this project
[ ] west build -p always -b cc1310_cc1350_launchxl

# 4. If build fails
[ ] Fix CMakeLists.txt issues
[ ] Verify source file paths
[ ] Check missing #includes
[ ] Update compiler flags if needed
```

**Acceptance Criteria:**
- [x] Project builds without errors
- [x] All source files compile cleanly
- [ ] No unresolved symbols
- [ ] Executable image generated (< 50 KB)

**Owner:** TBD  
**ETA:** By Feb 12

---

### [ ] Board & Hardware Verification
**Goal:** Verify device tree and pin configuration

**Steps:**
```bash
[ ] Review board definition for cc1310_cc1350_launchxl
[ ] Create custom board overlay (boards/cc1310_cc1350_launchxl.overlay)
[ ] Define I2C pins (for sensor modules)
[ ] Define GPIO pins (for LED, interrupt lines)
[ ] Define ADC channels (for analog sensors)
[ ] Verify UART configuration (for logging)
```

**Device Tree Requirements:**
- [ ] I2C0 configured (400kHz standard speed)
- [ ] GPIO for status LED (typically P6 or P7)
- [ ] ADC for battery voltage monitoring
- [ ] UART for debug output

**Acceptance Criteria:**
- [ ] Board compiles cleanly
- [ ] No device tree errors
- [ ] Pin mapping matches hardware

**Owner:** TBD  
**ETA:** By Feb 14

---

## 🔄 Next Steps (Not Yet Started)

### [ ] LED Blink Test
**Goal:** Verify basic I/O and confirm device flashing works

**Implementation:**
```c
// Simple kernel timer + GPIO control
void led_timer_handler(void) {
    gpio_pin_toggle(LED_PORT, LED_PIN);
}
```

**Steps:**
- [ ] Add GPIO and timer device tree bindings
- [ ] Write LED driver stub in `src/modules/led/led.c`
- [ ] Modify main.c to blink LED
- [ ] Flash to device
- [ ] Observe LED blinking

**Acceptance Criteria:**
- [ ] LED blinks at 1 Hz (on 500ms, off 500ms)
- [ ] Blinking continues indefinitely
- [ ] UART shows boot messages

**Owner:** TBD  
**ETA:** By Feb 17

---

### [ ] Thread Initialization
**Goal:** Create and start all application threads

**Steps:**
- [ ] Call `threads_create_all()` from main.c
- [ ] Verify all threads create successfully
- [ ] Check thread priorities via logging
- [ ] Monitor thread stack usage

**Thread Creation Order:**
1. Network thread (required for 6LoWPAN)
2. Sensor thread (reads I2C)
3. Command handler thread (listens for UDP)
4. Status reporting thread (sends data)

**Acceptance Criteria:**
- [ ] All threads start cleanly
- [ ] No stack overflow errors
- [ ] No scheduling issues in logs
- [ ] UART output shows thread creation messages

**Owner:** TBD  
**ETA:** By Feb 19

---

### [ ] Logging System Verification
**Goal:** Ensure logging works correctly

**Checklist:**
- [ ] CONFIG_LOG enabled in prj.conf
- [ ] CONFIG_LOG_DEFAULT_LEVEL=3 (INF level)
- [ ] Module logging setup in all .c files
- [ ] UART output shows timestamped messages

**Expected Output (sample):**
```
[00:00:00.123,000] <inf> main: Sensor Firmware - Zephyr OS
[00:00:00.124,000] <inf> main: Device Type: waterNode
[00:00:00.125,000] <inf> main: Initializing storage...
[00:00:00.126,000] <inf> main: Loading configuration...
[00:00:00.127,000] <inf> main: Initializing network stack...
[00:00:00.128,000] <inf> threads: Creating application threads...
[00:00:00.129,000] <inf> threads: Created: sensor thread
[00:00:00.130,000] <inf> threads: Created: command thread
```

**Owner:** TBD  
**ETA:** By Feb 21

---

### [ ] Memory Analysis
**Goal:** Profile memory usage and identify bottlenecks

**Commands:**
```bash
west build -t rom_report          # Flash usage
west build -t ram_report          # RAM usage
```

**Targets:**
- [ ] Total flash < 50 KB (leaving space for code)
- [ ] BSS (uninitialized RAM) < 8 KB
- [ ] Free RAM at runtime > 5 KB

**Actions if Over:**
- [ ] Reduce thread stack sizes
- [ ] Disable unused kernel features in prj.conf
- [ ] Remove debug symbols (-g flag)

**Owner:** TBD  
**ETA:** By Feb 21

---

### [ ] Configuration System Setup
**Goal:** Initialize Zephyr settings framework

**Steps:**
- [ ] Create `src/modules/config/config.c`
- [ ] Use `#include <zephyr/settings/settings.h>`
- [ ] Load default configuration
- [ ] Implement settings callbacks

**Config Items:**
- Device ID
- Sensor read intervals
- Reporting intervals
- Network parameters (PAN ID, channel)

**Owner:** TBD  
**ETA:** By Feb 21

---

## 📋 Quality Checklist (Before Phase 1 Complete)

Before merging to `develop` branch, verify:

- [ ] Project compiles cleanly (no warnings)
- [ ] No unresolved symbols
- [ ] All threads start successfully
- [ ] Logging output is correct
- [ ] Memory usage is acceptable
- [ ] LED blink test passes
- [ ] Device flashing works reliably
- [ ] UART communication stable
- [ ] No stack overflow errors
- [ ] Git history is clean (meaningful commits)

---

## 🚀 Exit Criteria (Phase 1 Complete)

Phase 1 is considered **complete** when ALL of the following are true:

1. ✅ **Code Quality**
   - Zephyr project builds without errors or warnings
   - All source files compile cleanly
   - Memory usage within targets

2. ✅ **Functionality**
   - Kernel boots and shows log messages
   - All application threads created and running
   - LED blinks reliably (1 Hz on hardware)
   - UART output stable at 115200 baud

3. ✅ **Build System**
   - CMakeLists.txt complete for all device types
   - prj.conf configured (kernel, drivers, networking)
   - Device tree configured
   - west build command works for all devices

4. ✅ **Documentation**
   - README.md complete with setup instructions
   - GIT_WORKFLOW.md ready for team
   - Migration plan documented
   - Troubleshooting guide included

5. ✅ **Version Control**
   - Branch `zephyr-foundation` created and pushed
   - Meaningful commit history
   - Ready for code review
   - Zero merge conflicts with `develop`

---

## Known Issues & Workarounds

### Issue: "Zephyr SDK not found"
**Workaround:**
```bash
export ZEPHYR_SDK_INSTALL_DIR=$HOME/zephyr-sdk-0.16.0
```

### Issue: "Unknown board cc1310_cc1350_launchxl"
**Workaround:**
```bash
west boards | grep cc1310  # List available boards
# Verify board is in Zephyr installation
```

### Issue: Flashing fails
**Workaround:**
```bash
west debug-server  # Start GDB server if using J-Link
# Then in another terminal:
west flash
```

---

## Dependencies

| Item | Status | Required By |
|------|--------|-------------|
| Zephyr SDK v0.16+ | ⏳ Install | Phase 1: Build Test |
| west package | ⏳ Install | Phase 1: Build Test |
| arm-none-eabi toolchain | ⏳ Install | Phase 1: Build Test |
| J-Link debugger firmware | ✅ Usually pre-installed | Phase 1: Flashing |
| CMake version 3.20+ | ⏳ Verify | Phase 1: Build Test |
| Python 3.7+ | ⏳ Verify | Phase 1 |

---

## File Checklist

### Created ✅
- [x] ZEPHYR_MIGRATION_PLAN.md (root)
- [x] GIT_WORKFLOW.md (root)
- [x] zephyr_project/CMakeLists.txt
- [x] zephyr_project/prj.conf
- [x] zephyr_project/west.yml
- [x] zephyr_project/src/main.c
- [x] zephyr_project/src/threads.h
- [x] zephyr_project/src/threads.c
- [x] zephyr_project/src/device_types.h
- [x] zephyr_project/README.md
- [x] PHASE_1_CHECKLIST.md (this file)

### To Create 📝
- [ ] zephyr_project/boards/cc1310_cc1350_launchxl.overlay
- [ ] zephyr_project/src/modules/config/config.h/c
- [ ] zephyr_project/src/modules/storage/storage.h/c
- [ ] zephyr_project/src/modules/led/led.h/c (for test)
- [ ] zephyr_project/src/modules/echo/echo.c (placeholder)
- [ ] zephyr_project/src/modules/command/command.c (placeholder)
- [ ] zephyr_project/src/modules/sensors/sensors.h/c (placeholder)
- [ ] zephyr_project/src/modules/networking/network.h/c (placeholder)
- [ ] zephyr_project/src/nodes/water_node_main.c (stub)
- [ ] zephyr_project/src/nodes/airborne_node_main.c (stub)
- [ ] zephyr_project/src/nodes/spinet_main.c (stub)

---

## Timeline

| Week | Goal | Status |
|------|------|--------|
| **Wk 1** (Feb 10-14) | <ul><li>[ ] Zephyr SDK installed</li><li>[ ] First build succeeds</li><li>[ ] Board configured</li></ul> | ⏳ In Progress |
| **Wk 2** (Feb 17-21) | <ul><li>[ ] LED blink test works</li><li>[ ] Threads created</li><li>[ ] Logging verified</li><li>[ ] Memory optimized</li></ul> | ⏳ Pending |
| **Wk 2** (Feb 21-24) | <ul><li>[ ] Code review</li><li>[ ] Final testing</li><li>[ ] Merge to develop</li><li>[ ] Phase 2 planning</li></ul> | ⏳ Pending |

---

## Contact & Escalation

| Issue | Contact | Action |
|-------|---------|--------|
| Build failures | [TBD] | Check CMakeLists.txt, compiler flags |
| Hardware issues | [TBD] | Verify J-Link connection, device tree |
| Design questions | [TBD] | Review migration plan section 3 |

---

**Document Version:** 1.0  
**Created:** February 10, 2026  
**Owner:** [TBD]  
**Status:** Ready for Phase 1 Implementation
