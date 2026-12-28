#!/bin/sh
# Vorschaubilder aller Patterns neu erzeugen. Beats haben keine Noten: dort zeigen drei Reihen die gemessenen Anschlaege
cd "$(dirname "$0")/.." && g++ -std=c++17 -O2 Source/core/*.cpp tools/vorschau.cpp -o /tmp/vorschau && /tmp/vorschau > oberflaeche/vorschau.js && python3 tools/beats/vorschau.py
