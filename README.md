# openECU — 2003–2011 Saab 9-3 (9440) Trionic 8 ECM Protocol & Specification

<p>
  <a href="https://www.paypal.com/donate/?business=KK8LANY5RT7ZC&no_recurring=0&item_name=to+support+more+3AM+projects&currency_code=USD"><img src="https://img.shields.io/badge/Donate-PayPal-00457C?style=for-the-badge&logo=paypal&logoColor=white" alt="Donate via PayPal" /></a>
  <a href="#table-of-contents"><img src="https://img.shields.io/badge/Docs-Table_of_Contents-1f6feb?style=for-the-badge" alt="Table of Contents" /></a>
  <a href="include/open_ecu.h"><img src="https://img.shields.io/badge/C99_Header-open__ecu.h-238636?style=for-the-badge" alt="C99 Reference Header" /></a>
  <a href="images/ng93_bus_architecture.jpg"><img src="https://img.shields.io/badge/Bus_Diagram-Click_to_Zoom-8957e5?style=for-the-badge" alt="Zoomable Bus Architecture Diagram" /></a>
  <a href="https://github.com/jbsanderson92/openLAN93ng"><img src="https://img.shields.io/badge/Suite-27_Open_Specs-30363d?style=for-the-badge" alt="openLAN93ng 27-Repo Suite" /></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/License-MIT-d29922?style=for-the-badge" alt="MIT License" /></a>
</p>

