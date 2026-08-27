#!/bin/bash

if ! command -v g++ &> /dev/null
then
    echo "g++ could not be found"
    echo "g++ will be installed"
    brew install gcc
    exit
fi

g++ -std=c++11 -o emulator main.cpp Computer.cpp CPU.cpp Memory.cpp IO.cpp
g++ -std=c++11 -o vnc Compiler.cpp

echo "Built ./emulator and ./vnc"
echo "Try: ./vnc examples/countdown.vn && ./emulator examples/countdown.vnm"
