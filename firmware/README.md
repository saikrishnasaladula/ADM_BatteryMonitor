# Firmware

STM32 firmware for the BatteryMonitor board.

Files: main.c (system init and main loop) and app.c (application logic: measurement, calibration, reporting).

## Flowchart

```mermaid
flowchart TD
A[Reset] --> B[HAL and clock init]
B --> C[Peripheral init: ADC, UART, GPIO]
C --> D[Load calibration and configuration]
D --> E[Main loop]
E --> F[Sample battery voltage and current]
F --> G[Apply calibration]
G --> H[Update state and alarms]
H --> I[Report over UART]
I --> E
```

The rendered flowchart image is also kept in docs/.
