Feature: Peripheral power
  As a Tester
  I want to control the peripheral power
  So that the handpiece, detector and laser are only live when needed

  @REQ-3.1
  Scenario: The EPB should be on when the EPB is powered on
    When I power the peripherals on
    Then the peripheral power is on

  @REQ-3.2
  Scenario: The EPB should be off when the EPB is powered off
    Given I power the peripherals on
    When I power the peripherals off
    Then the peripheral power is off
