# Smart EV Charger
### Home Assistant integration & dynamic load balancing

A DIY connected single-phase EV charging station based on the ETEK EKEPC2-S, an ESP8266 gateway and a Sonoff/PZEM energy monitor.

![Installed EV charger](images/evse-overview.jpg)

## Features
- Local Wi-Fi/MQTT integration with Home Assistant discovery.
- Modbus RTU monitoring and charging-current limit control.
- Independent charging authorization through the Control Pilot (CP) circuit.
- Real-time EV current, power and energy measurement via PZEM and Sonoff/Tasmota.
- Household-load-based charging control and tariff-aware scheduling (EDF Tempo).
- Local LCD display.

## Architecture
![Functional architecture](hardware/architecture.svg)

The gateway and the Sonoff/PZEM subsystem are independent. Home Assistant coordinates them using household and EV measurements. The EVSE controller remains responsible for its own charging and protection functions.

## Hardware
![Actual gateway](images/gateway-hardware.jpg)

| Part | Description |
|---|---|
| EVSE controller | ETEK EKEPC2-S |
| Gateway | Wemos D1 mini ESP8266 |
| Serial interface | Isolated automatic-direction TTL/RS485 module |
| Supply | Compact independent 5 V AC/DC module; proposed rating 700 mA |
| Enclosure | [Thingiverse 4260260](https://www.thingiverse.com/thing:4260260), DIN rail with partition |
| Energy monitoring | Sonoff/Tasmota and PZEM |
| Contactor | Schneider iCT 63 A (component rating, not charger rating) |

See [hardware notes](hardware/README.md) and [register map](docs/modbus-registers.md).

## Firmware
The included V4 sketch is the original implementation with personal network defaults and credentials removed. Install the ESP8266 Arduino core, select LOLIN(WEMOS) D1 R2 & mini, and install ArduinoHA, ModbusMaster, WiFiManager and PubSubClient. Configure Wi-Fi and the MQTT broker using the setup portal. The default example IP is intentionally non-routable for ordinary deployments; replace it with your broker IP. Use a fresh device or review existing EEPROM settings. See [firmware notes](firmware/README.md).

## Home Assistant
Enable MQTT discovery. The firmware subscribes to `maison/ve/consigne_amps` for a numeric current limit (6–32 A). This is a limit, not a stop command. See [integration design](home-assistant/README.md) for the load-balancing algorithm, tariff policy and remaining implementation work.

## Real installation
![Inside the EVSE](images/evse-internal-view.jpg)
![Controller](images/ekepc2-controller.jpg)
![LCD display](images/evse-lcd-display.jpg)
[Rear LCD connection](images/lcd-connection.jpg)

## Status and safety
Documentation preview, not a certified EVSE design. The supplied sketch has not been compiled or hardware-tested as packaged. Exact UART wiring, supply ratings, insulation, CP switching and loss-of-communication behavior require verification. The existing firmware restores its saved current limit and does not implement a communication-loss charging shutdown. Do not rely on Home Assistant or MQTT as electrical protection. Mains installation must be assessed by a qualified professional. Never disconnect protective earth. The partition alone does not establish electrical compliance.

## License
MIT for original project contributions, subject to owner approval before publication. Third-party designs, libraries and manufacturer documentation retain their own licenses. The enclosure is linked rather than redistributed.
