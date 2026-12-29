#!/bin/sh
cd "$(dirname "$0")" && clang++ -std=c++17 -O3 -ffast-math -march=native -pthread badger.cpp -lz -o badger
