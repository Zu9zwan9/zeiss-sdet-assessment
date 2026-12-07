Feature: Trigger modes
  As a Tester
  I want to configure the EPB to use different trigger modes
  So that acquisition can follow either the auxiliary input or the laser

  @REQ-2.1
  Scenario: The EPB module shall support AUX trigger configuration
    When I set the trigger source to AUX
    Then the trigger source is AUX

  @REQ-2.2
  Scenario: The EPB module shall support laser (SS) trigger configuration
    Given I set the trigger source to AUX
    When I set the trigger source to SS
    Then the trigger source is SS

  @extra
  Scenario: An unknown trigger source is refused
    Then setting the trigger source to "laser" is refused
