#!/bin/bash
set -e
cd "$(dirname "$0")"
g++ -O2 -s -std=c++17 main.cpp -o PrecisionClock-linux $(pkg-config --cflags --libs x11 xext cairo pangocairo pango) -lpthread -lm
