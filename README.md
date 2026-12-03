# Smart EV Charger

### Home Assistant integration & dynamic load balancing

A DIY connected single-phase EV charging station based on
the ETEK EKEPC2-S, an ESP8266 gateway and a Sonoff/PZEM
energy monitor.

<p align="center">
  <img src="images/evse-overview.jpg" width="450" alt="Installed EV charger">
  <br>
  <em>JIMATEC Smart EV Charger</em>
</p>

## Features

- Local Wi-Fi/MQTT integration with Home Assistant discovery.
- Modbus RTU monitoring and charging-current limit control.
- Independent charging authorization through the Control Pilot (CP) circuit.
- Real-time EV current, power and energy measurement via PZEM and Sonoff/Tasmota.
- Household-load-based dynamic charging control.
- Tariff-aware scheduling (EDF Tempo).
- Local LCD display.
- Custom-designed 3D-printed LCD front panel holder.
- Independent 6 mA DC residual current monitoring.

## Architecture

<p align="center">
  <a href="hardware/architecture.svg">
    <img src="hardware/architecture.svg" width="750" alt="Functional architecture">
  </a>
  <br>
  <em>General functional architecture</em>
</p>

The gateway and the Sonoff/PZEM subsystem are independent.
Home Assistant coordinates them using household and EV
measurements.

The EVSE controller remains responsible for its own
charging and protection functions.

## Hardware

<p align="center">
  <img src="images/gateway-hardware.jpg" width="350" alt="RS485 gateway">
  <br>
  <em>ESP8266 and isolated RS485 gateway</em>
</p>

