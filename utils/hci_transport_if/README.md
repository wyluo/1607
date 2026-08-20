# HCI Transport Interface {#mainpage}

## 1. Overview
The **HCI Transport Interface (HCITL)** is a platform-agnostic abstraction layer designed to facilitate seamless communication between upper-layer protocol stacks (e.g., Bluetooth, SLE, ANT, OpenThread) and diverse physical hardware interfaces.

By decoupling the protocol logic from the hardware-specific implementations, HCITL allows the system to switch between UART, SDIO, or IPC (Intersys) without modifying the upper-layer stack code.

## 2. Key Features
- **Multi-User Support**: Implemented via reference counting, allowing multiple software modules (e.g., BT Stack + Vendor Info Tool) to share the same physical bus safely.
- **H4 State Machine**: A robust, re-entrant H4 protocol parser handling stream-to-packet reassembly with zero-copy orientation.
- **Thread Safety**: Integrated OS primitives (Mutex/ThreadFlags) ensure atomic access to shared hardware resources.
- **Power Management**: Leverages underlying BSP-level Sleep Wake Locks to ensure bus integrity during low-power transitions.

## 3. System Architecture
The following diagram illustrates the hierarchical positioning of the HCITL within the system:

```text
+-------------------------------------------------------------------+
|                   Upper Layer Protocol Stacks                     |
|      (Bluetooth Stack / SLE Stack / ANT / OpenThread / etc.)      |
+-------------------------------------------------------------------+
                                 |
                  [hci_transport_if.h (Public API)]
                                 |
+-------------------------------------------------------------------+
|                    HCI Transport Interface                        |
|   - User Management (Ref Counting)   - Routing & Dispatching      |
|   - H4 Protocol Parsing (H4-TL)      - Statistics Tracking        |
+-------------------------------------------------------------------+
                                 |
                [hci_transport_internal.h (Private API)]
                                 |
+-----------------------+-----------------------+-------------------+
|  UART Physical Layer  |  SDIO Physical Layer  | IPC (Inter-Sys)   |
|     (uarthci.c)       |    (hci_sdio_bus.c)   |  (intersyshci.c)  |
+-----------------------+-----------------------+-------------------+