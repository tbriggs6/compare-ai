# Embedded Architecture Review: Sensor Firmware

**Reviewer role:** Experienced embedded architect  
**Scope:** Major concerns and technical debt for the Contiki-NG water/airborne/spinet sensor firmware.

---

## 1. Critical / Bugs

### 1.1 Buffer overrun in config (security/reliability)

**File:** `modules/config/config.c`  
**Function:** `config_set_calibration()`

- Bounds check is `(cal_num >= 16)` but `config_t.local_calibration` has only **8** elements `[0..7]`.
- For `cal_num` in 8..15 the check fails and code writes to `config.local_calibration[cal_num]` → **out-of-bounds write**.

**Fix:** Use `(cal_num >= 8)` (or `>= 8` and keep a single bound check).

---

### 1.2 Wrong calibration response in command handler

**File:** `modules/command/command.c`  
**Location:** `command_handle_set()` for `CONFIG_CAL1` … `CONFIG_CAL8`

- Response uses `config_get_retry_interval()` for `ret->value.uivalue` and for `ret->valid` comparison.
- Calibration set commands should return the calibration value that was set, not retry interval.

**Fix:** Use `config_get_calibration(id)` for `ret->value.uivalue` and for the validity check.

---

### 1.3 SI7210 calibration message: offset set from gain

**File:** `waterNode/waterNode.c` (send_cal_proc)

- `message.si7210_offset = scal.config_range` and `message.si7210_gain = scal.config_range`.
- `si7210_calibration_t` only has `config_range` (no offset). Protocol has both `si7210_offset` and `si7210_gain`.
- Offset is sent with the same value as gain; if the server or calibration logic expects a real offset, behavior is wrong.

**Fix:** Either add an offset field to `si7210_calibration_t` and driver and use it here, or document that offset is not supported and keep the protocol/struct consistent.

---

### 1.4 Timer wait in TCS3472

**File:** `modules/sensors/tcs3472.c` (line 128)

- Uses `PROCESS_WAIT_EVENT_UNTIL(etimer_expiration_time(&timer))`.
- `etimer_expiration_time()` returns the *time* when the timer will expire, not whether it has expired. Used as a condition it is effectively “is expiration time non-zero?”, so the process may not wait for the actual delay.

**Fix:** Use `PROCESS_WAIT_EVENT_UNTIL(etimer_expired(&timer))` to match the rest of the codebase.

---

### 1.5 messenger_remove_handler logic

**File:** `modules/messenger/message-service.c`

- `messenger_remove_handler()` returns immediately when `list_length(handlers_list) >= MAX_HANDLERS`.
- That prevents removal when the list is full, which is when removal is most useful. The check is inappropriate for a remove operation.

**Fix:** Remove this condition, or use something like `if (list_length(handlers_list) == 0) return;` if you want to guard against an empty list.

---

### 1.6 Command handler: wrong response length for SET

**File:** `modules/command/command.c`

- `command_handler()` sets `*maxoutputlen = sizeof(command_ret_t)` before calling the handlers, but `command_handle_set()` overwrites it with `*num_bytes = ret->length` (e.g. 4 or `sizeof(uip_ipaddr_t)`).
- The caller (message-service) then sends only that many bytes: `tcp_socket_send(s, ..., outputlen)`. So for SET commands the **response is truncated** — only 4 bytes (or 16 for ROUTER) are sent instead of the full `command_ret_t`.
- Actual bytes written to `outputdata` are always a full `command_ret_t`; the return value should reflect that.

**Fix:** In `command_handle_set()`, set `*num_bytes = sizeof(command_ret_t)` (or pass back the actual response size). Do not use `ret->length` as the byte count for the whole response.

---

### 1.7 Command handler: no input length check

**File:** `modules/command/command.c` — `command_handler()`

- `inputdata` is cast to `(const command_set_t *)` and fields are read without checking `inputlength >= sizeof(command_set_t)`.
- If a short packet is received, this can read past the buffer (out-of-bounds read).

**Fix:** At the start of `command_handler()`, add:  
  `if (inputlength < (int)sizeof(command_set_t)) { *maxoutputlen = 0; return 0; }`

