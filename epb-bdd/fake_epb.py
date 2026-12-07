"""In-memory stand-in for EmbeddedPeripheralBoard."""
import math


class FakeEPB:
    REGISTER_MAX = 1023             # 10-bit registers
    TRIGGER_FREQUENCY = 100_000
    RESOLVABLE_PHASES = 2 ** 16
    TONE_PEAK = 29490               # 90 % of a signed 16-bit sample

    def __init__(self):
        self._gain = 0
        self._phase_step = 0
        self._sound = False
        self._power = False
        self._trigger = "ss"
        self._state = "IDLE"
        self._location = (0, 0, 0, 0)

    @classmethod
    def _register(cls, fraction):
        if not 0 <= fraction <= 1:
            raise ValueError(f"{fraction} is outside 0..1")
        return int(fraction * cls.REGISTER_MAX)     # truncates: 0.5 -> 511

    def set_stimulus(self, gain, freq_Hz, freq_tol=0.02):
        self.set_stimulus_gain(gain)
        self.set_stimulus_frequency(freq_Hz, freq_tol)

    def set_stimulus_gain(self, gain):
        self._gain = self._register(gain)

    def stimulus_gain(self):
        return self._gain / self.REGISTER_MAX

    def set_stimulus_frequency(self, freq, tolerance=0.02):
        if not math.isfinite(freq):     # round() would raise OverflowError on inf
            raise ValueError(f"{freq} Hz is not a frequency")
        step = round(freq * self.RESOLVABLE_PHASES / self.TRIGGER_FREQUENCY)
        actual = self.TRIGGER_FREQUENCY * step / self.RESOLVABLE_PHASES
        if not (0 < step < self.RESOLVABLE_PHASES // 2 and abs(actual - freq) <= tolerance * freq):
            raise ValueError(f"cannot reach {freq} Hz within {tolerance:.1%}")
        self._phase_step = step

    def stimulus_frequency(self):
        return self.TRIGGER_FREQUENCY * self._phase_step / self.RESOLVABLE_PHASES

    def enable_sound(self):
        self._sound = True

    def disable_sound(self):
        self._sound = False

    def is_sound_on(self):
        return self._sound

    def enable_peripheral_power(self):
        self._power = True

    def disable_peripheral_power(self):
        self._power = False

    def is_peripheral_power_on(self):
        return self._power

    def set_trigger_source(self, source):
        if source not in ("ss", "aux"):
            raise ValueError(f"trigger source {source!r}: expected 'ss' or 'aux'")
        self._trigger = source

    def get_trigger_source(self):
        return self._trigger

    def scan(self, mode, *coords):
        if mode == "m":
            (x, y), = coords
            x, y = self._register(x), self._register(y)
            location = (x, x, y, y)
        elif mode == "b":
            (x1, y1), (x2, y2) = coords
            location = (self._register(x1), self._register(x2),
                        self._register(y1), self._register(y2))
        else:
            raise ValueError(f"scan mode {mode!r} is not covered by the stories")
        self.stop_scanning()
        self._location = location
        self._state = {"m": "1D", "b": "2D"}[mode]

    def stop_scanning(self):
        self._state = "IDLE"

    def scan_state(self):
        return self._state

    def scan_location(self):
        return self._location

    def collect_audio_samples(self, num_samples, timeout=30.0):
        amplitude = self.TONE_PEAK * self._gain / self.REGISTER_MAX if self._sound else 0
        step = 2 * math.pi * self._phase_step / self.RESOLVABLE_PHASES
        return [round(amplitude * math.sin(step * n)) for n in range(num_samples)]
