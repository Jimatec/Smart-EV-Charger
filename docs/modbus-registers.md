# Modbus registers

Addresses below are the raw addresses used by V4 (not 4xxxx notation).

| Register | Meaning | Access in V4 |
|---|---|---|
| 109 | Maximum output PWM duty cycle | Read/write |
| 140 | Software version | Read |
| 141 | Working state | Read |
| 143 | RCMU state | Read |
| 144 | RFID state | Read |
| 145 | Lock state | Read |
| 147 | Charging current | Read |
| 148 | Charging voltage | Read |
| 149 | Charging power | Read |
| 151 | Rotary selector PWM | Read |
| 152 | Actual output PWM | Read |

V4 calculates raw PWM as round(current / 0.6 × 100), e.g. 15 A = 2500. Register 114 (internal DLB selection) is documented by the manufacturer but not written by V4. Diagnostic reads of 91–96 and 159–166 are firmware-specific; the usage manual labels some of these addresses spare, so do not assume universal support.

## Serial settings discrepancy
The supplied ETEK *EKEPC2-C/S RS485 Communication Setup Guide* states 9600, 8N1, consistent with V4. The supplied *Usage Manual for EKEPC2-C/S* states 38400, 8N1. Verify the actual controller revision and settings; do not silently change a working installation. Manufacturer PDFs are not redistributed here.
