
# Home Assistant Entity Mapping

This document describes the Home Assistant entities used by the Smart EV Charger project.

Entity IDs are based on the original JIMATEC installation. Some installation-specific identifiers have been replaced with generic names.

Adapt these entities to your own installation before deploying the YAML packages.

## 1. External measurement entities

These entities must already exist in Home Assistant.

| Entity ID | Description | Unit |
|---|---|---|
| `sensor.tasmota_energy_current` | Total household current measured by PZEM | A |
| `sensor.tasmota_energy_current_2` | Actual EV charging current measured by PZEM | A |
| `sensor.tasmota_energy_power_2` | EV charging power | W |
| `sensor.tasmota_energy_total_2` | Cumulative EV energy consumption | kWh |
| `sensor.linky_current` | Backup household current measurement | A |
| `sensor.ekepc2_pwm_rotary` | EKEPC2 rotary selector PWM value | % |

The household current measurement must include the EV charging current.

The Linky meter is used as a backup when the primary household PZEM measurement is no longer considered fresh.

Other compatible current and energy meters may be used, provided that their measurements and update rates are suitable.

## 2. EKEPC2 MQTT entities

The following entities are published by the ESP8266 gateway through MQTT discovery using the ArduinoHA library.

| Entity ID | Description |
|---|---|
| `sensor.ekepc2_state_raw` | Raw EVSE operating state |
| `sensor.ekepc2_state_text` | Decoded EVSE operating state |
| `sensor.ekepc2_rcmu_raw` | Residual current monitoring status |
| `sensor.ekepc2_rfid_raw` | RFID status |
| `sensor.ekepc2_lock_raw` | Connector locking status |
| `sensor.ekepc2_current` | Current reported by EKEPC2 |
| `sensor.ekepc2_voltage` | Voltage reported by EKEPC2 |
| `sensor.ekepc2_power` | Power reported by EKEPC2 |
| `sensor.ekepc2_pwm` | Current PWM value |
| `sensor.ekepc2_sw_version` | Controller software version |
| `sensor.ekepc2_target_current` | Requested charging current |
| `sensor.ekepc2_applied_current` | Current limit applied by the gateway |
| `sensor.ekepc2_pwm_cmd` | Commanded PWM value |
| `sensor.ekepc2_pwm_rotary` | Rotary selector PWM value |
| `sensor.ekepc2_debug` | Diagnostic information |
| `binary_sensor.ekepc2_comm_ok` | Modbus communication status |

Actual entity IDs may differ depending on the Home Assistant MQTT discovery configuration and entity registry.

The independent PZEM measurements are used for dynamic load regulation and energy monitoring.

## 3. Charging regulation helpers

These helpers are defined in [`ev-regulation.yaml`](ev-regulation.yaml).

| Entity ID | Description | Range |
|---|---|---|
| `input_select.ev_charge_mode` | Charging regulation mode | Manuel / Auto |
| `input_number.ev_max_current` | Manual charging current limit | 6–32 A |
| `input_number.ev_auto_max_current` | Maximum automatic charging current | 6–32 A |
| `input_number.ev_dynamic_margin_a` | Household current regulation margin | 0–10 A |
| `input_number.ev_dynamic_setpoint` | Stored dynamic current setpoint | 6–32 A |
| `timer.ev_dynamic_stabilization` | Reserved stabilization timer | 45 s |

The stabilization timer is retained from the original configuration but is not used by the supplied regulation automations.

## 4. Calculated regulation sensors

These sensors are created by `ev-regulation.yaml`.

| Entity ID | Description | Unit |
|---|---|---|
| `sensor.ekep_rotary_limit_a` | Current limit derived from the EKEPC2 rotary selector | A |
| `sensor.courant_maison_regulation` | Selected household current measurement | A |
| `sensor.consigne_ve_dynamique` | Dynamic charging current setpoint | A |
| `sensor.consigne_ve_finale` | Final calculated charging current target | A |

The final calculated target should not be confused with the actual current consumed by the vehicle or the current limit confirmed by the gateway.

## 5. Charging authorization and EDF Tempo

