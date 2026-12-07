from behave import step, then, when

REGISTER_MAX = 1023     # gain and scan coordinates are 10-bit registers

# ASSUMPTION: what scan_state() and get_trigger_source() return on the real
# board. Change these two tables if the firmware reports something else.
SCAN_STATE = {"B-Mode (2D)": "2d", "M-Mode (1D)": "1d"}
TRIGGER = {"AUX": "aux", "SS": "ss"}


def _norm(register):
    """The requirements give 10-bit register values; scan() takes 0..1."""
    return register / REGISTER_MAX


def _refused(call, what):
    try:
        call()
    except ValueError:
        return
    raise AssertionError(f"{what} was accepted")


def _normalise(raw):
    return str(raw).strip().lower()


# stimulus

@step("I set the stimulus gain to {gain:g}")
def set_gain(context, gain):
    context.epb.set_stimulus_gain(gain)


@step("I set the stimulus frequency to {freq:g} Hz")
def set_frequency(context, freq):
    context.epb.set_stimulus_frequency(freq)


@step("I set the stimulus frequency to {freq:g} Hz with a tolerance of {tol:g}")
def set_frequency_tol(context, freq, tol):
    context.epb.set_stimulus_frequency(freq, tol)


@when("I set the stimulus to gain {gain:g} and frequency {freq:g} Hz with a tolerance of {tol:g}")
def set_stimulus(context, gain, freq, tol):
    context.epb.set_stimulus(gain, freq, tol)


@then("the integer stimulus gain is {expected:d}")
def check_gain(context, expected):
    actual = round(context.epb.stimulus_gain() * REGISTER_MAX)
    assert actual == expected, f"integer gain is {actual}, expected {expected}"


@then("the stimulus frequency is {freq:g} Hz within a tolerance of {tol:g}")
def check_frequency(context, freq, tol):
    actual = context.epb.stimulus_frequency()
    assert abs(actual - freq) <= tol * freq, (
        f"frequency is {actual} Hz, expected {freq} Hz within {tol:.0%}")


@then("setting the stimulus frequency to {freq:g} Hz is refused")
def check_frequency_refused(context, freq):
    _refused(lambda: context.epb.set_stimulus_frequency(freq), f"{freq} Hz")


@then("setting the stimulus gain to {gain:g} is refused")
def check_gain_refused(context, gain):
    _refused(lambda: context.epb.set_stimulus_gain(gain), f"gain {gain}")


@then('setting the trigger source to "{source}" is refused')
def check_trigger_refused(context, source):
    _refused(lambda: context.epb.set_trigger_source(source), f"trigger source {source!r}")


@step("I turn the sound {state}")
def switch_sound(context, state):
    {"ON": context.epb.enable_sound, "OFF": context.epb.disable_sound}[state]()


@then("the sound is {state}")
def check_sound(context, state):
    assert context.epb.is_sound_on() is (state == "ON"), f"sound is not {state}"


# trigger

@step("I set the trigger source to {source}")
def set_trigger(context, source):
    context.epb.set_trigger_source(TRIGGER[source])


@then("the trigger source is {source}")
def check_trigger(context, source):
    actual = _normalise(context.epb.get_trigger_source())
    assert actual == TRIGGER[source], f"trigger source is {actual!r}"


# peripheral power

@step("I power the peripherals {state}")
def switch_power(context, state):
    {"on": context.epb.enable_peripheral_power,
     "off": context.epb.disable_peripheral_power}[state]()


@then("the peripheral power is {state}")
def check_power(context, state):
    assert context.epb.is_peripheral_power_on() is (state == "on"), (
        f"peripheral power is not {state}")


# scanning

@step("I start a B-Mode scan from {x1:d}, {y1:d} to {x2:d}, {y2:d}")
def start_b_scan(context, x1, y1, x2, y2):
    context.epb.scan("b", (_norm(x1), _norm(y1)), (_norm(x2), _norm(y2)))


@step("I start an M-Mode scan at {x:d}, {y:d}")
def start_m_scan(context, x, y):
    context.epb.scan("m", (_norm(x), _norm(y)))


@then('starting a scan in mode "{mode}" is refused')
def check_scan_mode_refused(context, mode):
    _refused(lambda: context.epb.scan(mode), f"scan mode {mode!r}")


@when("I abort the scan")
def abort_scan(context):
    context.epb.stop_scanning()


@then("the EPB reports it is scanning in {mode}")
def check_scanning(context, mode):
    actual = _normalise(context.epb.scan_state())
    assert actual == SCAN_STATE[mode], f"scan state is {actual!r}, expected {mode}"


@then("the EPB reports it is not scanning")
def check_idle(context):
    actual = _normalise(context.epb.scan_state())
    assert actual == "idle", f"still scanning: {actual!r}"


@then("the scan runs from {x1:d}, {y1:d} to {x2:d}, {y2:d}")
def check_b_location(context, x1, y1, x2, y2):
    # scan_location() returns (x1, x2, y1, y2)
    actual = tuple(context.epb.scan_location())
    assert actual == (x1, x2, y1, y2), f"scan location is {actual}"


@then("the scan targets {x:d}, {y:d}")
def check_m_location(context, x, y):
    x1, _, y1, _ = context.epb.scan_location()
    assert (x1, y1) == (x, y), f"scan target is {(x1, y1)}"


# data buffers

@when("I collect {count:d} audio samples")
def collect(context, count):
    context.samples = context.epb.collect_audio_samples(count)


@then("at least {count:d} samples are returned")
def check_samples(context, count):
    assert len(context.samples) >= count, f"got {len(context.samples)} samples"


@then("the samples carry a {freq:g} Hz tone within a tolerance of {tol:g}")
def check_tone(context, freq, tol):
    # rising zero crossings
    samples = [int(v) for v in context.samples]
    rising = [i for i in range(1, len(samples)) if samples[i - 1] < 0 <= samples[i]]
    assert len(rising) > 2, "no tone in the samples"
    period = (rising[-1] - rising[0]) / (len(rising) - 1)
    actual = context.epb.TRIGGER_FREQUENCY / period
    assert abs(actual - freq) <= tol * freq, f"tone is {actual:.1f} Hz, expected {freq} Hz"


@then("the samples are silent")
def check_silence(context):
    # len(), because the driver may return a numpy array, which has no truth value
    assert len(context.samples) > 0 and not any(context.samples), "expected silent samples"
