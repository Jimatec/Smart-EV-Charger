# EKEPC2-S Modbus register map

## 1. Overview

The ESP8266 V4 firmware communicates with the
ETEK EKEPC2-S EVSE controller using Modbus RTU
over an isolated RS485 interface.

The firmware reads 25 registers and writes
only register 109 to control the charging-current limit.

All register addresses listed below are raw
Modbus addresses, not 4xxxx notation.

## 2. Communication settings

| Parameter | Value |
|---|---|
| Protocol | Modbus RTU |
| Interface | RS485 |
| Baud rate | 9600 |
| Data bits | 8 |
| Parity | None |
| Stop bits | 1 |
| Default slave address | 255, configurable |
| Polling interval | 5 seconds |
| Minimum write interval | 3 seconds |
| Read function | 0x03 - Read Holding Registers |
| Write function | 0x06 - Write Single Register |

## 3. Main operating registers

| Register | Meaning | Access in V4 | Conversion |
|---|---|---|---|
| 109 | Maximum output PWM duty cycle | Read/write | Raw / 100 (%) |
| 140 | Software version | Read | Raw |
| 141 | EVSE working state | Read | State code |
| 143 | RCMU state | Read | Raw |
| 144 | RFID state | Read | Raw |
| 145 | Lock state | Read | Raw |
| 147 | Charging current | Read | Raw / 10 (A) |
| 148 | Charging voltage | Read | Raw / 10 (V) |
| 149 | Charging power | Read | Raw (W) |
| 151 | Rotary selector PWM | Read | Raw / 100 (%) |
| 152 | Actual output PWM | Read | Raw / 100 (%) |

These conversions correspond to the V4 firmware
implementation.

PWM readings are limited to the range 0-100%.

## 4. EVSE operating states

Register 141 is converted into a text state
by the ESP8266 firmware.

| Raw value | MQTT state | Description |
|---|---|---|
| 1 | ready | EVSE ready |
| 2 | rfid_waiting | Waiting for RFID authorization |
| 3 | vehicle_connected | Vehicle connected |
| 4 | vehicle_connected | Vehicle connected |
| 5 | charging | Charging in progress |
| 6 | ventilation_required | Ventilation required |
| 7 | cp_pe_short | CP to PE short circuit |
| 8 | rcmu_fault | Residual current monitoring fault |
| 9 | diode_short | Control Pilot diode fault |
| 10 | pp_disconnected | Proximity Pilot disconnected |
| 11 | lock_fault | Connector locking fault |
| 12 | rfid_fault | RFID fault |
| 13 | circuit_overload_dlb | Dynamic load balancing overload |
| Other | unknown | Unknown state |

This table describes the state mapping implemented
in the V4 firmware.

## 5. Charging-current control

Register 109 controls the maximum output
PWM duty cycle.

The V4 firmware accepts charging-current limits
between 6 A and 32 A.

The conversion is:

PWM (%) = Current (A) / 0.6

Raw register value = round(Current / 0.6 x 100)

### Conversion examples

| Current limit | PWM duty cycle | Register 109 |
|---:|---:|---:|
| 6 A | 10.00% | 1000 |
| 8 A | 13.33% | 1333 |
| 10 A | 16.67% | 1667 |
| 12 A | 20.00% | 2000 |
| 15 A | 25.00% | 2500 |
| 16 A | 26.67% | 2667 |
| 20 A | 33.33% | 3333 |
| 24 A | 40.00% | 4000 |
| 25 A | 41.67% | 4167 |
| 30 A | 50.00% | 5000 |
| 32 A | 53.33% | 5333 |

The current limit is received from Home Assistant
through the MQTT topic:

`maison/ve/consigne_amps`

Register 109 is the only register written
by the V4 firmware.

A zero-current MQTT command is rejected.

Charging authorization is managed separately
by the Sonoff Basic relay in the Control Pilot circuit.

The commanded current is a maximum authorized
current, not a measurement of actual vehicle current.

## 6. PWM monitoring

Three PWM registers are monitored.

| Register | Function |
|---|---|
| 109 | Maximum PWM command |
| 151 | Rotary selector PWM |
| 152 | Actual output PWM |

These values can differ depending on the EVSE
operating state and controller configuration.

Do not interpret the output PWM as an actual
charging-current measurement.

### Example from the actual installation

