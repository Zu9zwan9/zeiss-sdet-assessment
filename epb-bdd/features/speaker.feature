Feature: Speaker frequency and sound output
  As a Tester
  I want to configure the speaker frequency
  So that the output covers the audible frequency range (AFR, 20 Hz to 20 kHz)

  @REQ-7.1
  Scenario Outline: The output must be configurable to any frequency in the AFR (<freq> Hz)
    When I set the stimulus frequency to <freq> Hz
    Then the stimulus frequency is <freq> Hz within a tolerance of 0.02

    Examples: Bottom, middle and top of the AFR
      | freq  |
      | 20    |
      | 1000  |
      | 20000 |

  @REQ-7.2
  Scenario: The sound set to ON should power the sound on
    When I turn the sound ON
    Then the sound is ON

  @REQ-7.3
  Scenario: The sound set to OFF should power the sound off
    Given I turn the sound ON
    When I turn the sound OFF
    Then the sound is OFF

  # 7.1 says "any frequency", but the phase step is
  # 1.53 Hz, so 22 Hz lands 2.9 percent off: outside the default 2 percent.
  @extra
  Scenario: A frequency the phase step cannot reach within tolerance is refused
    Then setting the stimulus frequency to 22 Hz is refused

  # The phase step must be at least 1 and below half the accumulator, which
  # is half the 100 kHz sample rate. 49998 Hz is the last step below that.
  @extra
  Scenario Outline: A frequency the phase accumulator cannot produce is refused (<freq> Hz)
    Then setting the stimulus frequency to <freq> Hz is refused

    Examples:
      | freq  |
      | -20   |
      | 0     |
      | 50000 |
      | 60000 |
      | inf   |
      | nan   |

  @extra
  Scenario: The highest phase step below half the sample rate is accepted
    When I set the stimulus frequency to 49998 Hz
    Then the stimulus frequency is 49998 Hz within a tolerance of 0.02

  # 24 Hz sits between two phase steps. Rounding to the nearest reaches it
  # within 2 percent (24.41 Hz); rounding down would not (22.89 Hz).
  @extra
  Scenario: The nearest phase step is used
    When I set the stimulus frequency to 24 Hz
    Then the stimulus frequency is 24 Hz within a tolerance of 0.02
