# ESP8266 firmware - V4

## 1. Overview

This firmware connects the ETEK EKEPC2-S EVSE
controller to Home Assistant through Wi-Fi,
MQTT and Modbus RTU.

The original V4 firmware behavior has been retained.
Only private default credentials and IP addresses
have been replaced.

## 2. Features

- ESP8266 Wi-Fi connectivity.
- WiFiManager configuration portal.
- Modbus RTU communication.
- EVSE parameter monitoring.
- Remote charging-current limit control.
- Home Assistant MQTT discovery.
- Persistent configuration.
- Automatic communication recovery.
- Web-based firmware update.
- Arduino OTA firmware update.

## 3. Supported hardware

| Component | Reference |
|---|---|
| Microcontroller | Wemos D1 mini ESP8266 |
| EVSE controller | ETEK EKEPC2-S |
| Serial interface | Isolated TTL/RS485 module |
| Gateway power supply | Independent 5 V DC |
| RS485 interface supply | 3.3 V DC |

<p align="center">
  <img src="../images/gateway-hardware.jpg" width="350" alt="ESP8266 gateway">
  <br>
  <em>Actual ESP8266 Modbus gateway</em>
</p>

See [hardware documentation](../hardware/README.md)
for wiring and component details.

## 4. Arduino IDE configuration

Install Arduino IDE and the ESP8266 board package.

Additional Boards Manager URL:

https://arduino.esp8266.com/stable/package_esp8266com_index.json

Select the following board:

`LOLIN(WEMOS) D1 R2 & mini`

### Required libraries

Install the following libraries using the
Arduino Library Manager:

| Library | Purpose |
|---|---|
| ArduinoHA | Home Assistant MQTT integration |
| ModbusMaster | Modbus RTU communication |
| WiFiManager | Wi-Fi configuration portal |
| PubSubClient | MQTT communication |

Additional ESP8266 libraries are provided
by the ESP8266 board package.

## 5. Modbus communication

| Parameter | Value |
|---|---|
| Protocol | Modbus RTU |
| Baud rate | 9600 |
| Data bits | 8 |
| Parity | None |
| Stop bits | 1 |
| Default slave ID | 255, configurable |
| Polling interval | 5 seconds |
| Minimum write interval | 3 seconds |

### GPIO allocation

| Wemos pin | GPIO | Function |
|---|---|---|
| TX | GPIO1 | UART transmission |
| RX | GPIO3 | UART reception |
| D5 | GPIO14 | RS485 direction control |

D5 is toggled by the ModbusMaster callbacks.

Leave D5 unconnected when using an
automatic-direction RS485 module.

See [Modbus register map](../docs/modbus-registers.md).

## 6. Initial installation

1. Download the V4 Arduino sketch.
2. Open the sketch in Arduino IDE.
3. Install the required libraries.
4. Select the Wemos D1 mini board.
5. Connect the Wemos using USB.
6. Compile the firmware.
7. Upload the firmware to the Wemos.
8. Open the WiFiManager configuration portal.
9. Configure the local Wi-Fi network.
10. Configure the MQTT broker.
11. Verify MQTT discovery in Home Assistant.
12. Verify Modbus communication on a safe test setup.

Perform the initial firmware tests before
connecting the gateway to an energized charger.

Existing EEPROM contents are not erased by
uploading this firmware.

Use a fresh device or review existing
stored configuration parameters.

## 7. MQTT integration

Home Assistant entities are created using
MQTT discovery.

### Charging-current command

MQTT topic:

`maison/ve/consigne_amps`

The payload must be a plain numeric value.

| Example payload | Charging-current limit |
|---|---|
| 6 | 6 A |
| 10 | 10 A |
| 16 | 16 A |
| 20 | 20 A |
| 32 | 32 A |

The supported charging-current range
is 6 A to 32 A.

Accepted values are clamped to this range.

A zero-current command is rejected.

This MQTT command controls the maximum
charging current, not charging authorization.

Charging authorization is managed separately
through the Sonoff Basic Control Pilot relay.

See [Home Assistant integration](../home-assistant/README.md).

## 8. Configuration persistence and recovery

The firmware stores configuration parameters
in persistent memory.

Modbus write operations can be retried
following communication errors.

The saved charging-current limit can be
restored after:

- ESP8266 reboot.
- Modbus communication recovery.

