# Requirement traceability

- Software under test: commit c1dcf6c
- Date: 2026-12-07 13:15 -0400
- Tester: Maksym Bardakh (Ivko)
- Environment: Python 3.13.14, behave 1.3.3, macOS-27.0.1-arm64-arm-64bit-Mach-O
- Results read: fake (2026-12-07)
- Test cases: `features/*.feature`. Anomalies and limitations: `README.md`.

21 of 21 requirements have a scenario.

| Req | Scenario | Feature | fake |
|---|---|---|---|
| 1.1 | The output must have gain and frequency configurable | stimulus.feature | pass |
| 1.2 | Stimulus gain set to 0.5 should have an integer gain of 511 | stimulus.feature | pass |
| 1.3 | Frequency set to 1100 should have the frequency set to 1100 with a tolerance of 0.01 | stimulus.feature | pass |
| 2.1 | The EPB module shall support AUX trigger configuration | trigger.feature | pass |
| 2.2 | The EPB module shall support laser (SS) trigger configuration | trigger.feature | pass |
| 3.1 | The EPB should be on when the EPB is powered on | peripheral_power.feature | pass |
| 3.2 | The EPB should be off when the EPB is powered off | peripheral_power.feature | pass |
| 4.1 | The EPB must be configurable to scan in B-Mode (2D) | b_mode_scan.feature | pass |
| 4.2 | When queried the EPB must report back that it is scanning in B-Mode (2D) | b_mode_scan.feature | pass |
| 4.3 | A B-Mode scan performed with parameters 500, 500, 520, 520 should be successful | b_mode_scan.feature | pass |
| 4.4 | Aborting the scan should stop the scanning | b_mode_scan.feature | pass |
| 5.1 | The EPB must be configurable to scan in M-Mode (1D) | m_mode_scan.feature | pass |
| 5.2 | When queried the EPB must report back that it is scanning in M-Mode (1D) | m_mode_scan.feature | pass |
| 5.3 | A M-Mode scan performed with parameters 512, 512 should be successful | m_mode_scan.feature | pass |
| 5.4 | Aborting the scan should stop the scanning | m_mode_scan.feature | pass |
| 6.1 | Data buffers must be returned over the EPB connection | data_buffers.feature | pass |
| 6.2 | Sound buffers collected with size 20000 should be greater than or equal to 20000 | data_buffers.feature | pass |
| 6.3 | Sound buffers collected with size 20000 should be greater than or equal to 20000 | data_buffers.feature | pass |
| 7.1 | The output must be configurable to any frequency in the AFR (<freq> Hz) | speaker.feature | pass |
| 7.2 | The sound set to ON should power the sound on | speaker.feature | pass |
| 7.3 | The sound set to OFF should power the sound off | speaker.feature | pass |

Requirements without a scenario: none.
Tags that name no requirement: none.