---

### 1.8 Message receive: use of header before length check

**File:** `modules/messenger/message-service.c` — `message_recv_bytes()`

- `uint32_t *header = (uint32_t *) inputptr` and `*header` are used in the handler loop without first ensuring `inputdatalen >= 4`.
- For very short or empty payloads this can read past the received buffer.

**Fix:** Before the loop, add:  
  `if (inputdatalen < 4) return 0;` (or similar), and only then use `*header`.

---

### 1.9 SI7210 calibration always “success”

**File:** `modules/sensors/si7210.c` — `si7210_read_cal()`

- Function always does `cal->config_range = config_get_calibration(0); return true;` and never returns failure.
- Callers (e.g. waterNode `send_cal_proc`) check `if (si7210_read_cal(...) == 0)` and log an error, but that path is never taken. If NVS or config were unavailable, failure cannot be reported.

**Fix:** Return 0 on failure (e.g. if config or device read fails) when that logic is added; keep current behavior if no failure mode exists yet.

---

## 2. Design rule violations (PROJECT_CONTEXT.md)

### 2.1 “No static mutable state”

Documented design rule is violated in several places:

- **waterNode.c:** `static int sequence`, `static int failure_counter`, `static volatile int red`, `static volatile int green`, and large `static` buffers in process threads (e.g. `send_data_proc`, `send_cal_proc`).
- **config.c:** Global `config_t config`, `static unsigned int config_dev_type`, `static unsigned int calibration_changed`.
- **sensors.c:** Global `struct pt_sem mutexi2c`.
- **Sensor drivers:** e.g. `ms5637.c` and `si7210.c` use `static` locals inside PT threads and helpers (address, handle, timers, etc.), which is normal for Contiki protothreads but still mutable static state.

Either relax the rule in the document (and scope it, e.g. “no *unnecessary* static mutable state”) or refactor toward process-local/context-explicit state and document exceptions.

---

### 2.2 “No blocking in async paths”

- **analog.c:** `adcread()` uses a busy-wait: `while (AUXADCGetFifoStatus() & AUXADC_FIFO_EMPTY_M) clock_delay_usec(100);`. This blocks the process and can violate the “no blocking in async paths” rule if ADC is used from event-driven paths.
- **waterNode.c:** Comment around 382–383 explicitly mentions “race conditions abound” and uses a fixed delay (`etimer_set(&et, 3); while(! etimer_expired(&et)) PROCESS_WAIT_EVENT();`) to reduce races instead of proper synchronization.

Recommendation: Replace ADC busy-wait with a non-blocking or timer-driven pattern where possible, and introduce clear completion/events so the send path does not rely on ad-hoc delays.

---

## 3. Technical debt and structure

### 3.1 Naming and duplication

- **“calbration” typo:** Used in API and call sites: `config_clear_calbration_changed`, `config_set_calibration_change`, `config_did_calibration_change`. Correct spelling is “calibration”. Fix in one place (e.g. config) and update all call sites.
- **config.h:** `void config_set_calibration(...)` is declared twice (lines 105 and 107).
- **daylight.c:** File content and comments refer to “vaux.c” (same as `vaux.c`). Either rename the file to match content (daylight LED on IOID_3) or fix the header comment so it describes the daylight driver.

---

### 3.2 Include paths and build coupling

- Many `#include "../modules/..."` or `"../../modules/..."` paths. These tie the tree layout to the build and make moving or reusing modules harder.
- **message.h:** `#include <../config/config.h>` is fragile (relative to include search path).
- **config.c:** Uses `#include "../../modules/config/config.h"` (path relative to file). Works but is brittle.

Recommendation: Use a single top-level or project include directory (e.g. `-I$(PROJECT_ROOT)` or `-Imodules/config`) and include by module name (e.g. `#include "config/config.h"`) so paths do not depend on caller depth.

---

### 3.3 I2C usage inconsistency