| Part | Description |
|---|---|
| EVSE controller | ETEK EKEPC2-S |
| Gateway | Wemos D1 mini ESP8266 |
| Serial interface | Isolated automatic-direction TTL/RS485 module |
| Power supply | Independent 230 V AC / 5 V DC module, 700 mA |
| Gateway enclosure | [Thingiverse 4260260](https://www.thingiverse.com/thing:4260260), DIN rail with partition |
| Energy monitoring | PZEM-004T V3 and Sonoff/Tasmota |
| Charging authorization | Modified Sonoff Basic with dry-contact relay |
| Power contactor | Schneider iCT 63 A, 230 V AC coil |
| Residual current protection | Type A RCD, 40 A / 30 mA |
| Power circuit protection | 32 A two-pole circuit breaker |
| Auxiliary circuit protection | 2 A circuit breaker |
| DC residual current monitoring | 6 mA RCMU |
| Local display | ETEK LCD display |
| LCD holder | Original JIMATEC 3D-printed design |
| Vehicle connection | Type 2 connector |

The 63 A contactor rating is a component rating,
not the maximum charger current.

See [hardware notes](hardware/README.md)
and [register map](docs/modbus-registers.md).

## Complete electrical wiring diagram

The complete wiring diagram includes:

- Household electrical panel.
- Type A 40 A / 30 mA residual current protection.
- 32 A two-pole circuit breaker.
- 2 A auxiliary circuit breaker.
- Schneider iCT 63 A power contactor.
- ETEK EKEPC2-S controller and terminal numbers.
- RCMU and LCD dedicated connectors.
- Modified Sonoff Basic.
- Modified PZEM-004T V3.
- Independent 5 V power supply.
- Wemos D1 mini and isolated RS485 interface.
- Type 2 vehicle connector.

<p align="center">
  <a href="hardware/complete-wiring-diagram-revE.svg">
    <img src="hardware/complete-wiring-diagram-revE.svg" width="900" alt="Complete electrical wiring diagram">
  </a>
  <br>
  <em>Complete electrical wiring diagram - Revision E</em>
</p>

[Open full-size wiring diagram](hardware/complete-wiring-diagram-revE.svg)

## Hardware modifications

### Sonoff Basic - dry-contact relay

The Sonoff Basic relay has been modified to provide
a voltage-free contact.

This contact is inserted in series with the Control Pilot
(CP) signal between the EKEPC2-S controller and the
Type 2 vehicle connector.

The Sonoff does not switch the charging power directly.
The Schneider contactor remains controlled by the
EKEPC2-S through terminals 3 and 4.

### PZEM-004T V3 - 3.3 V modification

The PZEM serial interface is powered directly from
the Sonoff Basic 3.3 V supply.

A 1 kOhm resistor is added in parallel with R8
to reduce its equivalent resistance to approximately
500 Ohms.

This modification improves compatibility with
3.3 V serial communication.

The PZEM AC voltage input is permanently powered
through the 2 A auxiliary circuit breaker.

Reference:
[Tasmota PZEM documentation](https://tasmota.github.io/docs/PZEM-0XX/)

Disconnect all mains power before performing any
hardware modification. Verify the PCB revision
and preserve electrical isolation.

## Custom 3D-printed LCD holder

Original JIMATEC design for mounting the LCD display
on the front panel of the EV charger enclosure.

<p align="center">
  <img src="images/evse-lcd-display.jpg" width="350" alt="Custom LCD front panel holder">
  <br>
  <em>Custom-designed LCD front panel holder</em>
</p>

The original STL file is available in the repository
and can be viewed interactively using the GitHub
3D model viewer.

[3D model and documentation](hardware/3d-printing/)

## Firmware

The included V4 sketch is the original implementation
with personal network defaults and credentials removed.

Install the ESP8266 Arduino core and select:

`LOLIN(WEMOS) D1 R2 & mini`

Required libraries:

- ArduinoHA
- ModbusMaster
- WiFiManager
- PubSubClient

Configure Wi-Fi and the MQTT broker using the setup portal.

The default example IP is intentionally non-routable
for ordinary deployments; replace it with your broker IP.

Use a fresh device or review existing EEPROM settings.

See [firmware notes](firmware/README.md).

## Embedded HTML web interface

The ESP8266 gateway includes an embedded HTML
web interface for monitoring, configuration,
diagnostics and maintenance.

<p align="center">
  <a href="images/web-interface.png">
    <img src="images/web-interface.png" width="500" alt="Embedded web interface">
  </a>
  <br>
  <em>Embedded HTML web interface - V4 firmware</em>
</p>

Main features:

- Real-time EVSE status monitoring.
- Modbus and MQTT connection status.
- Target, applied and saved charging-current limits.
- PWM command and feedback monitoring.
- Modbus register diagnostics.
- MQTT broker configuration.
- Static IP or DHCP network configuration.
- Web-based OTA firmware update.
- Remote restart and Wi-Fi reset.

The interface is hosted directly by the ESP8266
and can be accessed without Home Assistant.

The current interface is available in French.

See [firmware documentation](firmware/README.md)
for additional information.

## Home Assistant

Enable MQTT discovery.

The firmware subscribes to:

`maison/ve/consigne_amps`

This MQTT topic accepts a numeric charging-current
limit between 6 A and 32 A.

This is a current limit, not a stop command.

Home Assistant coordinates:

- Dynamic load balancing.
- Household current monitoring.
- EV charging current monitoring.
- Charging authorization.
- EDF Tempo tariff management.
- Energy consumption monitoring.
- Charging cost calculation.

See [integration design](home-assistant/README.md)
for the load-balancing algorithm, tariff policy
and remaining implementation work.

## Real installation

<p align="center">
  <img src="images/evse-internal-view.jpg" width="350" alt="Internal EVSE wiring">
  <img src="images/ekepc2-controller.jpg" width="350" alt="ETEK EKEPC2-S controller">
  <br>
  <em>Internal EVSE wiring and ETEK EKEPC2-S controller</em>
</p>

<p align="center">
  <img src="images/lcd-connection.jpg" width="350" alt="Rear LCD connection">
  <img src="images/gateway-hardware.jpg" width="350" alt="ESP8266 gateway">
  <br>
  <em>Rear LCD connection and ESP8266 RS485 gateway</em>
</p>

## Status and safety

> **WARNING - MAINS VOLTAGE**
>
> This project involves hazardous 230 V AC mains voltage.
> It is a DIY documentation project, not a certified
> EVSE design.

The supplied sketch has not been compiled or
hardware-tested as packaged.

The wiring diagram is based on the actual installation.
Final verification of the wiring, component ratings,
electrical insulation, CP switching and protection
functions is required.

The existing firmware restores its saved current limit
and does not implement a communication-loss
charging shutdown.

Do not rely on Home Assistant, Wi-Fi or MQTT
as electrical protection.

Mains installation must be assessed by a qualified
professional.

Never disconnect protective earth.

The enclosure partition alone does not establish
electrical compliance.

## License

## License

Original software and documentation are licensed
under the [MIT License](LICENSE).

The original JIMATEC LCD front panel holder STL
file is licensed under the
[Creative Commons Attribution 4.0 International License (CC BY 4.0)](https://creativecommons.org/licenses/by/4.0/).

Third-party libraries and components remain subject
to their respective licenses.

Copyright (c) 2026 JIMATEC.

The Thingiverse gateway enclosure is linked
rather than redistributed.

Copyright (c) 2026 JIMATEC.
