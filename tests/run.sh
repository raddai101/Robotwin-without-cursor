#!/bin/sh
# Compile et exécute les tests de la logique pure sur PC (aucune carte requise).
cd "$(dirname "$0")" && g++ -std=c++17 -Wall -Wextra -O1 -o /tmp/test_core test_core.cpp ../RoboTwin_ESP32/Cerveau.cpp && /tmp/test_core
