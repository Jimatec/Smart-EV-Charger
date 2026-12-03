# V4 firmware

Original behavior retained; only private default credentials and IP addresses replaced. Existing EEPROM contents are not erased by this change. Rotate any credentials previously embedded in the source before publishing.

- UART: 9600 baud, 8N1; default slave ID 255 (configurable).
- D5 is toggled by ModbusMaster callbacks; leave it unconnected for an automatic-direction module.
- MQTT command: `maison/ve/consigne_amps`; plain numeric payload, clamped to 6–32 A. Zero is rejected.
- Polling interval: 5 s; minimum write interval: 3 s. Writes can be retried and saved current is restored after reboot or communication recovery.
- Web configuration and `/update`, Arduino OTA, WiFiManager setup portal. The existing web/OTA interfaces are not authenticated; MQTT uses plain TCP. Use an isolated trusted network, no internet exposure. Harden before wider deployment.
- No command-expiry fail-safe. Do not treat unavailable MQTT entities as proof that charging stopped.
- Compile and bench-test pending; do not flash directly onto an energized charger.
