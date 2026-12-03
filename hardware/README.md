# Hardware notes

The photographs show the actual Wemos, RS485 board with a B0505-series DC/DC component, independent AC/DC board and enclosure partition. Exact ratings and isolation certification cannot be established from photographs.

- [RS485 candidate](https://fr.aliexpress.com/item/1005010178764203.html)
- [Power supply candidate](https://fr.aliexpress.com/item/1005001696087825.html) — select 5 V, not 12 V.
- [Enclosure source](https://www.thingiverse.com/thing:4260260)

Proposed revision G: independent 5 V supply to Wemos; Wemos 3.3 V to compatible RS485 VIN; common TTL-side ground; UART TX/RX to corresponding receiver/transmitter. Verify the actual module pin convention and 3.3 V regulator current budget. RS485 A+ and B− connect to the controller's matching terminals (manual: 23 and 24 respectively); photograph suggests brown A+ and yellow B−. Do not use PE as gateway supply return. The controller protective earth must remain connected. The isolated bus reference requirements must be checked against the actual transceiver documentation.

The Sonoff controls charging authorization through CP and reads the PZEM. Its exact wiring and model-specific safety behavior are not documented yet. The architecture diagram is functional, not a mains wiring plan.
