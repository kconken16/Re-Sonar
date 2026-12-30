#!/bin/bash
# Re-Sonar.exe + instalador unico
set -e; cd "$(dirname "$0")"; mkdir -p out; [ -e out/ruido.zip ] || cp inst/ruido.zip out/; bash build.sh; python3 inst/hacer.py
x86_64-w64-mingw32-windres inst/instalar.rc -I inst -O coff -o out/inst.o
x86_64-w64-mingw32-g++ -I src -std=c++17 -Os -s -municode -mwindows -static -fno-rtti -ffunction-sections -fdata-sections -Wl,--gc-sections -Wall -Wno-misleading-indentation -Wno-delete-non-virtual-dtor -Wno-unknown-pragmas -Wno-missing-field-initializers -o "out/Instalar Re-Sonar.exe" inst/instalar.cpp out/inst.o -lole32 -loleaut32 -luuid -lgdiplus -lgdi32 -lshell32 -lshlwapi -lversion -ldwmapi -lruntimeobject -lpropsys -lksuser -lurlmon -lwintrust -lcrypt32 -ladvapi32
# el nombre lleva siempre la version que hay en main.cpp
V=$(sed -n 's/^#define VER "\(.*\)"/\1/p' src/main.cpp); [ -n "$V" ] || { echo "sin version"; exit 1; }
rm -f out/Instalar\ Re-Sonar\ *.exe; mv -f "out/Instalar Re-Sonar.exe" "out/Instalar Re-Sonar $V.exe"; ls -la "out/Instalar Re-Sonar $V.exe"
