# Home Assistant integration design

This directory documents the control strategy, not a tested automation package. The actual installation YAML was not supplied with this request.

1. Read household total current (including EV) and independent PZEM EV current, in amperes on the same single phase.
2. Compute non-EV load = max(0, household current − EV current).
3. Compute available EV current = configured service limit − safety margin − non-EV load.
4. Cap the result at the installation's verified EV current limit. If available current is below 6 A, request charging suspension through a validated CP authorization mechanism, not a zero MQTT setpoint (V4 rejects zero).
5. Publish the numeric current limit to `maison/ve/consigne_amps` only when inputs are valid and fresh. Use hysteresis, delayed increases and prompt reductions; validate timing on the actual vehicle.
6. Require valid communications and verified safe behavior on stale data, restart and broker failure. The supplied V4 alone does not guarantee this.

Tariff management: automatic charging can be restricted to selected Tempo periods; a forced mode may override tariff policy but must never override current or electrical safety limits. Track PZEM energy by tariff period and apply the corresponding price. For Tempo, midnight to 06:00 belongs to the preceding Tempo day. Exact entity IDs, tariff prices and automation YAML remain to be supplied.

## Home Assistant dashboard

<p align="center">
  <a href="../images/ha-ev-dashboard.png">
    <img src="../images/ha-ev-dashboard.png" width="850" alt="Home Assistant EV charging dashboard">
  </a>
  <br>
  <em>Actual Home Assistant EV charging dashboard</em>
</p>