| Parameter | Observed value |
|---|---|
| EVSE state | ready (1) |
| Target current | 30 A |
| Applied current | 30 A |
| Saved current | 30 A |
| Register 109 | 5000 / 50.00% |
| Register 151 | 5333 / 53.33% |
| Register 152 | 10000 / 100.00% |

These values were observed while the EVSE
was in the ready state, not while charging.

## 7. External meter and DLB configuration

The following registers are read for diagnostic
purposes only.

| Register | Firmware interpretation | Access |
|---|---|---|
| 91 | External meter type | Read |
| 92 | External meter baud rate | Read |
| 93 | External meter address | Read |
| 94 | External meter power register | Read |
| 95 | External meter current register | Read |
| 96 | DLB configuration / mode | Read |

All values are displayed as raw register values
in the embedded HTML interface.

The V4 firmware does not modify these registers.

Register 114, associated with internal DLB selection
in the manufacturer documentation, is not written
by the V4 firmware.

## 8. External meter diagnostic registers

| Register | Firmware interpretation | Access |
|---|---|---|
| 159 | External meter voltage L1 | Read |
| 160 | External meter voltage L2 | Read |
| 161 | External meter voltage L3 | Read |
| 162 | External meter current | Read |
| 163 | External meter total power | Read |
| 164 | Energy counter - high word | Read |
| 165 | Energy counter - low word | Read |
| 166 | DLB meter current | Read |

### Combined energy value

Registers 164 and 165 are combined into
an unsigned 32-bit value.

Energy raw = (Register 164 x 65536) + Register 165

The firmware displays this combined value
without applying an energy unit conversion.

No verified kWh scaling is assumed.

### Diagnostic limitations

Registers 91-96 and 159-166 may depend
on the EKEPC2-S hardware and firmware revision.

Some of these addresses are identified as spare
registers in manufacturer documentation.

Values such as 65535 or 0 must not automatically
be interpreted as valid electrical measurements.

The actual installation displays 65535 for
registers 91-96 and zero for registers 159-166.

These readings are retained for diagnostic purposes.

## 9. External energy monitoring

The actual installation uses an independent
PZEM-004T V3 energy meter connected to a
Sonoff Basic running Tasmota.

Home Assistant uses the PZEM measurements
for actual EV charging current, power and energy.

The dynamic load balancing algorithm is
implemented externally in Home Assistant.

It does not rely on the internal EKEPC2-S
external meter or DLB diagnostic registers.

See [Home Assistant integration](../home-assistant/README.md).

## 10. Embedded HTML diagnostics

The ESP8266 web interface displays the main
operating parameters and diagnostic registers.

<p align="center">
  <a href="../images/web-interface.png">
    <img src="../images/web-interface.png" width="600" alt="Modbus diagnostics and configuration">
  </a>
  <br>
  <em>Actual V4 Modbus diagnostics - anonymized screenshot</em>
</p>

The interface provides access to:

- Modbus communication status.
- EVSE operating state.
- PWM command and feedback values.
- Target, applied and saved current limits.
- Registers 91-96.
- Registers 159-166.
- Modbus slave address configuration.
- MQTT connection status.

The current HTML interface is available in French.

## 11. Communication recovery

The V4 firmware supports automatic restoration
of the saved charging-current limit following
a reboot or Modbus communication recovery.

Register 109 is used to verify the applied
PWM command.

All 25 register reads contribute to the
overall Modbus polling success status.

An unsupported diagnostic register may therefore
affect the reported communication status.

The firmware does not implement a command-expiry
fail-safe.

Loss of Modbus or MQTT communication must not
be interpreted as proof that charging has stopped.

## 12. Manufacturer documentation

Reference documents:

- ETEK EKEPC2-C/S RS485 Communication Setup Guide.
- ETEK Usage Manual for EKEPC2-C/S.

Manufacturer website:

https://www.etek-china.com/

### Serial settings discrepancy

The RS485 Communication Setup Guide specifies
9600 baud, 8N1, consistent with the V4 firmware.

The Usage Manual specifies 38400 baud, 8N1.

Verify the actual controller revision and
communication settings before changing
the baud rate.

The current JIMATEC installation operates
at 9600 baud.

Manufacturer documents are not redistributed
in this repository.

## 13. Related documentation

- [Main project README](../README.md)
- [Hardware documentation](../hardware/README.md)
- [ESP8266 firmware](../firmware/README.md)
- [Home Assistant integration](../home-assistant/README.md)

Copyright (c) 2026 JIMATEC.
