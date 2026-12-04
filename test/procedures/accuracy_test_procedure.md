# Accuracy Test Procedure

Purpose: verify the voltage and current readings of the BatteryMonitor against a calibrated reference meter.

Equipment: BatteryMonitor board, calibrated reference multimeter, adjustable DC supply or battery pack, electronic load.

Step 1: Connect the reference meter and the BatteryMonitor to the same supply.

Step 2: Open test/configurator/BatteryMonitor_Configurator.html and connect to the device.

Step 3: Apply a series of known voltage and current points across the full range.

Step 4: Record the reference reading and the BatteryMonitor reading at each point.

Step 5: Compute the error at each point and compare with the accuracy specification in the main README.

Record results in test/data/.
