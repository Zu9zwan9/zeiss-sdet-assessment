# Part 2: BDD tests for EmbeddedPeripheralBoard

Gherkin features and behave steps for the seven Tester user stories (21
requirement bullets). The supplied `EmbeddedPeripheralBoard.py` has signatures
and docstrings but no method bodies, so the scenarios run against an
in-memory fake with the same public methods.

## Run

    pip install -r requirements.txt
    behave                 # 41 scenarios, no hardware needed

Results by requirement: `reports/traceability.md`. To regenerate it:

    behave --junit --junit-directory reports/fake
    python tools/trace.py

## Layout

| Path | Content |
|---|---|
| `features/*.feature` | One file per user story. Each requirement bullet has one scenario, titled with the requirement text and tagged with its id (`@REQ-4.3` is story 4, bullet 3). Requirement 6.2 is a setup, so it shares the 6.3 scenario. `@extra` scenarios add boundary and negative cases the brief does not list. |
| `features/steps/epb_steps.py` | Step definitions. They call only the driver's public methods, so the same scenarios can run against a real driver. |
| `fake_epb.py` | The fake. It has the methods the seven stories use. The stub's service methods (`get_voltage`, `get_current`, `get_regiser_values`, `enable_dfu`, `reset`, `trigger_watchdog`, `get_cmd`, `get_watchdog_status`) have no story, so they have no fake and no scenario. |
| `tools/trace.py` | Reads the tags and the JUnit results and writes `reports/traceability.md`: a test record (commit, date, tester, environment) and one row per requirement with its result. Exits 1 if a requirement has no scenario, a tag names no requirement, or a scenario did not pass. |

## Assumptions

The supplied file has no method bodies, so these points are inferred. Each is
defined in one place.

1. `scan_state()` reports "2D" for B-Mode and "1D" for M-Mode, following the
   requirement wording. `get_trigger_source()` returns "aux" or "ss". See the
   `SCAN_STATE` and `TRIGGER` tables at the top of `features/steps/epb_steps.py`.
2. Scan parameters (500, 500, 520, 520 and 512, 512) are 10-bit register
   values. `scan()` takes normalized 0 to 1 coordinates per its docstring, so
   the steps divide by 1023 (`_norm`).
3. "Scan successful" means the board reports the mode and `scan_location()`
   returns the requested coordinates in its (x1, x2, y1, y2) order.
4. Integer gain is `round(stimulus_gain() * 1023)`, since `stimulus_gain()`
   returns register / 1023. A gain of 0.5 truncates to 511.
5. AFR is the audible frequency range, sampled at 20 Hz, 1 kHz and 20 kHz
   with the default 2 percent tolerance.
6. `TRIGGER_FREQUENCY` is 100 kHz and `RESOLVABLE_PHASES` is 2^16. The stub
   uses both names and defines neither (finding 6). Samples arrive at
   `TRIGGER_FREQUENCY`; only the `@extra` tone scenario depends on that.
7. A refused request raises `ValueError`. The stub states no error behavior
   (finding 8), so `_refused` in the steps is the one place to change.

## Findings in the supplied driver stub

The supplied file does not import: the method bodies are missing and Python
stops at line 13. The findings come from reading it; none could be confirmed
by running it.

| # | Where | Finding | Why it matters |
|---|---|---|---|
| 1 | `is_sound_on` | Returns `bool(res)`. A reply such as `"0"` or `["0"]` is truthy. | The sound would always read as on. Requirement 7.3 could not fail. |
| 2 | `scan` docstring | "initiate a scan of stop any active scan. Unless otherwise instructed, call stops and active scan before initiating" does not parse. | It is undefined whether `scan()` stops a running scan first. The device steers a laser, so this needs a definition. |
| 3 | `scan_location` | Returns `(x1, x2, y1, y2)`; `scan` takes `(x1, y1), (x2, y2)`. | A check against the wrong axis still passes on symmetric inputs such as 500, 500. |
| 4 | Getters | `get_voltage`, `get_current`, `get_trigger_source`, `get_cmd`, `get_watchdog_status` return the raw port read. | No type or unit is defined, so every caller parses the reply its own way. |
| 5 | `find_epb` | Relies on friendly port names. | Windows shows both CDC ports as "USB Serial Device", so names cannot tell data from control. |
| 6 | `stimulus_frequency` | Reads `self.TRIGGER_FREQUENCY` and `self.RESOLVABLE_PHASES`, which the class never defines. | The frequency resolution is unknown. The tests assume 100 kHz and 2^16; a different pair changes which frequencies are reachable. |
| 7 | `is_peripheral_power_on` | Has a docstring and no `return`, while `is_sound_on` returns a value. | As supplied it returns `None`, so requirements 3.1 and 3.2 cannot be checked without guessing the reply. |
| 8 | Whole class | No method says what it raises. `collect_audio_samples` does not say what happens when `timeout` expires. | A test cannot tell a refused request from a lost reply. |
| 9 | `scan` | Accepts mode `'c'` and has `_scan_c_mode`. No story mentions C-mode. | Either a requirement is missing or the driver carries a mode no story requests. |
| 10 | `enable_dfu`, `reset`, `trigger_watchdog` | Service commands share a class with measurement calls and carry no documentation. | A test that calls one by mistake could leave the board in firmware-update mode. |

## Observations on the requirements

- **1.2** "gain 0.5 should have an integer gain of 511": 0.5 x 1023 is 511.5, so
  the requirement implies truncation. Rounding gives 512. The requirement
  should state the rounding rule.
- **3.1 / 3.2** say "the EPB should be on when the EPB is powered on". This is
  read as peripheral power, the only power the driver exposes.
- **4 / 5** do not say whether a scan may start while peripheral power is off.
  A device that steers a laser would normally have an interlock and a
  requirement for it. None is assumed here.
- **6.2** describes a test setup and has nothing to verify on its own.
- **7.1** "any frequency in the AFR": the scenarios sample the bottom, middle
  and top of the range. The phase step is 1.53 Hz, so 22 Hz and 25 Hz cannot
  be reached within 2 percent and are refused. `@extra` scenarios pin that
  refusal and both ends of the accepted range: 0 Hz, 49998 Hz (accepted),
  50000 Hz, infinity and NaN.

## Limitations

- Nothing here has run against a real EPB. The fake comes from the same
  reading of the requirements as the scenarios, so a pass shows that the
  scenarios agree with each other and call the interface as documented.
- On the fake, the power, sound and trigger scenarios read back what the
  previous step set. They check the call sequence only.
- No scenario covers a timeout, a garbled reply or the service methods.
- The same scenarios were also run against an ESP32-S3 board with emulator
  firmware. That work is outside the brief and is not in this repository.
- Fault injection: five single-line faults inserted manually into the fake
  (gain rounding, a tolerance ten times too wide, sound that stays on, swapped
  B-Mode axes, a stop that does not stop) each failed at least one scenario.
