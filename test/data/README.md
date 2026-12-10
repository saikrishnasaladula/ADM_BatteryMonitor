# Test data

| Folder | Session | Contents |
| --- | --- | --- |
| `01_pre_calibration/` | Session 1, before recalibration | Two tables of readings (CSV) |
| `02_calibration/` | Session 2, after recalibration, 5–14 V | Charging and discharging readings with errors (CSV) |
| `03_live_test/` | Live test, 6–10 V | Readings (CSV) and three photos per point: bench supply, meter, configurator |
| `04_no_load/` | No-load check, 21–23 V | Readings (CSV) and two photos per point: bench supply, configurator |
| `test_notebook.png` | Sessions 1 and 2 | Photo of the hand-written test log |
| `test_setup_bench.jpg` | | Photo of the test bench |

Sign convention: **+ current = charging, − current = discharging**.
Values that were overwritten or unclear in the notebook are marked in the `note` column.
Errors: voltage difference = monitor − reference; current error = |monitor| − reference.