- **ms5637.c:** `ms5637_readcalibration_data()` uses `i2c_arch_acquire` / `i2c_arch_release` directly and does **not** use the shared `SENSOR_AQ` / `SENSOR_REL` (mutexi2c) used elsewhere. So calibration read can run concurrent with other sensor PT threads that hold the same mutex, or vice versa, depending on scheduling.
- Other sensor code (e.g. ms5637 PT thread, si7210, tcs3472) uses `SENSOR_AQ` / `SENSOR_REL`. Calibration read should use the same locking for consistency and to avoid contention/corruption.

---

### 3.4 Error handling and robustness

- **send_cal_proc:** After `ms5637_readcalibration_data()` or `si7210_read_cal()` fail, the process logs and continues, still building and sending a message with zeroed or stale calibration. Consider: abort and report failure, or set a “calibration invalid” flag in the message.
- **config_init:** Defaults use magic numbers (e.g. sensor interval 10, max failures 100, retry 15). Consider named constants and a single “defaults” table for maintainability and tuning.
- **waterNode send_data_proc:** Sensor timeout (e.g. 1 s) only extends the timer and logs; it does not clear or mark failed sensors, so the packet may contain previous or zero values. Clarify semantics (e.g. “last known” vs “invalid”) and document or improve behavior.

---

### 3.5 Documentation and context drift

- **PROJECT_CONTEXT.md:** States “Language: C++” but the codebase is **C** (`.c` only, no C++ features). Update to C.
- **README.md:** Refers to “CC1310”; project and Makefile target **CC1352**. Update README and any other references to the actual SoC/board.
- **si7210.h:** Header guard and comment say “si7020” (copy-paste). Fix comment and guard to SI7210.

---

## 4. Test and quality

- **PROJECT_CONTEXT.md** mentions “Test coverage target: 80%”. The repo has only limited test assets (e.g. `tests/ip6addr`, `tests/server`). No visible unit or integration tests for config, command, messenger, or sensor logic.
- **tests/ip6addr:** Includes `../../utils/utils.h`; no `utils` directory is present in the tree — test may not build as-is.
- No CI or automated build/test evidence in the reviewed files.

Recommendation: Add at least build verification and a small set of tests for config, message formatting, and command handler (e.g. native build or host-side stubs) and document how to run them; then grow toward the 80% target.

---

## 5. Summary table

| Area              | Severity   | Item                                              |
|-------------------|------------|---------------------------------------------------|
| Correctness       | Critical   | config_set_calibration bounds (8 vs 16)           |
| Correctness       | High       | Command CAL response uses retry_interval          |
| Correctness       | High       | Command SET response length truncated (1.6)      |
| Correctness       | High       | SI7210 offset sent as gain                        |
| Correctness       | High       | tcs3472 etimer_expiration_time vs etimer_expired  |
| Correctness       | Medium     | messenger_remove_handler condition                |
| Correctness       | Medium     | command_handler no input length check (1.7)       |
| Correctness       | Medium     | message_recv_bytes uses *header before len check (1.8) |
| Correctness       | Low        | si7210_read_cal never returns failure (1.9)       |
| Design rules      | Medium     | Static mutable state widespread                   |
| Design rules      | Medium     | Blocking in analog + race comments in waterNode   |
| Debt              | Low        | Typo “calbration”, duplicate decl, file headers   |
| Debt              | Medium     | Relative includes, I2C locking inconsistency      |
| Debt              | Low        | Doc drift (C++ vs C, CC1310 vs CC1352, si7020)    |
| Test/quality      | Medium     | No tests for core logic; 80% coverage not met     |

---

## 6. Recommended order of work

1. **Immediate:** Fix buffer overrun in `config_set_calibration` (cal_num >= 8) and fix command CAL response to use `config_get_calibration(id)`.
2. **Short term:** Fix tcs3472 timer wait, SI7210 offset/gain handling, and messenger_remove_handler; correct “calbration” and duplicate declaration; align PROJECT_CONTEXT and README with reality (C, CC1352).
3. **Medium term:** Introduce consistent I2C locking (including ms5637 calibration read), replace ADC busy-wait with non-blocking or event-driven flow, and reduce reliance on ad-hoc delays in the send path.
4. **Ongoing:** Align design with “no static mutable state” / “no blocking” (or update the design rules), add tests and CI, and consolidate include paths.

This should be treated as a living document: update it as issues are fixed or new constraints appear.
