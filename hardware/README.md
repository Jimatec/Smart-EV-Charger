# Hardware documentation

## 1. Overview

The Smart EV Charger is a DIY single-phase connected
EV charging station based on the ETEK EKEPC2-S controller.

The system integrates an ESP8266 Modbus gateway,
a modified Sonoff Basic and a PZEM-004T V3 energy meter.

<p align="center">
  <img src="../images/evse-internal-view.jpg" width="450" alt="EV charger internal wiring">
  <br>
  <em>Actual EV charger installation</em>
</p>

## 2. Bill of Materials (BOM)

| Component | Specification | Quantity | Source |
|---|---|---:|---|
| EVSE controller | ETEK EKEPC2 | 1 | ETEK |
| LCD display | EKEPC2 compatible | 1 | ETEK |
| RCMU | 6 mA DC residual current detection | 1 | ETEK compatible |
| Power contactor | Schneider iCT 63 A, 230 V AC coil | 1 | Schneider Electric |
| RCD | Type A, 40 A, 30 mA | 1 | Electrical supplier |
| Power circuit breaker | 32 A, 2 poles | 1 | Electrical supplier |
| Auxiliary circuit breaker | 2 A | 1 | Electrical supplier |
| Wi-Fi gateway | Wemos D1 mini ESP8266 | 1 | Generic |
| RS485 interface | Isolated TTL/RS485, automatic direction | 1 | [AliExpress](https://fr.aliexpress.com/item/1005010178764203.html) |
| AC/DC power supply | 230 V AC / 5 V DC, 700 mA | 1 | [AliExpress](https://fr.aliexpress.com/item/1005001696087825.html) |
| Gateway enclosure | 3D-printed DIN rail enclosure | 1 | [Thingiverse](https://www.thingiverse.com/thing:4260260) |
| Wi-Fi relay | Sonoff Basic, modified dry contact | 1 | Sonoff |
| Energy meter | PZEM-004T V3 with external CT | 1 | Generic |
| Resistor | 1 kOhm, PZEM modification | 1 | Generic |
| LCD holder | Custom 3D-printed front panel holder | 1 | [JIMATEC design](3d-printing/) |
| Charging cable | Type 2, single phase | 1 | EV charging supplier |
| Main enclosure | Electrical enclosure with DIN rails | 1 | Electrical supplier |

The 63 A contactor rating is a component rating.
The charging circuit is protected by a 32 A circuit breaker.

Supplier links are provided for reference.
Component specifications and availability must be
checked before ordering.

## 3. Complete electrical wiring diagram

<p align="center">
  <a href="complete-wiring-diagram-revE.svg">
    <img src="complete-wiring-diagram-revE.svg" width="900" alt="Complete wiring diagram">
  </a>
  <br>
  <em>Complete electrical wiring diagram - Revision E</em>
</p>

[Open full-size wiring diagram](complete-wiring-diagram-revE.svg)

### Electrical protection architecture

The installation is divided into two separate areas.

**House electrical panel:**

- Type A RCD, 40 A / 30 mA.
- Two-pole 32 A circuit breaker.

**EV charger enclosure:**

- 2 A auxiliary circuit breaker.
- Schneider iCT 63 A power contactor.
- EKEPC2-S controller.
- 6 mA DC residual current monitoring unit.
- Sonoff Basic and PZEM energy meter.
- Independent 5 V power supply.
- ESP8266 and isolated RS485 gateway.

The auxiliary circuit breaker is connected downstream
of the 32 A circuit breaker.

## 4. ETEK EKEPC2-S controller

<p align="center">
  <img src="../images/ekepc2-controller.jpg" width="350" alt="EKEPC2-S controller">
  <br>
  <em>ETEK EKEPC2-S controller</em>
</p>

### Terminal connections

| Terminal | Function | Connection |
|---|---|---|
| 1 | L | Auxiliary circuit phase |
| 2 | N | Auxiliary circuit neutral |
| 3 | P1 | Phase downstream of 2 A breaker |
| 4 | P2 | Contactor coil A1 |
| 19 | PE | Protective earth |
| 20 | CP | Sonoff dry contact |
| 21 | PP | Not connected in this installation |
| 22 | 5 V output | Not used |
| 23 | RS485 A+ | Brown wire |
| 24 | RS485 B- | Yellow wire |
| RCMU connector | Residual current monitoring | Dedicated manufacturer cable |
| LCD connector | Local display | Dedicated manufacturer cable |

The LCD and RCMU use their original dedicated
manufacturer connectors.

Their internal connector pinouts are not reproduced
in this documentation.

## 5. Power contactor

The Schneider iCT 63 A contactor is controlled
by the EKEPC2-S internal dry contact.

The contactor coil operates at 230 V AC.

| Origin | Destination |
|---|---|
| Phase downstream of 2 A breaker | EKEPC2 terminal 3 |
| EKEPC2 terminal 4 | Contactor A1 |
| Auxiliary neutral | Contactor A2 |

The EKEPC2-S remains responsible for controlling
the main charging contactor.

## 6. Residual current monitoring

The installation includes a 6 mA DC residual
current monitoring unit (RCMU).

Both phase and neutral conductors pass through
the RCMU sensing aperture.

The protective earth conductor does not pass
through the RCMU.

The RCMU is connected directly to the dedicated
EKEPC2-S connector.

The effectiveness of the complete residual current
protection system must be verified.

## 7. ESP8266 Modbus gateway

<p align="center">
  <img src="../images/gateway-hardware.jpg" width="350" alt="ESP8266 RS485 gateway">
  <br>
  <em>Actual ESP8266 and isolated RS485 gateway</em>
</p>

The gateway uses a Wemos D1 mini ESP8266 and an
isolated automatic-direction TTL/RS485 module.

The actual RS485 board includes a B0505-series
DC/DC component.

An independent AC/DC power supply provides
5 V to the Wemos.

The RS485 module is powered from the Wemos
3.3 V output.

### TTL connections

| Wemos D1 mini | GPIO | RS485 module |
|---|---|---|
| TX | GPIO1 | RX |
| RX | GPIO3 | TX |
| 3V3 | - | VIN |
| GND | - | GND |

### RS485 connections

| RS485 module | EKEPC2-S | Wire colour |
|---|---|---|
| A+ | Terminal 23 | Brown |
| B- | Terminal 24 | Yellow |

### Serial configuration

- Protocol: Modbus RTU.
- Baud rate: 9600.
- Data bits: 8.
- Parity: None.
- Stop bits: 1.
- Automatic RS485 direction control.

The firmware also declares GPIO14 (D5) for
DE/RE control.

This connection is not required by the
automatic-direction RS485 module.

Verify the module pin convention, supply voltage
compatibility and available regulator current.

Do not use protective earth as the gateway
power supply return.

The isolated bus reference requirements must
be checked against the actual transceiver documentation.

### Component sources

- [Isolated RS485 module](https://fr.aliexpress.com/item/1005010178764203.html)
- [AC/DC power supply](https://fr.aliexpress.com/item/1005001696087825.html)
- [DIN rail enclosure](https://www.thingiverse.com/thing:4260260)

Select the 5 V power supply version, not 12 V.

## 8. Sonoff Basic modification

The Sonoff Basic runs Tasmota firmware.

Its internal relay has been modified to provide
a voltage-free contact.

The dry contact is inserted in series with
the Control Pilot signal.

CP signal path:

EKEPC2 terminal 20 -> Sonoff dry contact -> Type 2 CP

- Relay open: charging authorization removed.
- Relay closed: charging authorization enabled,
  subject to the EKEPC2-S charging conditions.

The Sonoff does not switch the vehicle charging
power directly.

The original electrical isolation must be preserved
and the modified relay isolation must be verified.

## 9. PZEM-004T V3 energy monitoring

The PZEM measures the actual EV charging current,
voltage, power and energy consumption.

Its AC voltage input is permanently powered
downstream of the 2 A auxiliary circuit breaker.

The external current transformer measures
the vehicle charging phase conductor only.

### 3.3 V hardware modification

The PZEM serial interface is powered from
the Sonoff Basic 3.3 V supply.

A 1 kOhm resistor is added in parallel with
the original R8 resistor.

| Parameter | Value |
|---|---|
| Original R8 | 1 kOhm |
| Additional resistor | 1 kOhm |
| Equivalent resistance | 500 Ohms |
| Serial interface supply | 3.3 V |

Verify the PCB revision before applying
this modification.

### Serial connections

| Sonoff Basic | PZEM-004T V3 |
|---|---|
| 3.3 V | VCC |
| TX | RX |
| RX | TX |
| GND | GND |

Reference:
[Tasmota PZEM documentation](https://tasmota.github.io/docs/PZEM-0XX/)

## 10. LCD display and custom holder

<p align="center">
  <img src="../images/evse-lcd-display.jpg" width="350" alt="LCD front panel">
  <img src="../images/lcd-connection.jpg" width="350" alt="LCD rear connection">
  <br>
  <em>LCD front panel and rear connection</em>
</p>

The LCD display is connected directly to
the dedicated EKEPC2-S LCD connector.

The front panel holder is an original
JIMATEC 3D-printed design.

The STL file is available in the repository.

[Custom LCD holder - STL and documentation](3d-printing/)

## 11. Type 2 vehicle connection

| Signal | Connection |
|---|---|
| L | Charging power circuit |
| N | Charging power circuit |
| PE | Permanent protective earth connection |
| CP | EKEPC2-S through Sonoff dry contact |
| PP | Not connected in this installation |

The PP arrangement describes the existing installation.
Its suitability must be checked against the cable
configuration and applicable EV charging requirements.

## 12. Safety and limitations

WARNING: This project involves hazardous mains voltage.

This documentation describes a DIY installation.
It is not a certified EVSE design.

- Disconnect all mains power before hardware modifications.
- Never disconnect protective earth.
- Verify electrical insulation and component ratings.
- Verify the Sonoff dry-contact modification.
- Verify RCMU detection and contactor shutdown.
- Verify behavior following Wi-Fi, MQTT or Modbus loss.
- Do not use Home Assistant as electrical protection.
- Verify conductor sizes and circuit breaker coordination.
- Verify enclosure thermal performance.
- Verify the complete installation against applicable standards.

The photographs show the actual Wemos, RS485 board,
independent AC/DC board and enclosure partition.

Exact component ratings and isolation certification
cannot be established from photographs.

The enclosure partition alone does not establish
electrical compliance.

The wiring diagram must be checked against the
actual installation before reproduction.

Mains installation must be assessed by a qualified
professional.

## 13. Related documentation

- [Main project README](../README.md)
- [Modbus register map](../docs/modbus-registers.md)
- [Firmware documentation](../firmware/README.md)
- [Home Assistant integration](../home-assistant/README.md)
- [3D-printed parts](3d-printing/)

Copyright (c) 2026 JIMATEC.
