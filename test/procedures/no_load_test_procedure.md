# No-Load Test Procedure

Purpose: measure the current drawn by the BatteryMonitor itself when no load is connected.

Equipment: BatteryMonitor board, bench DC supply with current readout or a precision ammeter.

Step 1: Power the board from the supply at the nominal battery voltage with no load attached.

Step 2: Wait for the firmware to finish start-up and enter its normal main loop.

Step 3: Record the supply current over at least one minute.

Step 4: Compare the measured value with the no-load current target in the main README.

Store photos and notes in test/data/.