The firmware does not implement a
command-expiry fail-safe.

Loss of MQTT or Home Assistant communication
does not necessarily stop vehicle charging.

## 8.1 Embedded HTML web interface

The ESP8266 provides an embedded HTTP server
with a comprehensive HTML interface.

### Access

Open a standard web browser and enter:

`http://<gateway-ip>/`

<p align="center">
  <a href="../images/web-interface.png">
    <img src="../images/web-interface.png" width="600" alt="Firmware web interface">
  </a>
  <br>
  <em>Actual V4 web interface - anonymized screenshot</em>
</p>

### Monitoring and diagnostics

| Parameter | Description |
|---|---|
| Modbus status | Communication with the EKEPC2-S |
| MQTT status | Connection to the MQTT broker |
| EVSE state | Current operating state |
| Target current | Requested charging-current limit |
| Applied current | Current limit applied by the firmware |
| Saved current | Stored charging-current limit |
| Register 109 | PWM command |
| Register 151 | Rotary selector PWM |
| Register 152 | Output PWM |
| Registers 91-96 | Meter and DLB configuration diagnostics |
| Registers 159-166 | Meter diagnostic values |

Diagnostic registers are displayed as raw values.

### MQTT configuration

- Broker IP address.
- Username.
- Password.

### Equipment configuration

- Equipment name.
- Modbus slave address.

### Network configuration

- DHCP or static IP.
- Local IP address.
- Gateway.
- Subnet mask.
- DNS server.

### Maintenance functions

| Button | Function |
|---|---|
| Enregistrer | Save configuration |
| OTA Web | Open firmware update page |
| Redemarrer | Restart ESP8266 |
| Reset WiFi | Reset Wi-Fi configuration |

### Security

The current web interface is not authenticated.

Restrict access to a trusted local network.
Do not expose the HTTP server to the Internet.

The published screenshot has been anonymized
to protect private network information.

## 9. Firmware updates

The firmware provides two update methods.

### USB update

Connect the Wemos D1 mini to a computer
and upload the sketch using Arduino IDE.

### Wireless update

The firmware supports:

- Arduino OTA.
- Web-based firmware update.

The web update interface is available at:

`http://<gateway-ip>/update`

The actual gateway IP address can be
obtained from the local network router.

The existing web and OTA interfaces
are not authenticated.

Do not expose these interfaces to the Internet.

## 10. Network security

The V4 firmware is intended for operation
on a trusted local network.

Current limitations:

- MQTT uses plain TCP.
- Web configuration is not authenticated.
- Web firmware update is not authenticated.
- Arduino OTA is not authenticated.
- No command-expiry fail-safe.

Recommended precautions:

- Use an isolated IoT network.
- Restrict access to the MQTT broker.
- Do not configure Internet port forwarding.
- Rotate any credentials previously
  embedded in the source code.
- Review existing EEPROM configuration.

Additional security hardening is recommended
before wider deployment.

## 11. Validation checklist

Before deployment:

- [ ] Compile the published V4 sketch.
- [ ] Verify required library versions.
- [ ] Verify Wi-Fi configuration.
- [ ] Verify MQTT connection.
- [ ] Verify Home Assistant discovery.
- [ ] Verify Modbus slave ID.
- [ ] Verify Modbus register readings.
- [ ] Verify charging-current commands.
- [ ] Verify configuration persistence.
- [ ] Verify communication recovery.
- [ ] Verify behavior following MQTT loss.
- [ ] Verify behavior following Wi-Fi loss.
- [ ] Verify behavior following Modbus loss.
- [ ] Verify USB and wireless firmware updates.

## 12. Safety and limitations

The supplied V4 sketch has not been compiled
or bench-tested as packaged for publication.

Do not flash the firmware directly onto
an energized charger.

Home Assistant, MQTT and the ESP8266 gateway
must not be considered electrical protection devices.

The EKEPC2-S controller and the dedicated
electrical protection devices remain responsible
for the EVSE protection functions.

Do not interpret unavailable MQTT entities
as evidence that vehicle charging has stopped.

## 13. Related documentation

- [Main project README](../README.md)
- [Hardware documentation](../hardware/README.md)
- [Modbus register map](../docs/modbus-registers.md)
- [Home Assistant integration](../home-assistant/README.md)

Copyright (c) 2026 JIMATEC.
