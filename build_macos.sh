#!/bin/bash
# Сборка программы в macOS (нужны инструменты командной строки Xcode: xcode-select --install)
cd "$(dirname "$0")" || exit 1
clang++ -std=c++17 -O2 -Wall -Wextra -o salon src/*.cpp && echo "Готово. Запуск: ./salon"
