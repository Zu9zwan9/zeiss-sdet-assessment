Feature: Data buffers over the serial connection
  As a Tester
  I want to measure data buffers from the EPB over a serial connection
  So that I can verify the microphone data path end to end

  @REQ-6.1
  Scenario: Data buffers must be returned over the EPB connection
    When I collect 1000 audio samples
    Then at least 1000 samples are returned

  @REQ-6.2 @REQ-6.3
  Scenario: Sound buffers collected with size 20000 should be greater than or equal to 20000
    Given I set the trigger source to AUX
    And I set the stimulus gain to 0.5
    And I set the stimulus frequency to 1100 Hz
    And I start an M-Mode scan at 500, 500
    When I collect 20000 audio samples
    Then at least 20000 samples are returned

  @extra
  Scenario: The buffer carries the configured stimulus tone
    Given I set the stimulus gain to 0.5
    And I set the stimulus frequency to 1100 Hz with a tolerance of 0.01
    And I turn the sound ON
    When I collect 20000 audio samples
    Then the samples carry a 1100 Hz tone within a tolerance of 0.01

  @extra
  Scenario: The buffer is silent while the sound is off
    Given I set the stimulus gain to 0.5
    And I set the stimulus frequency to 1100 Hz
    When I collect 1000 audio samples
    Then the samples are silent
