Feature: B-Mode scanning
  As a Tester
  I want to configure the EPB to scan in B-Mode
  So that I can acquire 2D images

  @REQ-4.1
  Scenario: The EPB must be configurable to scan in B-Mode (2D)
    When I start a B-Mode scan from 500, 500 to 520, 520
    Then the scan runs from 500, 500 to 520, 520

  @REQ-4.2
  Scenario: When queried the EPB must report back that it is scanning in B-Mode (2D)
    When I start a B-Mode scan from 500, 500 to 520, 520
    Then the EPB reports it is scanning in B-Mode (2D)

  @REQ-4.3
  Scenario: A B-Mode scan performed with parameters 500, 500, 520, 520 should be successful
    When I start a B-Mode scan from 500, 500 to 520, 520
    Then the EPB reports it is scanning in B-Mode (2D)
    And the scan runs from 500, 500 to 520, 520

  @REQ-4.4
  Scenario: Aborting the scan should stop the scanning
    Given I start a B-Mode scan from 500, 500 to 520, 520
    When I abort the scan
    Then the EPB reports it is not scanning

  # The driver's signature lists a C-mode that no story asks for.
  @extra
  Scenario: A scan mode outside the stories is refused and the running scan continues
    Given I start a B-Mode scan from 500, 500 to 520, 520
    Then starting a scan in mode "c" is refused
    And the EPB reports it is scanning in B-Mode (2D)
