#!/bin/bash
git clone --depth 1 https://github.com/raysan5/raylib.git
cd raylib
cmake -B build
cmake --build build
cd ..
cmake -B build
cmake --build build
cmake -B build-deb -DCMAKE_BUILD_TYPE=Release
cmake --build build-deb --target package