> ### A Quick Note From My Workbench
>
> Hey everyone — if you've ever chased a weird electrical gremlin on a 2003–2011 Saab 9-3, stared at a dead module wishing these networks weren't locked inside a black box, or wanted to build your own hardware for this platform, you already know why I started mapping all of this out. Every bitfield, memory table, pinout, and C99 header across these 27 `open*` repositories came out of hundreds of late nights and 3 AM sessions in the garage and at the bench—probing harnesses, logging CAN frames one switch press at a time, and buying spare modules from salvage yards so the Saab community never loses these cars to undocumented electronics.
>
> Everything here is 100% free and open-source—no paywalls, no gatekeeping, just the real numbers. If these specs saved your weekend, helped you rescue a car, or gave your own build a head start, please consider tossing a few bucks into the tip jar below. It goes straight toward coffee, spare bench modules, test leads, and keeping more 3 AM Saab projects coming. Seriously—thank you for reading, tinkering, and helping keep these cars on the road.
>
> [![Donate via PayPal](https://img.shields.io/badge/Donate-PayPal-00457C?style=for-the-badge&logo=paypal&logoColor=white)](https://www.paypal.com/donate/?business=KK8LANY5RT7ZC&no_recurring=0&item_name=to+support+more+3AM+projects&currency_code=USD)

---

Open-source, clean-room technical specification for the **Saab Trionic 8 (`T8`) Engine Control Module (`ECM`, P-Bus `0x7E0` / `0x7E8`)** on the **2003–2011 Saab 9-3 (`9440`, `B207E`/`L`/`R`)** (`SW Rev. 55569581` & `55560558`, Dual Motorola `MC68332`). Defines the dual-`MC68332` (`1 MB` main flash + `256 KB` MCP co-processor) memory layout, `12` P-Bus TX & `18` RX handles, **`0x301` Byte 1 piecewise manifold boost/vacuum gauge scaling**, normal-mode **`$23` SRAM symbol polling** (`IgnProt.fi_Offset`, `KnkDet.KnockCyl`, `Missf.nrOfCountedMisfire`) & OBD Mode `$01` (`0x0E`/`0x0F`), post-flash **`$AE 16` reset**, `36` verified `$1A`/Mode `$01` PIDs, `22` `$AE` CPIDs, and `1` `$3B` config.

> [!CAUTION]
> **Powertrain & Cranking Safety Warning:** This specification is provided "as is" without warranty of any kind; use at your own risk. Trionic 8 directly controls electronic throttle (`ETB`), fuel injection, ignition coils, turbocharger boost control (`BCV`), cooling fans, and Starter Relay `R8` (`Pin B50`), and terminates one end of the `500 kbps` P-Bus (`120 Ω`). Never issue `$AE` actuator overrides with the vehicle in gear or near rotating engine components.

---

## Vehicle Network Architecture Diagram (Click to Blow Up / Zoom)

<p align="center">
  <a href="images/ng93_bus_architecture.jpg">
    <img src="images/ng93_bus_architecture.jpg" alt="Saab 9-3 (9440) Complete P-Bus, I-Bus, and O-Bus Vehicle Network Architecture Diagram" width="100%" />
  </a>
  <br />
  <sub><b>Saab 9-3 (9440) Master Vehicle Bus Architecture (<code>P-BUS</code> · <code>I-BUS</code> · <code>O-BUS</code>)</b> — <a href="images/ng93_bus_architecture.jpg"><b>Click the diagram (or click here) to open the full-resolution zoomable view</b></a></sub>
</p>

---

## Table of Contents

- [Vehicle Network Architecture Diagram (Click to Blow Up / Zoom)](#vehicle-network-architecture-diagram-click-to-blow-up--zoom)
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
- [7. Passive `0x301` Boost Map, `$23` T8 SRAM Polling & Verified GMLAN Catalog (`0x7E0` → `0x7E8`)](#7-passive-0x301-boost-map-23-t8-sram-polling--verified-gmlan-catalog-0x7e0--0x7e8)
  - [7.1 `0x301` Byte 1 Calibrated Boost / Vacuum Gauge Map (`BoostMeterCal`)](#71-0x301-byte-1-calibrated-boost--vacuum-gauge-map-boostmetercal)
  - [7.2 Normal-Mode `$23` (`ReadMemoryByAddress`) SRAM Polling & OBD Mode `$01` (`0x0E` / `0x0F`)](#72-normal-mode-23-readmemorybyaddress-sram-polling--obd-mode-01-0x0e--0x0f)
  - [7.3 SPS Programming Overview & Post-Flash `$AE 16` Reset (`55569581` / `55560558`)](#73-sps-programming-overview--post-flash-ae-16-reset-55569581--55560558)
  - [7.4 Verified `$1A` & OBD Mode `$01` Live-Data PIDs (`36` Entries)](#74-verified-1a--obd-mode-01-live-data-pids-36-entries)
  - [7.5 Verified `$AE` (`DeviceControl`) Powertrain Actuators (`22` Entries)](#75-verified-ae-devicecontrol-powertrain-actuators-22-entries)
  - [7.6 Verified `$3B` (`THALIS`) Configuration (`1` Entry)](#76-verified-3b-thalis-configuration-1-entry)
- [8. Saab 9-3 (9440) Open-Source Ecosystem](#8-saab-9-3-9440-open-source-ecosystem)
- [9. Support, Legal Notice & Disclaimer](#9-support-legal-notice--disclaimer)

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

<p align="right"><sub><a href="#table-of-contents">↑ Back to Table of Contents</a></sub></p>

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

<p align="right"><sub><a href="#table-of-contents">↑ Back to Table of Contents</a></sub></p>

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

<p align="right"><sub><a href="#table-of-contents">↑ Back to Table of Contents</a></sub></p>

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

<p align="right"><sub><a href="#table-of-contents">↑ Back to Table of Contents</a></sub></p>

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

<p align="right"><sub><a href="#table-of-contents">↑ Back to Table of Contents</a></sub></p>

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



<p align="right"><sub><a href="#table-of-contents">↑ Back to Table of Contents</a></sub></p>

---

## 7. Passive `0x301` Boost Map, `$23` T8 SRAM Polling & Verified GMLAN Catalog (`0x7E0` → `0x7E8`)

### 7.1 `0x301` Byte 1 Calibrated Boost / Vacuum Gauge Map (`BoostMeterCal`)
Trionic 8 continuously broadcasts driver boost-gauge deflection in **`0x301` Byte 1 (`0..255`)** on P-Bus (`50 ms`, zero diagnostic traffic required). Inverting `B207R` `BoostMeterCal` yields manifold gauge pressure in `PSI` (`1 bar = 14.5038 PSI`):
- **`0 .. 48` (Vacuum):** `-2.9 PSI` to `0.0 PSI` (`psi = -2.9 + b1 * (2.9 / 48.0)`)
- **`48 .. 199` (Normal Boost):** `0.0 PSI` to `+14.5 PSI` (`psi = (b1 - 48) * (14.5 / 151.0)`)
- **`199 .. 255` (High / Overboost):** `+14.5 PSI` to `+20.3 PSI` (`psi = 14.5 + (b1 - 199) * (5.8 / 56.0)`)

### 7.2 Normal-Mode `$23` (`ReadMemoryByAddress`) SRAM Polling & OBD Mode `$01` (`0x0E` / `0x0F`)
For real-time ignition timing, per-cylinder knock counts, and misfire diagnostics without bogging P-Bus (`5–8 Hz` paced single-slot polling while awake and no external tester is active on `0x7DF`/`0x7E0`):
- **GMLAN `$23` `ReadMemoryByAddress` (`0x7E0` → `0x7E8`):**
  - **6-Byte PDU:** `06 23 <A2> <A1> <A0> 00 <Len> 00` (`Len = 1..12 B`, reading `0x10xxxx` T8 SRAM symbol addresses resolved from the active binary's symbol table: `IgnProt.fi_Offset` signed `0.1 deg`, `KnkDet.KnockCyl[0..3]` `4 × u16 BE`, `Missf.nrOfCountedMisfire[0..3]` `4 × u16 BE`).
  - **Single-Frame / Multi-Frame Reply:** Echoes 24-bit address `[0x63, A2, A1, A0, Data...]` (for `Len > 3 B`, tester replies with FlowControl `30 00 00 ...` on `0x7E0` to receive Consecutive Frames `0x21..`).
- **Universal OBD-II Mode `$01` Fallbacks (`0x7E0` → `0x7E8`):**
  - **PID `0x0E` (Ignition Timing Advance Cyl #1):** `02 01 0E` → `03 41 0E <raw>` → `advance_deg = (raw * 0.5) - 64.0` (`ign_deg_x10 = raw * 5 - 640`).
  - **PID `0x0F` (Intake Air Temperature `IAT`):** `02 01 0F` → `03 41 0F <raw>` → `iat_c = raw - 40`.

### 7.3 SPS Programming Overview & Post-Flash `$AE 16` Reset (`55569581` / `55560558`)

| SPS Package | Part Number | Bus & CAN IDs (`TX` / `RX`) | Diag Addr | Protocol | Chunk (B) | `$27` Algo ID | Segments (Order: Role @ Base, Size) |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: | :--- |
| `ECM_55569581_SPS` | **`55569581`** | `P-BUS` (`0x7E0` / `0x7E8`) | `0x11` | `GMLAN_LOADER_APP` | `234` | **`0x0339`** | `M0` utility (`390 B`); `M2` driver (`16384 B`); `M1` app (`637160 B`) |
| `ECM_55560558_SPS` | **`55560558`** | `P-BUS` (`0x7E0` / `0x7E8`) | `0x11` | `GMLAN_LOADER_APP` | `234` | **`0x0339`** | `M0` utility (`390 B`); `M2` driver (`16384 B`); `M1` app (`636137 B`) |

- **SPS Utility Characteristics (`00_MOD1619_56315sps.bin`):** `22` Type-C steps (`diag_addr = 0x11`, `max_msg_bytes = 240` → **`234 B` chunks**), post-`$A5` `$27` unlock via opaque GM algorithm **`0x0339`**, and a mandatory post-programming **`$AE 16` (`02 AE 16`)** software reset step after writing `$3B $98`/`$99`. *(Note: OEM SPS `.gbf` payloads for T8 use an opaque manufacturer-wrapped container format; never flash unwrapped data blindly.)*

### 7.4 Verified `$1A` & OBD Mode `$01` Live-Data PIDs (`36` Entries)

| Service | DID / PID | Parameter Name | Byte.Bit | Width (b) | Sign | Scaling / Decode | Unit |
| :---: | :---: | :--- | :---: | :---: | :---: | :--- | :---: |
| `0x1A` | **`0x90`** | Vehicle Identification Number (VIN) | `0.0` | `136` | `U` | ASCII / Hex string | — |
| `0x1A` | **`0x97`** | System Name / Engine Type | `0.0` | `128` | `U` | ASCII / Hex string | — |
| `0x1A` | **`0xC1`** | Hardware Part Number | `0.0` | `32` | `U` | `part_num` | — |
| `0x1A` | **`0xCB`** | End Model Part Number | `0.0` | `32` | `U` | `part_num` | — |
| `0x1A` | **`0xC2`** | Software Module Part Number | `0.0` | `32` | `U` | `part_num` | — |
| `0x1A` | **`0xCC`** | Base Model Part Number | `0.0` | `32` | `U` | `part_num` | — |
| `0x1A` | **`0xDB`** | Calibration Alpha Code | `0.0` | `16` | `U` | ASCII / Hex string | — |
| `0x1A` | **`0x99`** | Programming Date | `0.0` | `32` | `U` | `bcd_date` | — |
| `0x1A` | **`0x98`** | Repair Shop / Tester Serial | `0.0` | `80` | `U` | ASCII / Hex string | — |
| `0x1A` | **`0x9A`** | Diagnostic Data / State | `0.0` | `16` | `U` | `hex` | — |
| `0x1A` | **`0xB0`** | ECU GMLAN Diagnostic Address | `0.0` | `8` | `U` | `hex` | — |
| `0x01` | **`0x0C`** | Engine Speed | `0.0` | `16` | `U` | `x` | RPM |
| `0x01` | **`0x0D`** | Vehicle Speed | `0.0` | `8` | `U` | `x` | km/h |
| `0x01` | **`0x42`** | Control Module Voltage | `0.0` | `16` | `U` | `x` | V |
| `0x01` | **`0x05`** | Engine Coolant Temperature | `0.0` | `8` | `U` | `x` | C |
| `0x01` | **`0x0F`** | Intake Air Temperature | `0.0` | `8` | `U` | `x` | C |
| `0x01` | **`0x0B`** | Intake Manifold Absolute Pressure | `0.0` | `8` | `U` | `x` | kPa |
| `0x01` | **`0x33`** | Barometric Pressure | `0.0` | `8` | `U` | `x` | kPa |
| `0x01` | **`0x10`** | Mass Air Flow Rate | `0.0` | `16` | `U` | `x` | g/s |
| `0x01` | **`0x11`** | Absolute Throttle Position | `0.0` | `8` | `U` | `x` | % |
| `0x01` | **`0x04`** | Calculated Engine Load | `0.0` | `8` | `U` | `x` | % |
| `0x01` | **`0x0E`** | Ignition Timing Advance Cyl 1 | `0.0` | `8` | `U` | `x` | deg |
| `0x01` | **`0x06`** | Short Term Fuel Trim Bank 1 | `0.0` | `8` | `U` | `x` | % |
| `0x01` | **`0x07`** | Long Term Fuel Trim Bank 1 | `0.0` | `8` | `U` | `x` | % |
| `0x01` | **`0x46`** | Ambient Air Temperature | `0.0` | `8` | `U` | `x` | C |
| `0x01` | **`0x1F`** | Run Time Since Engine Start | `0.0` | `16` | `U` | `x` | s |
| `0x01` | **`0x01`** | MIL Check Engine Commanded | `0.7` | `1` | `U` | `enum` | — |
| `0x01` | **`0x01`** | Emission Stored DTC Count | `0.0` | `7` | `U` | `x` | — |
| `0x01` | **`0x2F`** | Fuel Tank Level Input | `0.0` | `8` | `U` | `x` | % |
| `0x01` | **`0x21`** | Distance Traveled With MIL On | `0.0` | `16` | `U` | `x` | km |
| `0x01` | **`0x31`** | Distance Since DTCs Cleared | `0.0` | `16` | `U` | `x` | km |
| `0x01` | **`0x30`** | Warm-Ups Since DTCs Cleared | `0.0` | `8` | `U` | `x` | — |
| `0x1A` | **`0x04`** | ECM Market ($04) | `0.0` | `8` | `U` | `enum` | — |
| `0x1A` | **`0x92`** | ECU Supplier Code ($92) | `0.0` | `72` | `U` | ASCII / Hex string | — |
| `0x1A` | **`0xB2`** | ECU Manufacturing Data ($B2) | `0.0` | `40` | `U` | `hex` | — |
| `0x1A` | **`0xD1`** | ECU Software Version ($D1) | `0.0` | `16` | `U` | `hex` | — |

### 7.5 Verified `$AE` (`DeviceControl`) Powertrain Actuators (`22` Entries)

| CPID | Actuator / Control Function | `param_len` | Activate Bytes | Release Bytes | Session | `$27` Gate | `0x3E` Keep-Alive |
| :---: | :--- | :---: | :---: | :---: | :---: | :---: | :---: |
| **`0x01`** | ECM Charge Air Bypass Solenoid Valve | `1` | `0x01` | `0x00` | `0x10:0x02` | No | `2000 ms` |
| **`0x04`** | ECM EVAP Canister Close / Vent Valve | `1` | `0x01` | `0x00` | `0x10:0x02` | No | `2000 ms` |
| **`0x05`** | ECM EVAP Canister Purge Valve (50%) | `2` | `0x01F4` | `0x0000` | `0x10:0x02` | No | `2000 ms` |
| **`0x06`** | ECM Check Engine (MIL) Telltale Request | `1` | `0x01` | `0x00` | `0x10:0x02` | No | `2000 ms` |
| **`0x07`** | ECM Fuel Pump Relay Prime Override | `2` | `0x03E8` | `0x0000` | `0x10:0x02` | No | `2000 ms` |
| **`0x08`** | ECM Upstream O2 Sensor 1 Heater (50%) | `2` | `0x0032` | `0x0000` | `0x10:0x02` | No | `2000 ms` |
| **`0x09`** | ECM Downstream O2 Sensor 2 Heater (50%) | `2` | `0x0032` | `0x0000` | `0x10:0x02` | No | `2000 ms` |
| **`0x0A`** | ECM A/C Compressor Clutch Relay | `1` | `0x01` | `0x00` | `0x10:0x02` | No | `2000 ms` |
| **`0x0B`** | ECM Turbo Boost Control APC Valve (50%) | `2` | `0x01F4` | `0x0000` | `0x10:0x02` | No | `2000 ms` |
| **`0x0C`** | ECM Radiator Cooling Fan Stage 1 (Low) | `1` | `0x01` | `0x00` | `0x10:0x02` | No | `2000 ms` |
| **`0x0C`** | ECM Radiator Cooling Fan Stage 2 (High) | `1` | `0x02` | `0x00` | `0x10:0x02` | No | `2000 ms` |
| **`0x0E`** | ECM Electronic Throttle Blade Sweep | `1` | `0x01` | `0x00` | `0x10:0x02` | No | `2000 ms` |
| **`0x10`** | ECM Fuel Injector Cylinder 1 Pulse/Cut | `1` | `0x01` | `0x00` | `0x10:0x02` | No | `2000 ms` |
| **`0x10`** | ECM Fuel Injector Cylinder 2 Pulse/Cut | `1` | `0x02` | `0x00` | `0x10:0x02` | No | `2000 ms` |
| **`0x10`** | ECM Fuel Injector Cylinder 3 Pulse/Cut | `1` | `0x04` | `0x00` | `0x10:0x02` | No | `2000 ms` |
| **`0x10`** | ECM Fuel Injector Cylinder 4 Pulse/Cut | `1` | `0x08` | `0x00` | `0x10:0x02` | No | `2000 ms` |
| **`0x11`** | ECM Ignition Coil Cylinder 1 Spark Test | `1` | `0x01` | `0x00` | `0x10:0x02` | No | `2000 ms` |
| **`0x11`** | ECM Ignition Coil Cylinder 2 Spark Test | `1` | `0x02` | `0x00` | `0x10:0x02` | No | `2000 ms` |
| **`0x11`** | ECM Ignition Coil Cylinder 3 Spark Test | `1` | `0x04` | `0x00` | `0x10:0x02` | No | `2000 ms` |
| **`0x11`** | ECM Ignition Coil Cylinder 4 Spark Test | `1` | `0x08` | `0x00` | `0x10:0x02` | No | `2000 ms` |
| **`0x13`** | ECM Reset Fuel Trim Adaptations | `0` | — | — | `0x10:0x02` | No | `2000 ms` |
| **`0x14`** | ECM Reset Misfire & Knock Counters | `0` | — | — | `0x10:0x02` | No | `2000 ms` |

### 7.6 Verified `$3B` (`THALIS`) Configuration (`1` Entry)

| DID | Len (B) | Byte | Mask (`Shift`) | Configuration Parameter | Encoded Option Values | Session | `$27` Gate |
| :---: | :---: | :---: | :---: | :--- | :--- | :---: | :---: |
| **`0x04`** | `1` | `0` | `0xFF` (`>>0`) | ECM Market | `0x00` = EU / US, `0x01` = LA / CA, `0x02` = PA, `0x03` = ME, `0x04` = GB, `0x05` = AU | `0x10:0x02` | No |

<p align="right"><sub><a href="#table-of-contents">↑ Back to Table of Contents</a></sub></p>

---

## 8. Saab 9-3 (9440) Open-Source Ecosystem

This specification is part of the **openLAN93ng** clean-room vehicle network documentation suite (27 public repositories):

| Repository | Target Module / Specification | Bus(es) | Focus |
| :--- | :--- | :---: | :--- |
| **[`openLAN93ng`](https://github.com/jbsanderson92/openLAN93ng)** | Master Vehicle Network & Diagnostic Guide | P + I + O + HPD | Topology, Tech 2 / CANdi architecture, GMLAN timing, `$27` flow & full CAN signal matrix |
| **[`openICM2`](https://github.com/jbsanderson92/openICM2)** | Infotainment Control Module 2 (`12782531 AA`) | P + I + O + HPD | Dual-bus gateway, `0x310` customization, `0x535` fuel & Virtual O-Bus coexistence |
| **[`openSID`](https://github.com/jbsanderson92/openSID)** | Saab Information Display (`SID` / `SID-HPD`) | I-Bus + HPD | Pre-MOST `0x241` I-Bus SID & `115.2 kbps` differential UART `SID-HPD` display protocol |
| **[`openCIM`](https://github.com/jbsanderson92/openCIM)** | Column Integration Module (`12842079 AA`) | P + I | P/I gateway, `M16C` 3-bank CRC, `93LC66A` NVM architecture, SAS `0x130` & stalks |
| **[`openECU`](https://github.com/jbsanderson92/openECU)** | Trionic 8 Engine Control Module (`55569581`) | P-Bus | *(This repository)* Dual-`MC68332` T8 telemetry, `0x301` boost, `$23` SRAM / Mode `$01` polling & `$AE` CPIDs |
| **[`openTCM`](https://github.com/jbsanderson92/openTCM)** | Aisin `AW55-50SN` / `AF40` TCM (`55560822 AA`) | P-Bus | `SH7055` 512 KB map, `0x070000` shift/TCC calibration spec, `0x020B60` checksum & Module-03 flash |
| **[`openTCS`](https://github.com/jbsanderson92/openTCS)** | ABS / TCS / ESP Stability Module (`0x243`) | P-Bus | `0x280` wheel speeds, `0x380`/`0x091` brake/ESP telemetry & `0x210`/`0x310` ESP-OFF handshake |
| **[`openEHPS`](https://github.com/jbsanderson92/openEHPS)** | Electro-Hydraulic Power Steering (`0x244`) | P-Bus | Vehicle-speed & steering-angle pump current/RPM regulation & 15 `$1A` DIDs |
| **[`openAHL`](https://github.com/jbsanderson92/openAHL)** | Automatic Headlamp Leveling / AFL (`0x249`) | P-Bus | Bi-Xenon axle height & steering swivel telemetry, `CPID 0x01` (`0x0102` release) & `$3B` coding |
| **[`openRDCM`](https://github.com/jbsanderson92/openRDCM)** | Haldex XWD Rear Diff & `SCM` (`0x24F` / `0x7E3`) | P-Bus | XWD clutch / eLSD hydraulic pressure telemetry, 17+17 `$1A` DIDs & `$3B` coding |
| **[`openBCM`](https://github.com/jbsanderson92/openBCM)** | Body Control Module (`12779988 AA`) | I + P | Exterior lamps `0x300`, blink master `0x211`, RTC `0x520`, active-low `0xFF` `$AE` release & 20 `$3B` |
| **[`openMIU`](https://github.com/jbsanderson92/openMIU)** | Main Instrument Unit (`12763132 AA`) | I-Bus | Cluster gauges, odometer `0x450`, `0x535` `2.6 mL/tick` fuel integration, 8 `$AE` & 67 `$3B` |
| **[`openUEC`](https://github.com/jbsanderson92/openEUC)** | Underhood Electrical Center (`12783250 BE`) | I-Bus | Front lamps `0x370`, 4-stage `78K0` output pipeline, 20 `$AE` (`$AE F0` reset) & 13 `$3B` |
| **[`openREC`](https://github.com/jbsanderson92/openREC)** | Rear Electrical Center (`12772126 AE`) | I-Bus | Rear lamps/brake `0x380`, `PROFET` PWM banks, 22 `$AE` (`$AE F0` reset) & 4 `$3B` |
| **[`openACC`](https://github.com/jbsanderson92/openACC)** | Automatic Climate Control (`12758248 CA`) | I-Bus | `0x310` `DLC=7` getters, auto heated-seat engine (`0x070` SRS), `0x400`/`0x545` & 63-entry `$AE` table |
| **[`openDDM`](https://github.com/jbsanderson92/openDDM)** | Driver Door Module (`12772005 BA`) | I-Bus | Master window/mirror/lock arbitration `0x320`, 30 `$1A` DIDs, 15 `$AE` CPIDs & SPS map |
| **[`openPDM`](https://github.com/jbsanderson92/openPDM)** | Passenger Door Module (`12772004 BA`) | I-Bus | Passenger window/curb-mirror/lock status `0x330`, 30 `$1A` DIDs, 15 `$AE` CPIDs & SPS map |
| **[`openRDM`](https://github.com/jbsanderson92/openRDM)** | Rear Left & Right Door Modules (`0x24A` / `0x24B`) | I-Bus | `RLDM` (`0x340`) & `RRDM` (`0x350`) anti-pinch window/lock nodes, 31/30 DIDs & 6 `$AE` CPIDs |
| **[`openDSM`](https://github.com/jbsanderson92/openDSM)** | Driver & Passenger Seat Modules (`0x244` / `0x25A`) | I-Bus | Memory/power seat hall positioning, `AC3=0x20` 2-byte `$34` SPS quirk & 10 `$AE` motor CPIDs |
| **[`openSPA`](https://github.com/jbsanderson92/openSPA)** | Saab Parking Assistance (`12782474 AA`) | I-Bus | HCS12 `rd34_size=0`/`td36_sub=0x00` GBF stream, `0x500`/`0x183` distance/chime & `$AE` actuators |
| **[`openACM`](https://github.com/jbsanderson92/openACM)** | Airbag / Sensing & Diagnostic Module (`0x257`) | I-Bus | `0x070` SRS telltale & `b0[5]` passenger occupancy, 36 squib/sensor DIDs & 52 `$3B` `THALIS` configs |
| **[`openSRM`](https://github.com/jbsanderson92/openSRM)** | Sunroof Module (`12755983 EA`, `0x24D`) | I-Bus | `0x470` roof position/comfort-close broadcast, 28 `$1A` DIDs, 5 `$AE` CPIDs & HCS12 SPS map |
| **[`openSTC`](https://github.com/jbsanderson92/openSTC)** | Convertible Soft-Top Controller (`0x24E`) | I-Bus | Hydraulic pump/tonneau/bow latch state machine, 20 `$1A` DIDs, 2 `$AE` CPIDs & 7 `$3B` configs |
| **[`openTPMM`](https://github.com/jbsanderson92/openTPMM)** | Tire Pressure Monitoring Module (`0x25F`) | I-Bus | `0x530` 4-corner RF sensor ID/pressure/temp/battery telemetry, 24 `$1A` DIDs & 9 `$3B` placard configs |
| **[`openSLM`](https://github.com/jbsanderson92/openSLM)** | Shift Lock / Selector Lever Module (`0x25C`) | I-Bus | `0x230` PRNDM & Sentronic `M`/`+`/`-` gate broadcast, key/shift-lock solenoids & 2 `$AE` CPIDs |
| **[`openEHU`](https://github.com/jbsanderson92/openEHU)** | Entertainment Head Unit & Telematics (`0x258`+) | I-Bus + O-Bus | MY07+ `EHU` (`0x258`), `UHP` (`0x259`), `SDAR` (`0x253`), `OnStar` (`0x24D`/`0x25D`) & MOST coexistence |
| **[`openAHM`](https://github.com/jbsanderson92/openAHM)** | Additional / Parking Heater Module (`0x25E`) | I-Bus | Fuel-fired combustion fan/glow-pin/metering-pump/coolant-pump telemetry, ACC wake & 15 `$1A` DIDs |

<p align="right"><sub><a href="#table-of-contents">↑ Back to Table of Contents</a></sub></p>

---

## 9. Support, Legal Notice & Disclaimer

If you find this specification useful and want to fuel more 3AM clean-room builds, consider donating via PayPal:

[![Donate via PayPal](https://img.shields.io/badge/Donate-PayPal-00457C?style=for-the-badge&logo=paypal&logoColor=white)](https://www.paypal.com/donate/?business=KK8LANY5RT7ZC&no_recurring=0&item_name=to+support+more+3AM+projects&currency_code=USD)

### Legal Notice & Trademark Disclaimer
- **License:** Released under the **[MIT License](LICENSE)** — free to use, study, modify, and redistribute with attribution.
- **Independent Clean-Room Interoperability Specification:** Created solely for vehicle diagnostics, repair, education, bench testing, and aftermarket hardware interoperability (consistent with lawful interoperability analysis principles such as 17 U.S.C. § 1201(f) and right-to-repair).
- **No OEM Assets Distributed:** No OEM firmware images, calibration archives, copyrighted code, or proprietary diagnostic software tools are hosted, distributed, or linked in this repository.
- **Security Exclusion:** Anti-theft, vehicle security, key-authentication, seed-to-key algorithms, and immobilizer access-control secrets are intentionally excluded from this documentation.
- **Trademarks:** `Saab`, `General Motors`, `GMLAN`, `Tech 2`, `TIS2000`, `GlobalTIS`, `Trionic`, `Aisin`, `Haldex`, `Valeo`, `Delphi`, `Bosch`, `Lear`, `Continental`, `Hella`, `Webasto`, `Eberspächer`, `Freescale`/`NXP`, `Renesas`, `NEC`, `Motorola`, and all referenced part numbers are trademarks or property of their respective owners and are used nominatively solely for compatibility identification. This project is independent and not affiliated with or endorsed by any manufacturer.
- **Warranty & Safety Disclaimer:** Provided strictly **"AS IS"** without warranty of any kind, express or implied. Users are solely responsible for verifying vehicle wiring, bus termination, fusing, safety interlocks, emissions compliance, lighting/restraint/brake regulations, and off-road or bench validation before operation. Keep clear of radiator fans, throttle plates, and ignition/fuel circuits during diagnostic testing.
