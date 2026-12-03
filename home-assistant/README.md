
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
