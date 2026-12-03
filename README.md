# Home Assistant Integration

The Smart EV Charger project integrates the ETEK EKEPC2
EVSE controller with Home Assistant through an ESP8266
MQTT gateway.

The integration provides dynamic load balancing,
charging authorization, energy monitoring and
electricity cost calculation.

## Home Assistant dashboard

<p align="center">
  <a href="../images/ha-ev-dashboard.png">
    <img src="../images/ha-ev-dashboard.png" width="850" alt="Home Assistant EV charging dashboard">
  </a>
  <br>
  <em>Actual Home Assistant EV charging dashboard</em>
</p>

## Main features

- Dynamic EV charging current regulation.
- Household electrical load monitoring.
- Independent EV current and energy measurement.
- Linky smart meter backup measurement.
- Automatic and manual charging current modes.
- EKEPC2 rotary selector current limitation.
- Adjustable household current margin.
- MQTT charging current commands.
- Periodic MQTT command refresh.
- EDF Tempo charging authorization.
- Manual charging authorization override.
- Daily and monthly energy consumption monitoring.
- Monthly charging cost calculation.
- Previous month charging cost reporting.
- Native Home Assistant dashboard without HACS cards.

## System architecture

The Home Assistant integration uses three main
measurement sources:

- Household PZEM: total household current.
- EV PZEM: actual EV current, power and energy.
- Linky smart meter: backup household current.

Home Assistant calculates the available charging current
and sends the requested current limit to the ESP8266
gateway through MQTT.

The ESP8266 communicates with the EKEPC2 controller
through the RS485 Modbus interface.

Charging authorization is managed separately through
a relay controlling the Control Pilot circuit.

<p align="center">
  <a href="../hardware/architecture.svg">
    <img src="../hardware/architecture.svg" width="800" alt="Smart EV Charger architecture">
  </a>
</p>

## Configuration files

| File | Description |
|---|---|
| [ev-regulation.yaml](ev-regulation.yaml) | Dynamic charging current regulation |
| [ev-tempo.yaml](ev-tempo.yaml) | Optional EDF Tempo charging authorization |
| [ev-energy.yaml](ev-energy.yaml) | Energy cost monitoring |
| [dashboard.yaml](dashboard.yaml) | Home Assistant Lovelace dashboard view |
| [entity-mapping.md](entity-mapping.md) | Entity IDs and installation parameters |

## Dynamic load balancing

The available charging current is calculated using
the total household current and the actual EV current.

The basic calculation is:

    Household current excluding EV =
        Total household current - Actual EV current

    Available EV current =
        Maximum household current
        - Regulation margin
        - Household current excluding EV

The calculated current is constrained by:

- Minimum EV charging current.
- Maximum EV charging current.
- User-defined automatic current limit.
- EKEPC2 rotary selector limit.

The reference implementation also includes a Linky
backup regulation strategy and an overcurrent
reduction threshold.

### Reference installation parameters

| Parameter | Value |
|---|---:|
| Electrical supply | Single phase |
| Maximum household current | 60 A |
| Maximum EV charging current | 32 A |
| Minimum EV charging current | 6 A |
| Adjustable regulation margin | 0–10 A |
| Overcurrent reduction threshold | 58 A |
| Primary PZEM freshness threshold | 30 s |
| Linky freshness threshold | 180 s |
| MQTT command refresh | 120 s |

These parameters must be adapted to the electrical
installation and available power supply.

### Automatic mode

Home Assistant adjusts the charging current according
to household consumption and configured limits.

### Manual mode

The user selects the requested charging current.

The EKEPC2 rotary selector limit remains applicable,
but manual mode bypasses dynamic household load
regulation.

## MQTT communication

The charging current command is published to:

    maison/ve/consigne_amps

Example payload:

    16

This requests a charging current limit of 16 A.

| Parameter | Value |
|---|---|
| Payload format | Numeric |
| Unit | A |
| Minimum current | 6 A |
| Maximum current | 32 A |
| Retained message | Yes |

A 0 A command is not supported as a charging stop
command.

Charging authorization is controlled separately.

See the [firmware documentation](../firmware/README.md)
for additional information.

## EDF Tempo charging authorization

EDF Tempo is an optional French electricity tariff
with six pricing periods based on three day colors
and peak/off-peak hours.

The reference installation uses three charging
authorization modes:

| Mode | Description |
|---|---|
| AUTO | Charging authorized during blue off-peak hours only |
| FORCE | Charging authorized regardless of tariff |
| ARRET | Charging authorization disabled |

FORCE mode automatically returns to AUTO at 06:00,
provided that Home Assistant is running at that time.

Charging authorization and charging current
regulation are independent functions.

Users outside France can replace the Tempo automation
with their own charging schedule or tariff strategy.

## Energy and cost monitoring

An independent PZEM energy meter measures the
electricity consumed by the EV charger.

Home Assistant calculates charging costs using
successive changes in the cumulative energy counter.

    Cost increment = Energy increment x Electricity price

The electricity price is selected according to the
active tariff period.

The dashboard displays:

- Current month energy consumption.
- Previous month energy consumption.
- Daily energy consumption history.
- Current month charging cost.
- Previous month charging cost.
- Instantaneous charging power.
- Household and EV current history.

Electricity prices are defined in `ev-energy.yaml`
and must be updated according to the user's contract.

For EDF Tempo, the tariff day runs from 06:00
to 06:00 the following day.

Correct tariff information is required to calculate
charging costs accurately.

## Installation

### 1. Prerequisites

- A working Home Assistant installation.
- An MQTT broker.
- Home Assistant MQTT integration.
- A configured ESP8266 EKEPC2 gateway.
- Household current measurement.
- Independent EV current and energy measurement.
- Optional backup household current measurement.
- Optional tariff information and CP control relay.

### 2. Enable Home Assistant packages

Add the following configuration to the existing
`homeassistant:` section of `configuration.yaml`:

```yaml
homeassistant:
  packages: !include_dir_named packages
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

MIT for original project contributions,
subject to owner approval before publication.

Third-party designs, libraries and manufacturer
documentation retain their own licenses.

The Thingiverse gateway enclosure is linked
rather than redistributed.

Copyright (c) 2026 JIMATEC.
