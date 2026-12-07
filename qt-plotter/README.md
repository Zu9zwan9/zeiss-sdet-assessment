# Part 1: Plotter (Qt 6, C++17)

Tab 1 has six text fields (0 to 50, up to two decimals) with Plot and Clear.
Tab 2 charts field number against value. Previous and Next step through the
points, and a read-only field shows the selected value.

![Input tab](docs/tab1-input.png)
![Chart tab](docs/tab2-chart.png)

## Build and run

Qt 6.3 or later (Widgets, Charts, Test) and CMake 3.16 or later.

    cmake -S . -B build
    cmake --build build
    ./build/plotter                 # macOS: open build/plotter.app
    ctest --test-dir build --output-on-failure

Ubuntu: `apt install qt6-base-dev qt6-charts-dev libgl1-mesa-dev`.
Tested with Qt 6.4.2 on Linux (GCC 13) and Qt 6.12.1 on macOS (Apple clang 21).

## Design

Class diagram: `docs/uml.png`, source `docs/uml.dot`.

- `InputTab` owns the fields and emits `plotRequested(points)` and `clearRequested()`.
- `ChartTab` owns the chart, the cursor and the value field. The field count
  and range arrive through its constructor, so it does not include `InputTab.h`.
- `MainWindow` owns the tab widget and connects the two.

## Requirements and tests

| Requirement in the brief | Test in `tests/tst_plotter.cpp` |
|---|---|
| Two tabs | `hasTwoTabs` |
| Six text inputs | `plotPopulatesChart`, `typingStartsInTheFirstField`, `aMessageDoesNotMoveOrSqueezeTheFields` |
| Each takes a value from 0 to 50 | `validatorStates`, `typing`, `pasting`, `textSetWithoutTheKeyboardIsStillChecked`, `aNumberOutOfRangeIsFlaggedAndNotPlotted`, `aLonePointIsReportedOnPlot`, `aRefusedKeySaysWhy` |
| Plot button | `plotPopulatesChart`, `returnPlots`, `plottingNothingShowsAnEmptyChart`, `plottingAgainReplacesThePoints`, `plotRewritesFieldsAsTheNumbersItPlotted`, `aRefusedPlotClearsTheOldChart` |
| Clear button | `clearEmptiesFieldsChartAndMessages`, `clearSitsApartFromPlot` |
| Chart of the values | `plotPopulatesChart`, `emptyFieldBreaksTheLine`, `yAxisFollowsTheRangeItIsGiven`, `chartTakesItsColorsFromThePalette` |
| A way to step through the data points | `iteratesThroughPoints`, `aRingMarksTheSelectedPoint`, `emptyChartIgnoresNextAndPrevious` |
| Non-editable field showing the selected value | `plotPopulatesChart`, `iteratesThroughPoints` |

## Decisions where the brief is silent

| Case | Behavior | Reason |
|---|---|---|
| Widget | `QLineEdit` with a `QDoubleValidator` subclass. | The brief asks for text inputs. A `QDoubleSpinBox` is never empty and reverts an out-of-range entry without a message. |
| Decimals | Two places. | The brief says "a value from 0 to 50" and does not say integer. |
| Number out of range, such as "51" | Stays as typed, with "Must be between 0 and 50." beside the field. Plot refuses and focuses the first such field. | Dropping the "1" would leave "5", a value the user did not enter. |
| Key that can never be valid: letter, sign, second point, third decimal, third whole digit | Refused, with the reason beside the field. | A silent refusal cannot be told apart from a keyboard fault. |
| Leading zero, such as "05" | Refused. | Most often "0.5" with the point missed. |
| Comma | Read as the decimal point. | Some numeric keypads type a comma. |
| "50." | Accepted while typing. Plot shows "50". | It is a prefix of "50.0". |
| Empty field | No point, and the line breaks there. | Joining field 2 to field 4 would draw a value for field 3 that was not entered. |
| Refused Plot | Clears the chart. | A previous chart beside new values would read as their result. |
| Fields after Plot | Rewritten as the plotted number: "7.50" becomes "7.5". | Both tabs show the same text. |
| Next and Previous | Wrap. Disabled while the chart is empty. | An empty field has no point to select. |
| Selected point | A ring around the point. | A shape does not depend on color vision. |

Return plots from any field, focus starts in Field 1, button order follows the
platform, and the chart takes its colors from the system palette.

## Verification

`../check.sh` builds with warnings as errors and runs the tests. Also run by
hand on 6 December 2026, all clean: AddressSanitizer and
UndefinedBehaviorSanitizer on the test binary, clang-tidy 23.1.6 with
`.clang-tidy`, and clazy levels 0 to 2. llvm-cov reports 100 % of the lines in
`src/`.

## Limitations

- Qt Charts is deprecated since Qt 6.10 in favor of Qt Graphs. It still ships
  in Qt 6.12.1. Qt Graphs is a Qt Quick item, so a Widgets application would
  host it in a `QQuickWidget`.
- Not built on Windows. Not tested with a screen reader.
- English text only. Strings go through `tr()`.
- Pasted text is accepted whole or refused whole. " 7 " with spaces is refused.
- The message for a refused key disappears when the next key is accepted.