The optional [`ev-tempo.yaml`](ev-tempo.yaml) package manages charging authorization through the Control Pilot circuit.

### External entities

| Entity ID | Description |
|---|---|
| `sensor.tempo_current_period` | Current EDF Tempo tariff period |
| `switch.tasmota_2` | CP charging authorization relay |
| `sensor.rte_tempo_couleur_actuelle` | Current Tempo day color |
| `binary_sensor.rte_tempo_heures_creuses` | Off-peak hours status |

Expected tariff period values:

- HC BLEU
- HP BLEU
- HC BLANC
- HP BLANC
- HC ROUGE
- HP ROUGE

### Charging authorization helper

`input_select.autorisation_recharge_ve`

| Option | Description |
|---|---|
| AUTO | Charging authorized during blue off-peak hours only |
| FORCE | Charging authorized regardless of tariff |
| ARRET | Charging authorization disabled |

FORCE mode returns to AUTO at 06:00 when Home Assistant is running.

Charging authorization and charging current regulation are independent functions.

Users outside France may replace the Tempo automation with a local tariff or scheduling strategy.

## 6. Energy and charging cost sensors

These entities are defined in [`ev-energy.yaml`](ev-energy.yaml).

| Entity ID | Description | Unit |
|---|---|---|
| `sensor.cout_cumule_recharge_ve` | Cumulative EV charging cost | EUR |
| `sensor.cout_recharge_ve_mensuel` | Current month charging cost | EUR |
| `sensor.cout_recharge_ve_mois_precedent` | Previous month charging cost | EUR |

Energy consumption graphs use the long-term statistics of `sensor.tasmota_energy_total_2`.

Electricity prices must be updated according to the user's electricity contract.

The cost calculation requires tariff entities that correctly represent the active tariff, including the Tempo day transition at 06:00.

## 7. MQTT charging current command

The Home Assistant regulation automation publishes the requested charging current to the ESP8266 gateway.

| Parameter | Value |
|---|---|
| MQTT topic | `maison/ve/consigne_amps` |
| Payload | Numeric current value |
| Unit | A |
| Minimum | 6 A |
| Maximum | 32 A |
| Retained message | Yes |

Example payload:

`16`

This requests a charging current limit of 16 A.

A current command of 0 A is not supported as a charging stop command.

Charging authorization is managed separately through the CP control relay.

If the MQTT command topic is changed, update both the ESP8266 firmware configuration and the Home Assistant automation.

## 8. Installation-specific parameters

| Parameter | Reference installation |
|---|---|
| Electrical supply | Single phase |
| Maximum household current | 60 A |
| Maximum EV charging current | 32 A |
| Minimum EV charging current | 6 A |
| Overcurrent regulation threshold | 58 A |
| Primary PZEM freshness threshold | 30 seconds |
| Linky freshness threshold | 180 seconds |
| MQTT watchdog interval | 2 minutes |
| Charging authorization check | 1 minute |

These values are specific to the reference installation and must be reviewed before deployment.

In particular, changing the maximum household current requires reviewing the associated overcurrent thresholds and regulation margins.

## 9. Dashboard configuration

The [`dashboard.yaml`](dashboard.yaml) file provides a three-column Lovelace dashboard view:

1. Energy consumption and costs.
2. Charging monitoring.
3. EV charging control.

No additional HACS dashboard cards are required.

Replace external entity IDs with the corresponding entities from your installation.

The dashboard is a Lovelace view configuration, not a Home Assistant package.

## 10. Validation before use

Before enabling automatic charging regulation:

- Verify all entity IDs in Home Assistant Developer Tools.
- Check current and energy measurement units.
- Verify that household current includes EV charging current.
- Check MQTT command reception.
- Verify the EKEPC2 rotary selector limit.
- Confirm CP relay polarity and startup behavior.
- Check tariff period transitions.
- Test behavior following sensor or communication loss.
- Review all current limits and electrical protection requirements.

The supplied YAML files are reference implementations derived from an existing installation. They have not been independently validated as standalone packages.

Home Assistant and MQTT regulation must not replace independent electrical protection devices.



Copyright (c) 2026 JIMATEC
:::
