#!/bin/sh
# Builds both parts and runs every automated check. Stops at the first failure.
# Needs Qt 6 on CMAKE_PREFIX_PATH and the packages in epb-bdd/requirements.txt.
set -eu
cd "$(dirname "$0")"

cmake -S qt-plotter -B qt-plotter/build \
      -DCMAKE_CXX_FLAGS="-Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror"
cmake --build qt-plotter/build
QT_QPA_PLATFORM=offscreen ctest --test-dir qt-plotter/build --output-on-failure

cd epb-bdd
behave --junit --junit-directory reports/fake
python tools/trace.py
