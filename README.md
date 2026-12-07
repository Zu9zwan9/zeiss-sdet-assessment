# Assessment submission

| Folder | Content |
|---|---|
| `qt-plotter/` | Part 1. Qt 6 C++ application with two tabs: six inputs (0 to 50) with Plot and Clear, and a chart with point stepping. UML in `qt-plotter/docs/uml.png`. |
| `epb-bdd/` | Part 2. BDD tests for the supplied `EmbeddedPeripheralBoard.py` interface, covering the seven Tester user stories. |

Each folder has a README with its build and run steps, assumptions and limitations.

## Run everything

    pip install -r epb-bdd/requirements.txt
    ./check.sh

`check.sh` builds part 1 with warnings as errors, runs its UI tests, runs the
part 2 scenarios, and regenerates
`epb-bdd/reports/traceability.md`. It stops at the first failure. It needs
Qt 6.3 or later on `CMAKE_PREFIX_PATH` and CMake 3.16 or later.
