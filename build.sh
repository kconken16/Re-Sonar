#!/bin/bash
set -e; cd "$(dirname "$0")"; mkdir -p out; python3 ui/hacer.py
x86_64-w64-mingw32-windres src/app.rc -I src -O coff -o out/res.o
x86_64-w64-mingw32-g++ -I src -std=c++17 -Os -s -municode -mwindows -static -fno-rtti -ffunction-sections -fdata-sections -Wl,--gc-sections -Wall -Wno-misleading-indentation -Wno-delete-non-virtual-dtor -Wno-unknown-pragmas -Wno-missing-field-initializers -o out/Re-Sonar.exe src/main.cpp out/res.o -lole32 -loleaut32 -luuid -lgdiplus -lgdi32 -lshell32 -lshlwapi -lversion -ldwmapi -lruntimeobject -lpropsys -lksuser -lhid -lsetupapi -lpsapi -lavrt -lwinmm -lwinhttp -lbcrypt
ls -la out/Re-Sonar.exe
