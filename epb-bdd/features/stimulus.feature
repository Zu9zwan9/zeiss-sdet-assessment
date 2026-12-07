Feature: Stimulus frequency and gain
  As a Tester
  I want to configure the stimulus frequency and gain
  So that the acoustic output is driven at a known level and pitch

  @REQ-1.1
  Scenario: The output must have gain and frequency configurable
    When I set the stimulus to gain 0.5 and frequency 1100 Hz with a tolerance of 0.01
    Then the integer stimulus gain is 511
    And the stimulus frequency is 1100 Hz within a tolerance of 0.01

  @REQ-1.2
  Scenario: Stimulus gain set to 0.5 should have an integer gain of 511
    When I set the stimulus gain to 0.5
    Then the integer stimulus gain is 511

  @REQ-1.3
  Scenario: Frequency set to 1100 should have the frequency set to 1100 with a tolerance of 0.01
    When I set the stimulus frequency to 1100 Hz with a tolerance of 0.01
    Then the stimulus frequency is 1100 Hz within a tolerance of 0.01

  @extra
  Scenario Outline: Stimulus gain <gain> reads back as integer gain <register>
    When I set the stimulus gain to <gain>
    Then the integer stimulus gain is <register>

    Examples:
      | gain | register |
      | 0    | 0        |
      | 0.25 | 255      |
      | 1    | 1023     |

  @extra
  Scenario Outline: A gain outside 0 to 1 is refused (<gain>)
    Then setting the stimulus gain to <gain> is refused

    Examples:
      | gain  |
      | -0.01 |
      | 1.01  |
      | nan   |
