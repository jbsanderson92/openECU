# openECU — 2003–2006 Saab 9-3 (9440) Trionic 8 ECM Protocol & Specification

[![Donate via PayPal](https://img.shields.io/badge/Donate-PayPal-00457C?style=for-the-badge&logo=paypal&logoColor=white)](https://www.paypal.com/donate/?business=KK8LANY5RT7ZC&no_recurring=0&item_name=to+support+more+3AM+projects&currency_code=USD)

Open-source, clean-room technical specification for the **Trionic 8 (T8) Engine Control Module (ECM)** on the **2003–2006 Saab 9-3 (9440)** (`SW Rev. 55569581`, dual Motorola `MC68332`), documented from bench diagnostics and live dual-bus captures. Defines T8's electrical interface, P-Bus CAN descriptor tables, powertrain telemetry, Starter Relay `R8` control, and GMLAN `0xAE` (`DeviceControl`) diagnostic command set.

> [!CAUTION]
> **Safety & Hardware Note:** Unplugging or unpowering Trionic 8 removes one of the two **120 Ω** P-Bus termination resistors, halts powertrain telemetry (`0x110`, `0x120`, `0x300`), and disables cranking because T8 directly switches the ground path for **Starter Relay `R8`**. Injecting P-Bus frames or GMLAN `0xAE` overrides on a live vehicle can engage the starter motor or alter throttle/fuel/spark control. Verify Park/Neutral and disconnect starter power before active testing.

---

## Table of Contents

- [1. System Architecture & Hardware Interface](#1-system-architecture--hardware-interface)
  - [1.1 Node Identity & Bus Summary](#11-node-identity--bus-summary)
  - [1.2 P-Bus Topology Diagram (4D Sedan)](#12-p-bus-topology-diagram-4d-sedan)
  - [1.3 Cross-Network Gateway Dependencies](#13-cross-network-gateway-dependencies)
  - [1.4 Engine & Chassis Harness Pin Summary](#14-engine--chassis-harness-pin-summary)
- [2. MCU Architecture & Memory Map (`55569581`)](#2-mcu-architecture--memory-map-55569581)
  - [2.1 Dual-MC68332 Processing & Memory Layout](#21-dual-mc68332-processing--memory-layout)
  - [2.2 P-Bus CAN Descriptor Tables](#22-p-bus-can-descriptor-tables)
- [3. CAN Protocol Specification (TX & RX Matrices)](#3-can-protocol-specification-tx--rx-matrices)
  - [3.1 Transmit Matrix — Trionic 8 → P-Bus (`0x15284`, 12 Handles)](#31-transmit-matrix--trionic-8--p-bus-0x15284-12-handles)
  - [3.2 Receive Matrix — P-Bus → Trionic 8 (`0x15354`, 18 Handles)](#32-receive-matrix--p-bus--trionic-8-0x15354-18-handles)
- [4. Bit-Level Frame & Signal Definitions](#4-bit-level-frame--signal-definitions)
  - [4.1 `0x140` — CIM Ignition & Rolling-Counter Telemetry (`CIM → T8`, `DLC = 8`)](#41-0x140--cim-ignition--rolling-counter-telemetry-cim--t8-dlc--8)
  - [4.2 `0x110` & `0x120` — Fast RPM, Torque & Throttle (`T8 → P-Bus`, `10 ms`)](#42-0x110--0x120--fast-rpm-torque--throttle-t8--p-bus-10-ms)
  - [4.3 `0x300`, `0x301` & `0x510` — Powertrain, Coolant & Fuel Telemetry (`T8 → P-Bus`)](#43-0x300-0x301--0x510--powertrain-coolant--fuel-telemetry-t8--p-bus)
- [5. Physical I/O, Behavioral Matrix & GMLAN Diagnostics](#5-physical-io-behavioral-matrix--gmlan-diagnostics)
  - [5.1 Starter Relay (`R8`) & Engine Actuators](#51-starter-relay-r8--engine-actuators)
  - [5.2 GMLAN Diagnostics & `DeviceControl` (`0x7E0` → `0x7E8` / `0x5E8`)](#52-gmlan-diagnostics--devicecontrol-0x7e0--0x7e8--0x5e8)
  - [5.3 Behavioral & Power State Matrix](#53-behavioral--power-state-matrix)
- [6. Platform-Agnostic C99 Reference Implementation](#6-platform-agnostic-c99-reference-implementation)
- [7. Saab 9-3 (9440) Open-Source Ecosystem](#7-saab-9-3-9440-open-source-ecosystem)
- [8. Support, Legal Notice & Disclaimer](#8-support-legal-notice--disclaimer)

---

## 1. System Architecture & Hardware Interface

### 1.1 Node Identity & Bus Summary

The **Trionic 8 (T8)** ECM controls sequential fuel injection, ionization-based spark and knock/misfire sensing, turbocharger boost regulation, electronic throttle actuation, cooling fan staging, fuel pump priming, and Starter Relay `R8` engagement on Saab B207E/L/R engines.

| Parameter | Value |
| :--- | :--- |
| **Component Reference** | `589A` (TRIONIC) |
| **MCU Architecture** | Dual **Motorola `MC68332`** (Main CPU + MCP Throttle Supervision Co-Processor) |
| **Software Revision** | **`55569581`** (B207R) |
| **Physical Bus** | **P-Bus only** (`500 kbps` High-Speed CAN, ISO 11898, 11-bit standard IDs) |
| **Bus Termination** | Houses **120 Ω** end-of-line termination resistor (paired with CIM `703` at opposite end) |
| **OBD-II / GMLAN Diag** | Physical RX **`0x7E0`** / Functional RX **`0x7DF`** & **`0x101`** → USDT **`0x7E8`**, UUDT **`0x5E8`** |

### 1.2 P-Bus Topology Diagram (4D Sedan)

<img src="images/PBusDiagram.png" width="600" alt="Saab 9-3 P-Bus Topology Diagram" />

### 1.3 Cross-Network Gateway Dependencies

Trionic 8 has **no physical connection** to the `33.333 kbps` I-Bus or `22.5 MHz` O-Bus:
- **CIM (`703`):** Bridges `+15` ignition/crank state (`0x140`), cruise/Sentronic stalks (`0x2F0`), and A/C requests (`0x330`) onto P-Bus, and bridges T8 RPM/speed/coolant/MIL (`0x110`/`0x300`/`0x510` → I-Bus `0x108`/`0x170`/`0x535`) back to cabin modules.
- **ESP (`382/671`) & TCM (`502a`):** Share P-Bus directly with T8 for 4-wheel speeds (`0x280`), yaw/lateral dynamics (`0x290`, `0x380`, `0x381`), ESP torque intervention (`0x158`), TCM torque reduction (`0x128`), and gear/clutch state (`0x150`, `0x320`, `0x518`).

### 1.4 Engine & Chassis Harness Pin Summary

T8 uses two 64-pin sealed connectors (**Connector A** engine harness, **Connector B** vehicle/chassis harness; note `589A` P-Bus pins `5`/`6` route through UEC bulkhead pass-through pins `1`/`30`):

| Signal | Connector Pin | Function & Electrical Specification |
| :--- | :---: | :--- |
| **`P-Bus CAN-H`** | `589A` Pin `5` (`HS1 GN`) | High-speed differential CAN High (`500 kbps`, `2.5V–3.5V`, internal `120 Ω` to Pin `6`) |
| **`P-Bus CAN-L`** | `589A` Pin `6` (`HS2 WH`) | High-speed differential CAN Low (`500 kbps`, `1.5V–2.5V`) |
| **`+30` / Main Relay** | Chassis `B1` / `B2` | Constant battery feed & Main Relay switched `+12V` supply |
| **`GND`** | Chassis `B3` / `B4` | Power & logic ground |
| **`+15` Ignition** | Chassis `B16` | Switched `+12V` wake-up input from Ignition Relay (`R11`) |
| **`Starter Relay (R8)`** | Chassis `B50` | Active-low (ground-switched) coil driver for Starter Relay `R8` in UEC |

*(Always cross-check exact cavity numbers against your model-year vehicle wiring schematic before probing.)*

---

## 2. MCU Architecture & Memory Map (`55569581`)

### 2.1 Dual-MC68332 Processing & Memory Layout

| Processor | Responsibility | Storage |
| :--- | :--- | :--- |
| **Main CPU (`MC68332`)** | Fuel/spark/boost control, P-Bus CAN stack, GMLAN diagnostics | `1 MB` External Flash (`Am29BL802CB`) + NVRAM |
| **MCP (`MC68332`)** | Electronic throttle H-bridge supervision, dual pedal-track cross-check, watchdog | `256 KB` Internal Flash |

- **Unpacked RX RAM Buffer:** Inbound P-Bus signals unpack into a contiguous RAM block rooted at **`0x00102300`–`0x00102334`** (and `0x001062E0` for `0x740`).

### 2.2 P-Bus CAN Descriptor Tables

| Table | Flash Offset | Entry Size | Layout |
| :--- | :---: | :---: | :--- |
| **P-Bus TX Table** | `0x15284` | `16 bytes` | `u16 can_id`, mailbox/flags, `u8 dlc`, signal count, `u16 period_ms`, RAM/signal offset |
| **P-Bus RX Table** | `0x15354` | `22 bytes` | `u16 can_id`, mailbox/flags, `u8 dlc`, signal count, `u32 unpack_fn`, `u32 target_ram_ptr` |

---

## 3. CAN Protocol Specification (TX & RX Matrices)

All frames operate on **P-Bus at `500 kbps`** (Big-Endian multi-byte ordering).

### 3.1 Transmit Matrix — Trionic 8 → P-Bus (`0x15284`, 12 Handles)

| CAN ID | DLC | Period / Trigger | Function | Example Payload (Hex) |
| :--- | :---: | :--- | :--- | :--- |
| **`0x110`** | 7–8 | `10 ms` | **Engine RPM, Torque & Accelerator Pedal** (`b1:b2` BE RPM, `b0[7]` valid) | `80 03 52 00 00 00 00 00` |
| **`0x120`** | 7–8 | `10 ms` | **Aircharge, Throttle & Torque Request** (`12-bit` `(b1<<4)\|(b2>>4)`, `b0[7]` valid) | `80 14 00 00 00 00 00 00` |
| `0x242` | 8 | Event | Powertrain-to-BCM diagnostic gateway request | `02 1A 90 00 00 00 00 00` |
| **`0x300`** | 8 | `100 ms` | **Powertrain & Fuel Telemetry** (`b1=0x40` active, `b6` raw fuel level) | `00 40 00 00 00 00 65 20` |
| **`0x301`** | 8 | `100 ms` | **Secondary Powertrain / Boost / Warning Flags** (`b0[3]` SID alert) | `00 00 00 00 00 00 00 00` |
| **`0x348`** | 3 | `300 ms` | **Alternator / Emission / Thermal Status** | `00 00 00` |
| **`0x410`** | 7 | `100 ms` | **Engine Configuration, Torque Bounds & Cruise Feedback** | `00 00 00 00 00 00 00` |
| `0x490` | 8 | Event | Powertrain calibration / gateway status (`0x032A24`) | `00 00 00 00 00 00 00 00` |
| **`0x510`** | 3 | `1000 ms` | **Slow Engine Telemetry** (coolant, oil/ambient status to CIM/TCM/ICM2) | `00 82 00` |
| **`0x5E8`** | 8 | Event | **GMLAN UUDT Diagnostic Stream** (DTCs & live DPIDs) | `81 00 00 00 7E 00 00 00` |
| `0x741` | 8 | Event | Extended infotainment/telemetry transport frame | `00 00 00 00 00 00 00 00` |
| **`0x7E8`** | 8 | Event | **ISO-TP / GMLAN / OBD-II Physical Diagnostic Response** (to `0x7E0`) | `01 7E 00 00 00 00 00 00` |

### 3.2 Receive Matrix — P-Bus → Trionic 8 (`0x15354`, 18 Handles)

| CAN ID | DLC | Source | Handler VA | RAM Target | Decoded Role | Example Payload (Hex) |
| :--- | :---: | :--- | :---: | :---: | :--- | :--- |
| `0x101` | 8 | Tester | `0x0328C0` | — | Functional GMLAN diagnostic broadcast (`b0 = 0xFE` target address) | `FE 01 3E 00 00 00 00 00` |
| `0x102` | 8 | CIM | `0x032918` | — | High-priority powertrain / gateway sync | `00 00 00 00 00 00 00 00` |
| **`0x128`** | 2–8 | TCM | `0x034E44` | `0x10232C` | Shift torque reduction & clutch intervention request | `00 00 00 00 00 00 00 00` |
| **`0x140`** | 8 | CIM | `0x034E58` | `0x102300` | **Ignition state, crank request, mod-4 counter & checksum** | `C0 03 20 FC E0 00 00 00` |
| **`0x150`** | 7–8 | TCM | `0x034E94` | `0x102304` | High-rate TCM active gear, converter lockup & line load | `00 00 00 00 00 00 00 00` |
| **`0x158`** | 8 | ESP / TCS | `0x034EC8` | `0x102308` | **Fast ESP/TCS torque reduction / traction intervention** | `00 00 00 00 00 00 00 00` |
| **`0x280`** | 8 | ESP / ABS | `0x034F04` | `0x102310` | **4-Corner Wheel Speeds** (`4 × 15-bit` BE, `50 ms`) | `80 00 80 00 80 00 80 00` |
| **`0x290`** | 8 | ESP / YRS | `0x034F40` | `0x102314` | **Yaw Rate, Lateral Accel & Chassis Sensors** (`4 × 14-bit` BE) | `80 00 80 00 80 00 80 00` |
| **`0x2F0`** | 4–8 | CIM | `0x034F7C` | `0x102318` | **Cruise Stalk, Brake/Clutch & Status Heartbeat** (`b2` `0xE0`/`0xE1`) | `2C 50 E0 40` |
| **`0x320`** | 8 | TCM | `0x034FA0` | `0x10231C` | **PRNDM Gear Display, Park/Neutral Interlock & Sentronic** | `00 00 00 00 00 00 00 00` |
| `0x330` | 1–2 | CIM | `0x034FDC` | `0x102330` | Bridged A/C compressor & cooling fan load request | `00` |
| **`0x380`** | 8 | ESP / ABS | `0x034FE8` | `0x102320` | Primary ABS/ESP stability state & brake pressure | `00 00 00 00 00 00 00 00` |
| `0x381` | 7–8 | ESP / ABS | `0x035024` | `0x10230C` | Secondary ABS/ESP chassis status | `00 00 00 00 00 00 00 00` |
| `0x388` | 6–8 | CIM | `0x035058` | `0x102324` | Shifter gate & steering column flags | `00 00 00 00 00 00 00 00` |
| `0x518` | 3–8 | TCM | `0x035088` | `0x102328` | Slow TCM telemetry & ATF temperature (`500 ms`) | `50 00 00 00 00 00 00 00` |
| `0x740` | 6 | ICM2 | `0x033A1C` | `0x1062E0` | Infotainment / unit customization status (`3000 ms`) | `00 00 00 00 00 00` |
| `0x7DF` | 8 | Tester | `0x0339F4` | — | Functional OBD-II diagnostic broadcast | `02 01 0C 00 00 00 00 00` |
| **`0x7E0`** | 8 | Tester | `0x0339F4` | — | **Physical ISO-TP / GMLAN / OBD-II Diagnostic Request** | `01 3E 00 00 00 00 00 00` |

---

## 4. Bit-Level Frame & Signal Definitions

### 4.1 `0x140` — CIM Ignition & Rolling-Counter Telemetry (`CIM → T8`, `DLC = 8`)

Verified KOEO rolling sequence:
- `C0 03 20 FC E0 00 00 00` → `C1 03 20 FC DF 00 00 00` → `C2 03 20 FC DE 00 00 00` → `C3 03 20 FC DD 00 00 00`

| Byte | Bits | Field | Observed KOEO | Encoding & Validation Rule |
| :---: | :---: | :--- | :---: | :--- |
| **0** | `7:6` | `IgnitionState` | `0b11` (`0xC0`) | Ignition `+15` ON active |
| **0** | `5:2` | `IgnitionFlags` | `0b0000` | Steady state flags at KOEO |
| **0** | `1:0` | `RollingCounter` | `0` → `3` | Increments modulo 4 (`0xC0`–`0xC3`) every frame |
| **1** | `7:0` | `CrankMode` | `0x03` | `0x03` = Key-ON (KOEO); asserts crank bit on `+50` start request |
| **2** | `7:0` | `ColumnStatus` | `0x20` | Nominal ignition switch status |
| **3** | `7:0` | `SystemFlags` | `0xFC` | Nominal system interlock flags |
| **4** | `7:0` | `RollingChecksum` | `0xE0` → `0xDD` | `0xE0 - (Byte0 & 0x03)` for steady KOEO; invalid checksums are rejected by T8 |
| **5–7** | `7:0` | `Reserved` | `00 00 00` | Zero-filled at KOEO |

### 4.2 `0x110` & `0x120` — Fast RPM, Torque & Throttle (`T8 → P-Bus`, `10 ms`)
- **`0x110`:** `b0[7]` (`0x80`) = RPM valid; `b1:b2` = 16-bit Big-Endian engine RPM; `b3` = pedal/load (`> 0xCC` triggers ICM2 driving lockout); `b4:b6` = delivered torque.
- **`0x120`:** `b0[7]` (`0x80`) = valid; `(b1 << 4) | (b2 >> 4)` = 12-bit airmass/throttle value; `b3:b6` = torque/ignition intervention bounds.

### 4.3 `0x300`, `0x301` & `0x510` — Powertrain, Coolant & Fuel Telemetry (`T8 → P-Bus`)
- **`0x300` (`100 ms`):** `b1 = 0x40` at KOEO (`b1[7]` driving state); `b6` = raw fuel level (`0x64`–`0x65` → bridged by CIM to I-Bus `0x535`); `b7 = 0x20`.
- **`0x301` (`100 ms`):** `b0[3]` (`0x08`) = SID powertrain alert trigger; turbo/manifold pressure & MIL status.
- **`0x510` (`1000 ms`):** Slow thermal & engine configuration status (`b1` bridged to I-Bus `0x170` coolant temp `T_C + 40`).

---

## 5. Physical I/O, Behavioral Matrix & GMLAN Diagnostics

### 5.1 Starter Relay (`R8`) & Engine Actuators

| Actuator | Drive Type | Authority & Safety Interlocks |
| :--- | :--- | :--- |
| **Starter Relay (`R8`)** | Low-side ground (`Pin B50`) | Requires `+15` (`R11`), valid `0x140` crank request, Park/Neutral/Clutch OK, and `RPM == 0` |
| **Fuel Pump Relay** | Low-side discrete driver | Brief prime on `+15` KOEO; latched continuously only while crank/cam RPM pulses exist |
| **Radiator Cooling Fans** | Multi-stage relay / PWM | Driven from coolant temp + bridged ACC `0x400` (`0x330`) A/C fan request; supports post-off after-run |
| **Throttle Body (`ETB`)** | H-bridge + MCP watchdog | Cross-checked every cycle against dual accelerator pedal tracks by MCP |

### 5.2 GMLAN Diagnostics & `DeviceControl` (`0x7E0` → `0x7E8` / `0x5E8`)

| Operation | Send on `0x7E0` (8 Bytes) | Expected Reply on `0x7E8` / `0x5E8` | Notes |
| :--- | :--- | :--- | :--- |
| **TesterPresent** | `01 3E 00 00 00 00 00 00` | `01 7E 00 00 00 00 00 00` | Required every **< 2000 ms** during active `0xAE` overrides |
| **TesterPresent (Silent)** | `02 3E 80 00 00 00 00 00` | *(none)* | Suppresses positive response |
| **DeviceControl (`0xAE`)** | `07 AE [CPID] [B1] [B2] [B3] [B4] [B5]` | `02 EE [CPID] 00 00 00 00 00` | Overrides Starter `R8`, fans, fuel pump, etc. (interlocks enforced; `NRC 0x22` if unsafe) |
| **Release Override** | `02 AE [CPID] 00 00 00 00 00` | `02 EE [CPID] 00 00 00 00 00` | Returns actuator control to T8 |
| **ReadDID (`0x1A`)** | `02 1A [DID] 00 00 00 00 00` | `.. 5A [DID] [DATA...]` | Send Flow Control `30 00 00 ...` if reply starts with `10` |
| **ReadDTC (`0xA9`)** | `03 A9 81 12 00 00 00 00` | `0x5E8`: `81 00 00 00 7E ...` | Streams stored DTCs over UUDT `0x5E8` (`$A9 81 12` mask is specific to `ECM` & `CU`; other ECUs use `$A9 81 10`) |
| **ClearDTC (`0x04` / `0x14`)** | `01 04 00 00 00 00 00 00` | `01 44 00 00 00 00 00 00` | Clears powertrain fault memory |

### 5.3 Behavioral & Power State Matrix

| State | Entry Condition | P-Bus TX | Physical Outputs | Exit Condition |
| :--- | :--- | :--- | :--- | :--- |
| **Bus Sleep** | `+15` OFF, after-run complete | Silent | Main Relay open; `R8` & fuel pump OFF | `+15` ON or `0x7E0` wake |
| **KOEO** | `+15` ON, `RPM == 0` | `0x110`/`0x120` (`10 ms`), `0x300`/`0x301`/`0x410` (`100 ms`), `0x510` (`1 s`) | Main Relay latched; brief fuel prime | Valid crank request or `+15` OFF |
| **Cranking** | `0x140` crank + P/N + `RPM == 0` | Live cranking RPM on `0x110` | Grounds `Pin B50` (`R8`); fires coils & injectors | `RPM >= 450` or crank timeout |
| **Running** | `RPM >= 450` | Full closed-loop P-Bus telemetry | Releases `R8`; closed-loop boost/fuel/spark/fans | `+15` OFF or stall |
| **After-Run** | `+15` OFF while hot | Winds down TX | Holds Main Relay & cooling fans for thermal soak | Temp/timer satisfied → Sleep |

---

## 6. Platform-Agnostic C99 Reference Implementation

```c
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#define PBUS_ID_T8_RPM     0x110u
#define PBUS_ID_T8_TRQ     0x120u
#define PBUS_ID_TCM_CLUTCH 0x128u
#define PBUS_ID_CIM_CRANK  0x140u
#define PBUS_ID_TCM_STATUS 0x150u
#define PBUS_ID_ESP_TRQ    0x158u
#define PBUS_ID_ESP_WHEEL  0x280u
#define PBUS_ID_ESP_YAW    0x290u
#define PBUS_ID_CIM_STAT   0x2F0u
#define PBUS_ID_T8_TELEM   0x300u
#define PBUS_ID_TCM_GEAR   0x320u
#define PBUS_ID_DIAG_RX    0x7E0u
#define PBUS_ID_DIAG_TX    0x7E8u

typedef enum {
    T8_STATE_SLEEP = 0,
    T8_STATE_KOEO,
    T8_STATE_CRANKING,
    T8_STATE_RUNNING,
    T8_STATE_AFTERRUN
} t8_state_t;

typedef struct {
    uint16_t id;
    uint8_t  dlc;
    uint8_t  data[8];
} pbus_frame_t;

typedef struct {
    t8_state_t state;
    bool       ignition_on;
    bool       park_neutral_ok;
    bool       crank_requested;
    bool       starter_r8_pin50;
    uint16_t   engine_rpm;
    uint8_t    fuel_raw;
} t8_ecu_t;

/* Verify CIM 0x140 rolling counter (Byte 0 bits 1:0) and KOEO checksum (Byte 4) */
static inline bool t8_verify_cim_140_koeo(const pbus_frame_t *f) {
    if (f->dlc < 5u) return false;
    uint8_t ctr = f->data[0] & 0x03u;
    return f->data[4] == (uint8_t)(0xE0u - ctr);
}

/* Build valid KOEO CIM 0x140 keep-awake frame */
static inline void t8_build_cim_140_koeo(pbus_frame_t *out, uint8_t rolling_ctr) {
    uint8_t ctr  = rolling_ctr & 0x03u;
    out->id      = PBUS_ID_CIM_CRANK;
    out->dlc     = 8u;
    out->data[0] = (uint8_t)(0xC0u | ctr);
    out->data[1] = 0x03u;
    out->data[2] = 0x20u;
    out->data[3] = 0xFCu;
    out->data[4] = (uint8_t)(0xE0u - ctr);
    out->data[5] = 0x00u;
    out->data[6] = 0x00u;
    out->data[7] = 0x00u;
}

/* Build GMLAN TesterPresent (0x3E) and DeviceControl (0xAE) frames on 0x7E0 */
static inline void t8_build_tester_present(pbus_frame_t *out, bool suppress_reply) {
    out->id  = PBUS_ID_DIAG_RX;
    out->dlc = 8u;
    memset(out->data, 0, 8);
    out->data[0] = suppress_reply ? 0x02u : 0x01u;
    out->data[1] = 0x3Eu;
    out->data[2] = suppress_reply ? 0x80u : 0x00u;
}

static inline void t8_build_device_control(pbus_frame_t *out, uint8_t cpid,
                                           const uint8_t ctrl[5]) {
    out->id      = PBUS_ID_DIAG_RX;
    out->dlc     = 8u;
    out->data[0] = 0x07u;
    out->data[1] = 0xAEu;
    out->data[2] = cpid;
    memcpy(&out->data[3], ctrl, 5u);
}

/* Core behavioral step governing Starter Relay R8 (Pin B50) & runtime state */
static inline void t8_update_state(t8_ecu_t *ecu) {
    if (!ecu->ignition_on) {
        ecu->starter_r8_pin50 = false;
        ecu->state = (ecu->engine_rpm == 0u) ? T8_STATE_SLEEP : T8_STATE_AFTERRUN;
        return;
    }
    if (ecu->engine_rpm >= 450u) {
        ecu->starter_r8_pin50 = false;
        ecu->state = T8_STATE_RUNNING;
    } else if (ecu->crank_requested && ecu->park_neutral_ok &&
               ecu->engine_rpm == 0u) {
        ecu->starter_r8_pin50 = true;
        ecu->state = T8_STATE_CRANKING;
    } else {
        ecu->starter_r8_pin50 = false;
        ecu->state = T8_STATE_KOEO;
    }
}
```

---

## 7. Saab 9-3 (9440) Open-Source Ecosystem

This specification is part of the **openLAN93ng** clean-room vehicle network documentation suite:

| Repository | Target Module / Tool | Bus(es) | Focus |
| :--- | :--- | :---: | :--- |
| **[`openLAN93ng`](https://github.com/jbsanderson92/openLAN93ng)** | **Master Vehicle Network & DIY Guide** | P + I + O + HPD | Topology, complete CAN ID directory & clean-room analysis / memory-map guide |
| **[`openICM2`](https://github.com/jbsanderson92/openICM2)** | Infotainment Control Module 2 (`12782531 AA`) | P + I + O + HPD | Dual-bus gateway, `SID-HPD` UART protocol & Virtual O-Bus emulation |
| **[`openCIM`](https://github.com/jbsanderson92/openCIM)** | Column Integration Module (`12842079 AA`) | P + I | P↔I gateway, `SAS` (`0x130`), stalks (`0x290`/`0x2B0`/`0x2F0`) & ignition (`0x060`) |
| **[`openECU`](https://github.com/jbsanderson92/openECU)** | Trionic 8 ECM (`55569581`) | P-Bus | *(This repository)* Dual-`MC68332` architecture, powertrain telemetry & GMLAN diagnostics |
| **[`openTCM`](https://github.com/jbsanderson92/openTCM)** | Aisin `AW55-50SN` TCM (`55560822 AA`) | P-Bus | `SH7055` CAN tables, Sentronic `+/-` shifting & manual-swap emulation |
| **[`openBCM`](https://github.com/jbsanderson92/openBCM)** | Body Control Module (`12779988 AA`) | I-Bus | Exterior lights (`0x300`), blink master (`0x211`), chimes (`0x490`) & RTC (`0x520`) |
| **[`openMIU`](https://github.com/jbsanderson92/openMIU)** | Main Instrument Unit (`12763132 AA`) | I-Bus | Cluster gauges, odometer (`0x450`), telltales & `openmiu.h` reference |
| **[`openUEC`](https://github.com/jbsanderson92/openEUC)** | Underhood Electrical Center (`12783250 BE`) | I-Bus | Front lights (`0x370`), 4-stage `78K0` output pipeline & underhood relays |
| **[`openREC`](https://github.com/jbsanderson92/openREC)** | Rear Electrical Center (`12772126 AE`) | I-Bus | Rear lamps/brake (`0x380`), `PROFET` PWM banks & `0xAE` CPID bitmaps |
| **[`openACC`](https://github.com/jbsanderson92/openACC)** | Automatic Climate Control (`12758248 CA`) | I-Bus | Climate requests (`0x400`) & 63-entry `0xAE` CPID table |
| **[`openDDM`](https://github.com/jbsanderson92/openDDM)** | Driver Door Module (`12772005 BA`) | I-Bus | Master door switches (`0x320`), LHD/RHD adaptation & `CPID 0x01` window control |
| **[`openPDM`](https://github.com/jbsanderson92/openPDM)** | Passenger Door Module (`12772004 BA`) | I-Bus | Passenger door (`0x330`), curb-tilt mirror & `CPID 0x01` window control |
| **[`Saab93miuPCemu`](https://github.com/jbsanderson92/Saab93miuPCemu)** | Standalone MIU Sim-Rig Controller | I-Bus | `ESP32-S3` + `TH8056` `SWCAN` bench wiring, Arduino `TWAI` & SimHub/Python |

---

## 8. Support, Legal Notice & Disclaimer

If you find this specification useful and want to fuel more 3AM clean-room builds, consider donating via PayPal:

[![Donate via PayPal](https://img.shields.io/badge/Donate-PayPal-00457C?style=for-the-badge&logo=paypal&logoColor=white)](https://www.paypal.com/donate/?business=KK8LANY5RT7ZC&no_recurring=0&item_name=to+support+more+3AM+projects&currency_code=USD)

### Legal Notice & Trademark Disclaimer
- **Independent Clean-Room Interoperability Specification:** Created solely for vehicle diagnostics, repair, education, bench testing, and aftermarket hardware interoperability (consistent with lawful interoperability analysis principles such as 17 U.S.C. § 1201(f) and right-to-repair).
- **No OEM Assets Distributed:** No OEM firmware images, calibration archives, copyrighted code, or proprietary diagnostic software tools are hosted, distributed, or linked in this repository.
- **Security Exclusion:** Anti-theft, vehicle security, key-authentication, and access-control protocols are intentionally excluded from this documentation.
- **Trademarks:** `Saab`, `General Motors`, `GMLAN`, `Tech 2`, `Trionic`, `Aisin`, `Valeo`, `Delphi`, `Freescale`/`NXP`, `Renesas`, `NEC`, `Motorola`, `ESP32`, and all referenced part numbers are trademarks or property of their respective owners and are used nominatively solely for compatibility identification. This project is independent and not affiliated with or endorsed by any manufacturer.
- **Warranty & Safety Disclaimer:** Provided strictly **"AS IS"** without warranty of any kind, express or implied. Users are solely responsible for verifying vehicle wiring, bus termination, fusing, safety interlocks, emissions compliance, lighting/odometer regulations, and off-road or bench validation before operation. Trionic 8 directly governs electronic throttle, fuel, ignition, and starter actuation.
