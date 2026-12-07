Feature: M-Mode scanning
  As a Tester
  I want to configure the EPB to do M-Mode scanning
  So that I can acquire 1D measurements at a single location

  @REQ-5.1
  Scenario: The EPB must be configurable to scan in M-Mode (1D)
    When I start an M-Mode scan at 300, 700
    Then the scan targets 300, 700

  @REQ-5.2
  Scenario: When queried the EPB must report back that it is scanning in M-Mode (1D)
    When I start an M-Mode scan at 512, 512
    Then the EPB reports it is scanning in M-Mode (1D)

  @REQ-5.3
  Scenario: A M-Mode scan performed with parameters 512, 512 should be successful
    When I start an M-Mode scan at 512, 512
    Then the EPB reports it is scanning in M-Mode (1D)
    And the scan targets 512, 512

  @REQ-5.4
  Scenario: Aborting the scan should stop the scanning
    Given I start an M-Mode scan at 512, 512
    When I abort the scan
    Then the EPB reports it is not scanning
